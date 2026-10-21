"""Synthetic corruption controls for the late-visible hand row permutation."""
import copy
import struct
import unittest

from remap_late_visible_hand_rig import remap


def fixture(side):
    short = "l" if side == "left" else "r"
    first, target, palm, late_palm = (0, 3, 51, 57) if side == "left" else (54, 72, 105, 126)
    bones = [dict(name="root", parent="", rotation4=[0, 0, 0, 1], translation3=[.1, .2, .3])]
    names = []
    for digit in range(5):
        parent = f"bip01_{short}_hand"
        for suffix in ("", "1", "2"):
            name = f"bip01_{short}_finger{digit}{suffix}"
            names.append(name)
            bones.append(dict(name=name, parent=parent, rotation4=[0, 0, 0, 1], translation3=[.01, .02, .03]))
            parent = name
    for suffix in ("foretwist", "foretwist1", "hand"):
        name = f"bip01_{short}_{suffix}"
        names.append(name)
        bones.append(dict(name=name, parent="root", rotation4=[0, 0, 0, 1], translation3=[.4, .5, .6]))
    old_rows = list(range(first, first + 54, 3))
    new_rows = list(range(target, target + 45, 3)) + [late_palm - 6, late_palm - 3, late_palm]
    normal = dict(skeleton=dict(bones=bones), mesh=dict(parts=[dict(part=1, palette=[
        dict(name=n, base_row=r) for n, r in zip(names, old_rows)])]))
    late = copy.deepcopy(normal)
    late["mesh"]["parts"][0] = dict(part=0, palette=[dict(name=n, base_row=r) for n, r in zip(names, new_rows)])
    raw = struct.pack("<4sIII12f", b"HFP2", 15, palm, 964, *range(12))
    for i in range(15):
        raw += struct.pack("<IIi36f", old_rows[i], i // 3, -1 if i % 3 == 0 else i - 1,
                           *(v + i * 100 for v in range(36)))
    raw += struct.pack("<964f", *range(964))
    return raw, normal, late, old_rows, new_rows


class RemapTests(unittest.TestCase):
    def test_overlapping_rows_read_immutable_source_and_preserve_endpoints(self):
        for side in ("left", "right"):
            source, normal, late, old, new = fixture(side)
            result, _ = remap(source, normal, late, 1, 0, side)
            self.assertEqual(result[16:64], source[16:64])
            for i in range(15):
                start = 64 + i * 156
                self.assertEqual(result[start + 4:start + 156], source[start + 4:start + 156])
            start = 64 + 15 * 156
            for a, b in zip(old, new):
                self.assertEqual(result[start + (b + 1) * 16:start + (b + 4) * 16],
                                 source[start + (a + 1) * 16:start + (a + 4) * 16])

    def test_corrupt_chain_and_nonfinite_endpoint_rejected(self):
        source, normal, late, _, _ = fixture("right")
        for offset, fmt, value in ((8, "I", 51), (64, "I", 0), (68, "I", 4),
                                   (72, "i", 14), (76, "f", float("nan"))):
            broken = bytearray(source)
            struct.pack_into("<" + fmt, broken, offset, value)
            with self.assertRaises(ValueError):
                remap(broken, normal, late, 1, 0, "right")
        for broken in (source[:-1], source + b"x", b"HFP1" + source[4:]):
            with self.assertRaises(ValueError):
                remap(broken, normal, late, 1, 0, "right")

    def test_foreign_layout_and_different_bind_rejected(self):
        source, normal, late, _, _ = fixture("left")
        altered = copy.deepcopy(late)
        altered["mesh"]["parts"][0]["palette"][0]["base_row"] += 3
        with self.assertRaises(ValueError):
            remap(source, normal, altered, 1, 0, "left")
        altered = copy.deepcopy(late)
        altered["skeleton"]["bones"][0]["translation3"][0] += .001
        with self.assertRaises(ValueError):
            remap(source, normal, altered, 1, 0, "left")


if __name__ == "__main__":
    unittest.main()
