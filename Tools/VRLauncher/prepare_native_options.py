"""Generate the two VR Options entries from the installed Legacy menu and language files."""
import argparse
from hashlib import sha256
import json
import os
from pathlib import Path
import struct
import zlib

from prepare_practice_assets import INDEX_NAME as PRACTICE_INDEX_NAME, compress, map_bytes, verify

INDEX_NAME = "optsvr.vfx"
ARCHIVE_NAME = "content_vr_options.vfs0"
MENU_KEY = zlib.crc32(br"content\scripts\menus.bin")
TEXT_KEY = b"$metro_vr_settings"
RANGE_CHAPTER = b"metro_vr_firing_range"
RANGE_CHAPTER_LABEL = b"$metro_vr_firing_range_chapter"
RANGE_CHAPTER_DESCRIPTION = b"$metro_vr_firing_range_description"
SETTINGS_PER_PAGE = 5
CATEGORIES = (
    ("PICTURE", ("RENDER MODE", "STEREO SEPARATION", "RESOLUTION SCALE",
                 "RESOLUTION PRESET", "WORLD SCALE", "BRIGHTNESS", "ENHANCED BLACKS",
                 "EXPANDED VISIBILITY", "ANTI-ALIASING", "RESTORE PICTURE DEFAULTS")),
    # Fallback strings for the five scroll slots. VRMenu supplies live titles.
    ("CONTROLS", ("TURNING", "SMOOTH TURN SENSITIVITY", "SNAP ANGLE", "SWAP STICKS", "JUMP / CROUCH")),
    ("UI", ("RETICLE", "RETICLE YAW", "RETICLE PITCH", "RETICLE SIZE",
            "AMMO COUNTER", "RETICLE STYLE", "RESTORE UI DEFAULTS", "PREVIEW UI IN GAME")),
    ("CALIBRATION", ("WEAPON POSITION X", "WEAPON POSITION Y", "WEAPON POSITION Z",
                  "WEAPON PITCH", "WEAPON YAW", "WEAPON ROLL", "SAVE WEAPON FIT",
                  "SUPPORT HAND POSITION X", "SUPPORT HAND POSITION Y", "SUPPORT HAND POSITION Z",
                  "SUPPORT HAND PITCH", "SUPPORT HAND YAW", "SUPPORT HAND ROLL",
                  "SAVE SUPPORT HAND FIT", "RESET WEAPON AND HAND FIT", "RESTORE ALL VR DEFAULTS",
                  "MATCH CONTROLLER POSE", "PREVIEW WEAPON FIT")),
    ("BODY", ("MOVE BODY ITEMS", "RESET BODY ITEM LOCATIONS", "RESIZE BODY GRAB AREAS",
              "RESET BODY GRAB AREAS", "BODY TURN ANGLE", "IK ARMS", "SHOULDER HEIGHT",
              "ITEM PLACEMENT", "RESTORE BODY DEFAULTS")),
    ("RELOAD", ("MANUAL RELOAD", "RELOAD HELP", "RESTORE RELOAD DEFAULTS",
                "RANGE WEAPON", "RANGE ATTACHMENT", "REFILL RESERVE",
                "EMPTY WEAPON", "FIRING RANGE")),
)


def word(data, offset):
    return struct.unpack_from("<I", data, offset)[0]


def put(data, offset, value):
    struct.pack_into("<I", data, offset, value)


def grow(data, offset, size):
    put(data, offset, word(data, offset) + size)


