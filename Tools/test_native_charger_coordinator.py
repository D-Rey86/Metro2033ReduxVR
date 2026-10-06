import unittest
from audit_native_charger_coordinator import audit


def fixture(rendered=True):
    return dict(schema=2, no_replay=not rendered, acquired=63, ready=True,
                attempted=14, valid=14, pass_masks=[1, 30, 32], generation=50,
                current_generation=50, complete_frames=4, last_complete_frame=100,
                failed_phases=0, draws=[8, 32, 8] if rendered else [0, 0, 0])


class Tests(unittest.TestCase):
    def test_modes(self):
        for rendered in (False, True):
            self.assertEqual(audit(fixture(rendered), rendered)['rendered'], rendered)

    def test_masks_alone_are_not_completion(self):
        for field, value in [('complete_frames', 0), ('failed_phases', 1), ('draws', [8, 31, 8]),
                             ('draws', [8, 32, 6]), ('current_generation', 51), ('acquired', 31),
                             ('pass_masks', [1, 14, 32]), ('schema', 1), ('no_replay', True)]:
            d = fixture();d[field] = value
            with self.assertRaises(ValueError): audit(d, True)

    def test_preflight_cannot_draw(self):
        d = fixture(False);d['draws'][0] = 2
        with self.assertRaises(ValueError): audit(d)


if __name__ == '__main__': unittest.main()
