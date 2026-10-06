import unittest
from audit_native_charger_preflight import audit


def fixture():
    return dict(schema=1, no_replay=True, acquired=63, routes=True, assembly=True,
                attempted=14, valid=14, pass_masks=[1, 30, 32], camera=14,
                screen_identity=4, cube_current_binding=6, generation=7, current_generation=7)


class Tests(unittest.TestCase):
    def test_success_is_structural_only(self):
        r = audit(fixture());self.assertTrue(r['structural_preflight_passed'])
        self.assertIn('No replay', r['limitation'])

    def test_each_missing_dependency_fails(self):
        for key in ('acquired', 'routes', 'assembly', 'attempted', 'valid', 'camera',
                    'screen_identity', 'cube_current_binding', 'current_generation'):
            d = fixture();d[key] = 0
            self.assertFalse(audit(d)['structural_preflight_passed'], key)

    def test_missing_last_pass(self):
        d = fixture();d['pass_masks'][1] = 14
        self.assertFalse(audit(d)['structural_preflight_passed'])

    def test_not_preflight(self):
        d = fixture();d['no_replay'] = False
        with self.assertRaises(ValueError): audit(d)


if __name__ == '__main__': unittest.main()
