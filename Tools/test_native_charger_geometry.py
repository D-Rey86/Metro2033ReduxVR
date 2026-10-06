"""Unit checks for shader-derived CPU inspection, not runtime visual acceptance."""
import unittest
import numpy as np
from inspect_native_charger_geometry import skin_matrix


class SkinningTests(unittest.TestCase):
    def setUp(self):
        self.palette = np.arange(100 * 4, dtype=float).reshape(100, 4)

    def test_z_uses_row_offset_not_bone_index(self):
        actual, used = skin_matrix([0, 0, 36, 0], [0, 0, 1, 0], self.palette)
        np.testing.assert_array_equal(actual, self.palette[37:40])
        self.assertEqual(used, [36])

    def test_nested_branches_not_generic_four_weight_sum(self):
        actual, used = skin_matrix([3, 6, 9, 12], [.2, 0, .7, .1], self.palette)
        np.testing.assert_allclose(actual, .7 * self.palette[10:13])
        self.assertEqual(used, [9])

    def test_all_authored_rows_preserved(self):
        actual, used = skin_matrix([3, 6, 9, 12], [.1, .2, .3, .4], self.palette)
        expected = sum(w * self.palette[b + 1:b + 4]
                       for b, w in zip([3, 6, 9, 12], [.1, .2, .3, .4]))
        np.testing.assert_allclose(actual, expected)
        self.assertEqual(used, [9, 6, 3, 12])

    def test_palette_overrun_rejected(self):
        with self.assertRaises(ValueError):
            skin_matrix([0, 0, 99, 0], [0, 0, 1, 0], self.palette)


if __name__ == '__main__':
    unittest.main()
