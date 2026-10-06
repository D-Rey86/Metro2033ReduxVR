import struct
import unittest
from compare_native_pipeline_recipes import fields, compare


class PipelineDecode(unittest.TestCase):
    def recipe(self):
        data = bytearray(1252)
        struct.pack_into('<3I', data, 0, 0x31525043, 1, 1252)
        return data

    def test_frame_excluded_and_stencil_included(self):
        a, b = self.recipe(), self.recipe()
        struct.pack_into('<I', b, 16, 100)
        self.assertEqual(compare(a, b), {})
        struct.pack_into('<I', b, 412, 7)
        self.assertEqual(compare(a, b), {'stencilRef': [0, 7]})

    def test_float_and_padding(self):
        a, b = self.recipe(), self.recipe()
        struct.pack_into('<f', b, 416 + 5 * 52 + 4 * 4, 2.5)
        b[113] = 1
        self.assertEqual(compare(a, b), {'blend[0].padding': ['000000', '010000'],
                                         'sampler[5].lodBias': [0., 2.5]})

    def test_reject_other_abi(self):
        with self.assertRaises(ValueError):
            fields(bytes(1252))
        with self.assertRaises(ValueError):
            fields(self.recipe()[:-1])


if __name__ == '__main__':
    unittest.main()