def native_pages(menu):
    """Build VR pages from the matching native Controls notebook and pause templates."""
    dictionary = 9 + word(menu, 5)
    names = bytes(menu[dictionary + 12:]).split(b"\0")[:-1]
    symbol_ids = {name: index for index, name in enumerate(names)}
    start_count = len(names)
    label_entries = {TEXT_KEY: "VR MENU"}

    def symbol(name):
        if name not in symbol_ids:
            symbol_ids[name] = len(names)
            names.append(name)
        return symbol_ids[name]

    pages = bytearray()
    page_count = 0
    targets = {}
    for template, start in ((0x608D, b"book"), (0x10DD8, b"pause")):
        end = template - 1 + word(menu, template - 5)
        first = template + 47
        end_of_row = first
        elements = []
        for _ in range(word(menu, template + 43)):
            length = 8 + word(menu, end_of_row + 4)
            elements.append(menu[end_of_row:end_of_row + length])
            end_of_row += length
        if end_of_row != end:
            raise ValueError("Invalid native Controls template")
        button_index = 2 if start == b"book" else 4
        sample = elements[button_index]
        if word(sample, 108) != symbol(b"open_menu_handler"):
            raise ValueError("Unexpected native Controls button action")

        def page_name(tab=None):
            if tab is None:
                return b"metro_vr_" + start
            return b"metro_vr_" + start + f"_{tab}_0".encode()

        def add_page(page, entries):
            nonlocal page_count
            header = bytearray(menu[template - 9:first])
            # Keep the native backgrounds and Back button. The Controls
            # template's stock gameplay tip is unrelated to VR settings.
            preserved = elements[:button_index - 1]
            if start == b"pause" and page == page_name() and len(entries) == 7:
                # Back sits on the 768-unit canvas outside the scaled row
                # group. Keep the last entry clear of its centered label.
                back = bytearray(preserved[-1])
                if names[word(back, 13)] != b"btn_back" or word(back, 27) != 585:
                    raise ValueError("Unexpected pause Back button")
                put(back, 27, 704)
                preserved[-1] = back
            body = bytearray().join(preserved)
            for order, (key, action, argument) in enumerate(entries):
                button = bytearray(sample)
                put(button, 13, symbol(page + f"_row{order}".encode()))
                button[17] = order
                put(button, 27, 90 + order * 42)
                put(button, 70, symbol(key))
                put(button, 108, symbol(action))
                put(button, 112, symbol(argument))
                body.extend(button)
            body.extend(elements[button_index + 2])  # Stock row background and alignment group.
            put(header, 4, len(header) + len(body) - 8)
            put(header, 9, symbol(page))
            put(header, 47, len(body) + 5)
            put(header, 52, len(preserved) + len(entries) + 1)
            pages.extend(header + body)
            page_count += 1

        targets[start] = symbol(page_name())
        category_rows = []
        for tab, (category, labels) in enumerate(CATEGORIES):
            if start == b"book" and tab in (3, 4):
                continue  # Weapon fitting and body calibration need live gameplay.
            category_key = f"$metro_vr_category_{tab}".encode()
            label_entries[category_key] = category
            category_rows.append((category_key, b"open_menu_handler", page_name(tab)))
            page_rows = []
            title_reload = start == b"book" and tab == 5
            rows = (0, 1, 2, 7) if title_reload else range(min(len(labels), SETTINGS_PER_PAGE))
            for index in rows:
                label = labels[index]
                number = f"{tab}{index:02}"
                label_key = f"$metro_vr_{'label' if title_reload else 'scroll'}_{number}".encode()
                label_entries[label_key] = label
                action = "metro_vr" if title_reload else "metro_vrs"
                page_rows.append((label_key, b"execute_console_cmd_handler", f"{action}_{number}".encode()))
            add_page(page_name(tab), page_rows)
        # Append without moving any of the native settings page or row IDs.
        tips_key = b"$metro_vr_category_6"
        label_entries[tips_key] = "TIPS"
        category_rows.append((tips_key, b"execute_console_cmd_handler", b"metro_vr_tips"))
        add_page(page_name(), category_rows)
    for name in (RANGE_CHAPTER, RANGE_CHAPTER_LABEL, RANGE_CHAPTER_DESCRIPTION):
        symbol(name)
    label_entries[RANGE_CHAPTER_LABEL] = "FIRING RANGE"
    label_entries[RANGE_CHAPTER_DESCRIPTION] = "PRACTICE WEAPONS, ATTACHMENTS AND MANUAL RELOADING."
    extra_strings = b"".join(name + b"\0" for name in names[start_count:])
    return pages, page_count, targets, extra_strings, len(names) - start_count, label_entries


