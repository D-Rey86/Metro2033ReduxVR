import struct
import unittest
from pathlib import Path
import tempfile
from audit_charger_startup_assets import material, dds_top, runtime_inputs, PARTS


class ArchiveChecks(unittest.TestCase):
    def test_canonical_runtime_transforms_cannot_be_removed_as_captures(self):
        with tempfile.TemporaryDirectory(prefix='metro-startup-assets-') as temporary:
            root = Path(temporary)
            identity = [1., 0., 0., 0., 0., 1., 0., 0., 0., 0., 1., 0., 0., 0., 0., 1.]
            for part in PARTS:
                (root / part).mkdir()
                (root / part / 'instance.bin').write_bytes(struct.pack('<16f', *identity))
            palette = [0.] * 964
            palette[148:160] = identity[:12]
            (root / 'body/cb8.bin').write_bytes(struct.pack('<964f', *palette))
            self.assertTrue(runtime_inputs(root)['runtime_inputs_valid'])
            self.assertFalse(runtime_inputs(root)['render_ready'])
            missing = root / PARTS[-1] / 'instance.bin'
            original = missing.read_bytes()
            missing.unlink()
            with self.assertRaises(FileNotFoundError):
                runtime_inputs(root)
            missing.write_bytes(original[:-1])
            with self.assertRaises(ValueError):
                runtime_inputs(root)
            missing.write_bytes(original)
            (root / 'body/cb8.bin').write_bytes(bytes(3856))
            with self.assertRaises(ValueError):
                runtime_inputs(root)

    def test_complete_small_chain(self):
        payload = struct.pack('<10I', 0x31414D43, 1, 40, 4, 4, 3, 71, 71, 0, 3) + bytes(24)
        desc, top = material(payload)
        self.assertEqual(desc['mips'], 3)
        self.assertEqual(len(top), 8)
        for malformed in (payload[:-1], payload + b'x', payload[:39]):
            with self.assertRaises(ValueError):
                material(malformed)

    def test_reject_invalid_header(self):
        header = [0x31414D43, 1, 40, 4, 4, 3, 71, 71, 0, 3]
        for field, value in ((0, 0), (1, 2), (2, 41), (3, 0), (4, 4097),
                             (5, 4), (6, 28), (7, 77), (8, 1), (9, 2)):
            changed = header.copy()
            changed[field] = value
            with self.assertRaises(ValueError):
                material(struct.pack('<10I', *changed) + bytes(24))

    def test_dds_bounds_and_kind(self):
        header = [0] * 31
        header[0], header[2], header[3] = 124, 4, 4
        header[18:21] = [32, 4, 0x31545844]
        data = b'DDS ' + struct.pack('<31I', *header) + bytes(8)
        self.assertEqual(dds_top(data)[0], {'width': 4, 'height': 4, 'format': 71})
        with self.assertRaises(ValueError):
            dds_top(data[:-1])
        for field, value in ((0, 0), (18, 0), (19, 0), (20, 0x30315844), (27, 512), (5, 2)):
            changed = header.copy()
            changed[field] = value
            with self.assertRaises(ValueError):
                dds_top(b'DDS ' + struct.pack('<31I', *changed) + bytes(8))


if __name__ == '__main__':
    unittest.main()
