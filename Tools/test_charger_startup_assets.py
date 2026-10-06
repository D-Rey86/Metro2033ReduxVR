import struct
import unittest
from audit_charger_startup_assets import material, dds_top


class ArchiveChecks(unittest.TestCase):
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