def add_firing_range_chapter(menu, first_symbol):
    """Prepend a practice-only entry to the verified 2033 chapter list."""
    group, chapter_list = 0x2681, 0x2D36
    first_row, market_row, size = chapter_list + 217, 0x2F4A, 45
    if (word(menu, group) != 202 or word(menu, chapter_list + 13) != 184
            or word(menu, chapter_list + 204) != 28 or word(menu, market_row + 28) != 251):
        raise ValueError("Unexpected native Metro 2033 chapter list")

    # Use Market's chapter art. The synthetic level key can only be launched
    # through the mod's isolated practice loader.
    row = bytearray(menu[market_row:market_row + size])
    put(row, 0, first_symbol + 1)
    put(row, 4, first_symbol + 2)
    put(row, 28, first_symbol)
    put(row, 32, 0)
    grow(menu, group - 5, size)
    grow(menu, group + 38, size)
    grow(menu, chapter_list + 4, size)
    grow(menu, chapter_list + 199, size)
    grow(menu, chapter_list + 204, 1)
    menu[first_row:first_row] = row
    return size


def add_options_rows(config, menu_hash):
    offset = config.index(struct.pack("<I", MENU_KEY))
    length = word(config, offset + 4)
    menu = bytearray(config[offset + 8:offset + 8 + length])
    verify(menu, menu_hash, "native menu definitions")
    symbols = 9 + word(menu, 5)
    # Allocate the parent Options row names before building the subpages.
    label_ids = word(menu, symbols + 8)
    parent_names = b"btn_metro_vr\0" + TEXT_KEY + b"\0"
    grow(menu, symbols + 4, len(parent_names))
    grow(menu, symbols + 8, 2)
    menu.extend(parent_names)
    pages, page_count, targets, extra_strings, extra_count, labels = native_pages(menu)
    # Insert in descending order so native offsets stay valid for the second menu.
    for group, source, order in ((0x1e516, 0x1e819, 8), (0x1328b, 0x1358a, 11)):
        end = group - 1 + word(menu, group - 5)
        button = bytearray(menu[source:source + 120])
        if word(button, 4) != 112 or word(button, 13) != 891:
            raise ValueError("Unexpected native Gameplay button")
        put(button, 13, label_ids)
        button[17] = order
        put(button, 27, 520)
        put(button, 70, label_ids + 1)
        put(button, 108, 426)  # Native open_menu_handler.
        put(button, 112, targets[b"book" if group == 0x1328b else b"pause"])
        spacing = struct.pack("<f", 70.0)
        grid = menu.index(spacing, end - 220, end)
        if menu.find(spacing, grid + 4, end) >= 0:
            raise ValueError("Ambiguous Options row spacing")
        struct.pack_into("<f", menu, grid, 56.0)
        grow(menu, group - 5, len(button))
        grow(menu, group + 38, len(button))
        grow(menu, group + 43, 1)
        menu[end:end] = button
    chapter = add_firing_range_chapter(menu, label_ids + 2 + extra_count - 3)
    grow(menu, 5, 240 + chapter)
    grow(menu, 13, 240 + chapter)
    symbols = 9 + word(menu, 5)
    grow(menu, symbols + 4, len(extra_strings))
    grow(menu, symbols + 8, extra_count)
    menu.extend(extra_strings)
    menu[symbols:symbols] = pages
    grow(menu, 5, len(pages))
    grow(menu, 13, len(pages))
    grow(menu, 18, page_count)
    symbols += len(pages)
    if symbols + 8 + word(menu, symbols + 4) != len(menu):
        raise ValueError("Invalid menu string table")
    return config[:offset + 4] + struct.pack("<I", len(menu)) + menu + config[offset + 8 + length:], labels


