import copy
import json
import unittest
from pathlib import Path
from audit_native_ambient_timeline import audit


class TimelineAuditTests(unittest.TestCase):
    def setUp(self):
        self.data = json.loads((Path(__file__).resolve().parents[1] /
            'Builds/native-ambient-timeline-20260926/captured/native_ambient_timeline.json').read_text())

    def test_capture(self):
        result = audit(self.data)
        self.assertEqual([s['draws'] for s in result['segments']], [26, 31])
        self.assertEqual(result['holstered_matches_native_ambient'], list(range(5, 31)))
        self.assertFalse(result['native_glow_nonzero_direct_light'])
        self.assertTrue(all(not s['nonzero_direct_light_draws'] for s in result['segments']))

    def test_nonzero_light_is_reported(self):
        self.data['segments'][0]['entries'][24]['light_words'][4] = 0x3f800000
        result = audit(self.data)
        self.assertTrue(result['native_glow_nonzero_direct_light'])
        self.assertEqual(result['segments'][0]['nonzero_direct_light_draws'], [24])

    def test_fire_flashlight_uses_different_transition_shader(self):
        path = Path(__file__).resolve().parents[1] / 'Builds/native-ambient-timeline-20260926/captured/native_ambient_timeline.fire-flashlight.json'
        result = audit(json.loads(path.read_text()))
        self.assertEqual([s['draws'] for s in result['segments']], [29, 25])
        self.assertFalse(result['native_glow_nonzero_direct_light'])
        self.assertNotEqual(result['segments'][0]['runs'][1]['ps'], result['segments'][1]['runs'][1]['ps'])
        self.assertEqual(result['holstered_matches_native_ambient'], list(range(5, 25)))

    def test_reject_incomplete_or_stale(self):
        for key in ('overflow', 'state_changed'):
            bad = copy.deepcopy(self.data)
            bad['segments'][0][key] = True
            with self.assertRaises(ValueError): audit(bad)
        for key, value in [('ambient_valid', False), ('light_frame', 0),
                           ('ordinal', 9), ('ambient_words', [0x7fc00000] * 4)]:
            bad = copy.deepcopy(self.data)
            bad['segments'][0]['entries'][0][key] = value
            with self.assertRaises(ValueError): audit(bad)

    def test_mismatch_is_not_success(self):
        for e in self.data['segments'][1]['entries']:
            e['ambient_words'] = [0] * 4
        self.assertEqual(audit(self.data)['holstered_matches_native_ambient'], [])


if __name__ == '__main__':
    unittest.main()
