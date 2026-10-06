import copy
import unittest
import numpy as np
from audit_native_charger_mount_inputs import audit


def fixture():
    common = np.array([[0, 0, 1, .4], [0, 1, 0, -.3], [-1, 0, 0, .8], [0, 0, 0, 1.]])
    mount = np.array([[1, 0, 0, .05], [0, 1, 0, -.66], [0, 0, 1, .18]])
    eyes = []
    for x in (-.027, .036):
        view = np.eye(4);view[0, 3] = -x
        correction = view @ common
        projection = np.array([[1.2, 0, .13, 0], [0, 1.1, -.06, 0], [0, 0, 1.01, -.1], [0, 0, 1, 0]])
        eyes.append(dict(correction=correction[:3].ravel().tolist(), projection=projection.ravel().tolist(),
                         camera_projection=(projection @ correction).ravel().tolist(), eye_offset=[x, 0, 0]))
    return dict(schema=2, no_replay=True, generation=2, current_generation=2,
                phases=[dict(phase=p, frame=10, camera_frame=10, valid=True, grabbed=False,
                             mount=mount.ravel().tolist(), eyes=copy.deepcopy(eyes)) for p in (1, 2)])


class Tests(unittest.TestCase):
    def test_rotated_translated_asymmetric_eyes(self):
        result, fixtures = audit(fixture())
        self.assertEqual(len(fixtures), 4)
        np.testing.assert_array_equal(fixtures[0][:12], fixtures[1][:12])
        self.assertAlmostEqual(result['phases'][0]['relative_eye'][0][3], -.063)

    def test_stale_unknown_changed_and_grabbed(self):
        for field, value in [('valid', False), ('grabbed', True), ('camera_frame', 9)]:
            d = fixture();d['phases'][0][field] = value
            with self.assertRaises(ValueError): audit(d)
        d = fixture();d['current_generation'] = 3
        with self.assertRaises(ValueError): audit(d)

    def test_wrong_projection_and_wrong_offset_rejected(self):
        for field in ('camera_projection', 'eye_offset'):
            d = fixture();d['phases'][0]['eyes'][0][field][0] += .1
            with self.assertRaises(AssertionError): audit(d)

    def test_old_capture_cannot_claim_head_center(self):
        d = fixture();d['schema'] = 1
        with self.assertRaises(ValueError): audit(d)


if __name__ == '__main__': unittest.main()