def add_label(data, labels):
    data = bytearray(data)
    end = 20 + word(data, 16)
    if word(data, end) != 2 or end + 8 + word(data, end + 4) != len(data):
        raise ValueError("Unexpected localization layout")
    charset = struct.unpack_from(f"<{(end - 24) // 2}H", data, 24)
    # Keep labels entirely within the observed single-byte native alphabet.
    entries = b"".join(key + b"\0" + bytes(charset.index(ord(char)) + 2 for char in text) + b"\0"
                       for key, text in labels.items())
    grow(data, end + 4, len(entries))
    data.extend(entries)
    return data


def add_practice_options(practice_path, stock, option_index, files):
    practice = bytearray(practice_path.read_bytes())
    verify(practice, "ae499181206acd8723cfe450fc3c513dc3c2076269a0181ea6b342bedc3bde74",
           "isolated Market practice index")
    count = stock["archiveCount"]
    end = stock["archiveListEnd"]
    practice_extra = len(practice) - stock["bytes"]
    options_extra = len(option_index) - stock["bytes"]
    for source in files.values():
        pos = source["indexOffset"]
        option_record = bytearray(option_index[pos + options_extra:pos + options_extra + 16])
        if pos < end or struct.unpack_from("<H", option_record, 2)[0] != count:
            raise ValueError("Unexpected Options archive record")
        struct.pack_into("<H", option_record, 2, count + 1)
        practice[pos + practice_extra:pos + practice_extra + 16] = option_record
    practice[end + practice_extra:end + practice_extra] = option_index[end:end + options_extra]
    put(practice, 24, count + 2)
    return practice


def build(game, destination, practice_path=None):
    recipe = json.loads(Path(__file__).with_name("NativeOptionsRecipe.json").read_text())
    stock = json.loads(Path(__file__).with_name("PracticeRangeRecipe.json").read_text())["index"]
    stock_path = game / "content.vfx"
    index = bytearray(stock_path.read_bytes())
    verify(index, stock["sha256"], "Legacy archive index")
    archive = bytearray()
    files = recipe["files"]
    config, labels = add_options_rows(map_bytes(game, files["config.bin"]), recipe["menuHash"])
    for name, source in files.items():
        updated = config if name == "config.bin" else add_label(map_bytes(game, source), labels)
        packed = compress(updated)
        struct.pack_into("<HHIII", index, source["indexOffset"], 0, stock["archiveCount"],
                         len(archive), len(updated), len(packed))
        archive.extend(packed)
    archive.extend(struct.pack("<II", 0, 16) + bytes.fromhex(stock["guid"]))
    end = stock["archiveListEnd"]
    index[end:end] = ARCHIVE_NAME.encode() + b"\0" + struct.pack("<II", 0, len(archive))
    put(index, 24, stock["archiveCount"] + 1)
    destination.mkdir(parents=True, exist_ok=True)
    outputs = [(destination / ARCHIVE_NAME, archive), (destination / INDEX_NAME, index)]
    if practice_path:
        outputs.append((destination / PRACTICE_INDEX_NAME,
                        add_practice_options(practice_path, stock, index, recipe["files"])))
    if any(path.exists() for path, _ in outputs):
        raise FileExistsError("The output directory already contains VR Options assets")
    created = []
    try:
        for path, content in outputs:
            with path.open("xb") as stream:
                created.append(path)
                stream.write(content)
            print(path.name, sha256(content).hexdigest())
        # The VR loader accepts this index only alongside the verified stock
        # index from which it was generated. A later game update falls back.
        stamp = stock_path.stat().st_mtime_ns
        os.utime(destination / INDEX_NAME, ns=(stamp, stamp))
    except OSError:
        for path in created:
            path.unlink()
        raise


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--practice-index", type=Path,
                        help="Also generate an Options-enabled index from the installed firing range index")
    args = parser.parse_args()
    if args.game.resolve() == args.destination.resolve():
        parser.error("Generate assets in a separate output directory")
    build(args.game, args.destination, args.practice_index)
