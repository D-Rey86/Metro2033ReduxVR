import copy
import json
import unittest
from pathlib import Path
from audit_native_charger_live_sources import audit


class Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = Path(__file__).resolve().parents[1] / 'Builds/native-charger-phase-order-20260927/captured/native_charger_phase_order.json'
        if not path.exists():
            raise unittest.SkipTest('Local full-frame evidence is not distributed')
        cls.capture = json.loads(path.read_text())

    def test_recorded_projected_consumers(self):
        result = audit(self.capture)
        for segment, count in zip(result['segments'], (5, 6)):
            source = segment['sources']['projected_light']
            self.assertEqual(source['count'], count)
            self.assertTrue(source['matches_native_reference'])
            self.assertTrue(source['constants_fresh'])
            self.assertTrue(source['constants_consistent_between_consumers'])
            self.assertFalse(source['nonzero_direct_rgb_observed'])

    def test_sticky_slot_not_a_consumer(self):
        data = copy.deepcopy(self.capture)
        away = data['segments'][1]
        for entry in away['entries']:
            if entry['ps'] == '62476B887061B62E': entry['ps'] = '0000000000000000'
        source = audit(data)['segments'][1]['sources']['projected_light']
        self.assertEqual(source['count'], 0)
        self.assertFalse(source['stable'])
        self.assertFalse(source['constants_fresh'])

    def test_conflict_null_stale_and_other_route(self):
        for field, value, key in [('textures', None, 'stable'),
                                  ('light_frame', 0, 'constants_fresh'),
                                  ('light_words', [0] * 8, 'constants_consistent_between_consumers')]:
            data = copy.deepcopy(self.capture)
            entry = next(e for e in data['segments'][1]['entries'] if e['ps'] == '62476B887061B62E')
            if field == 'textures': entry[field][1] = '0000000000000000'
            else: entry[field] = value
            self.assertFalse(audit(data)['segments'][1]['sources']['projected_light'][key])
        data = copy.deepcopy(self.capture)
        for entry in data['segments'][1]['entries']:
            if entry['ps'] == '62476B887061B62E': entry['depth'] = '0'
        self.assertEqual(audit(data)['segments'][1]['sources']['projected_light']['count'], 0)

    def test_incomplete_capture_rejected(self):
        data = copy.deepcopy(self.capture)
        data['segments'][1]['overflow'] = True
        with self.assertRaises(ValueError): audit(data)


if __name__ == '__main__': unittest.main()
