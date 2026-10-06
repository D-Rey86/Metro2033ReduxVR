"""Decoder controls: hierarchy corruption and compact/global palette confusion."""
import struct
import unittest

from audit_native_hand_rig import mesh, skeleton


def chunk(kind, data):
    return struct.pack("<II", kind, len(data)) + data


def fixture_records():
    records = [("bip01_neck", "")]
    for side in ("l", "r"):
        parent = "bip01_neck"
        for part in ("clavicle", "upperarm", "forearm", "hand"):
            name = f"bip01_{side}_{part}"
            records.append((name, parent))
            parent = name
        for digit in range(5):
            name = f"bip01_{side}_finger{digit}"
            records.append((name, parent))
    # Record order does not define parent order. The real rig also references
    # parents later in the file, so tests must exercise that case.
    return records[1:] + records[:1]


def skeleton_bytes(records=None, rotation=(0, 0, 0, 1), marker=1):
    records = fixture_records() if records is None else records
    names = [""] + list(dict.fromkeys(value for record in records for value in record if value))
    body = struct.pack("<5I", 8, 123, 0, 1, len(records))
    body += b"".join(struct.pack("<II7fH", names.index(name), names.index(parent),
                                 *rotation, 0.1, 0, 0, marker) for name, parent in records)
    body += b"opaque remaining metadata"
    table = struct.pack("<I", len(names)) + b"".join(name.encode() + b"\0" for name in names)
    return b"\x14" + chunk(1, body) + chunk(2, table)


def mesh_bytes(ids=(7, 3), row=3, bad_index=False, weight=255):
    header = bytes((23, 4)) + bytes(62)
    part_header = bytes((23, 5)) + bytes(62)
    vertex = bytearray(32)
    vertex[22], vertex[26] = row, weight
    skin = bytes((len(ids), *ids)) + bytes(len(ids)*60) + struct.pack("<I", 3) + vertex*3
    indices = struct.pack("<5H", 1, 0, 0, 1, 3 if bad_index else 2)
    part = chunk(1, part_header) + chunk(4, indices) + chunk(5, skin)
    return chunk(1, header) + chunk(9, chunk(0, part))


class RigDecoderTests(unittest.TestCase):
    def test_parent_names_resolve_independently_of_record_order(self):
        rig = skeleton(skeleton_bytes())
        self.assertEqual(rig["count"], 19)
        self.assertEqual(rig["chains"]["l"]["arm"][-1], "bip01_l_hand")
        self.assertEqual(len(rig["chains"]["r"]["fingers"]), 5)
        self.assertGreater(rig["uninterpreted_tail"]["bytes"], 0)

    def test_compact_palette_is_not_global_skeleton_number(self):
        rig = skeleton(skeleton_bytes())
        parts, _ = mesh(mesh_bytes(), rig)
        mapping = parts[0]["palette"]
        self.assertEqual(mapping[1]["base_row"], 3)
        self.assertEqual(mapping[1]["first_float4"], 4)
        self.assertEqual(mapping[1]["skeleton_index"], 3)
        self.assertEqual(mapping[1]["name"], rig["bones"][3]["name"])
        self.assertEqual(mapping[1]["weighted_vertex_mentions"], 3)
        self.assertEqual(mapping[0]["weighted_vertex_mentions"], 0)

    def test_missing_and_cyclic_parents_rejected(self):
        for replacement in (("bip01_neck", "missing"), ("bip01_neck", "bip01_l_hand")):
            records = fixture_records()
            records[-1] = replacement
            with self.subTest(replacement=replacement), self.assertRaises(ValueError):
                skeleton(skeleton_bytes(records))

    def test_invalid_rotation_marker_version_and_truncation_rejected(self):
        controls = [skeleton_bytes(rotation=(float("nan"), 0, 0, 1)),
                    skeleton_bytes(rotation=(0, 0, 0, 2)), skeleton_bytes(marker=0),
                    b"\x13" + skeleton_bytes()[1:], skeleton_bytes()[:-1]]
        for data in controls:
            with self.subTest(size=len(data)), self.assertRaises(ValueError):
                skeleton(data)

    def test_bad_palette_row_index_and_weights_rejected(self):
        rig = skeleton(skeleton_bytes())
        for data in (mesh_bytes(ids=(7, 250)), mesh_bytes(ids=(7, 7)),
                     mesh_bytes(row=1), mesh_bytes(row=6),
                     mesh_bytes(bad_index=True), mesh_bytes(weight=254), mesh_bytes()[:-1]):
            with self.subTest(data=data[-12:]), self.assertRaises(ValueError):
                mesh(data, rig)


if __name__ == "__main__":
    unittest.main()
