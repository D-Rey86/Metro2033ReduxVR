import unittest
import numpy as np
from audit_native_gauge_transfer import transfer


class TransferTests(unittest.TestCase):
    def palette(self):
        p = np.arange(160, dtype=np.float32).reshape(40, 4)
        p[37:40] = np.eye(4)[:3]
        return p

    def test_common_pose_cancels(self):
        root = np.eye(4); root[:3, 3] = [8, 2, -4]
        root[:2, :2] = [[0, -1], [1, 0]]
        p = self.palette()
        result = transfer(p, root, root)
        np.testing.assert_allclose(result[13:16], np.eye(4)[:3])
        np.testing.assert_array_equal(result[:13], p[:13])
        np.testing.assert_array_equal(result[16:], p[16:])

    def test_independent_needle_and_repaired_root(self):
        root = np.eye(4); root[:3, 3] = [8, 2, -4]
        needle_local = np.eye(4); needle_local[:2, :2] = [[0, -1], [1, 0]]
        p = self.palette(); p[37:40, 3] = [1, 3, 5]
        expected = np.eye(4); expected[:3] = p[37:40]
        np.testing.assert_allclose(transfer(p, root, root @ needle_local)[13:16],
                                   (expected @ needle_local)[:3])

    def test_reject_invalid(self):
        with self.assertRaises(ValueError): transfer(self.palette()[:39], np.eye(4), np.eye(4))
        with self.assertRaises(ValueError): transfer(self.palette(), np.zeros((4,4)), np.eye(4))
        p = self.palette(); p[0,0] = np.nan
        with self.assertRaises(ValueError): transfer(p, np.eye(4), np.eye(4))


if __name__ == '__main__': unittest.main()
