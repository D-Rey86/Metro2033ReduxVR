import unittest
import json
from pathlib import Path
from audit_native_charger_cube_source import audit


def fixture():
    cube = dict(view='1234', resource='5678', dimension=9, format=28)
    return dict(schema=1, no_replay=True, consumer_scope='DrawIndexedInstanced',
                learned_cube=cube, exits=[dict(phase=p, frame=8, texture=cube.copy()) for p in (1, 2, 3)],
                transparent_consumers=dict(frame=8, count=12, changes=0, nulls=0, first='1234', last='1234'))


class Tests(unittest.TestCase):
    def test_unrelated_last_binding_does_not_disprove_consumers(self):
        d = fixture();d['exits'][1]['texture']['view'] = '9999'
        r = audit(d)
        self.assertTrue(r['consumers_match_learned_cube'])
        self.assertFalse(r['transparent_exit_matches'])

    def test_stale_missing_changed_or_null_consumers_not_evidence(self):
        for key, value in [('frame', 7), ('count', 0), ('changes', 1), ('nulls', 1), ('first', '9999'), ('last', '9999')]:
            d = fixture();d['transparent_consumers'][key] = value
            self.assertFalse(audit(d)['consumers_match_learned_cube'], key)

    def test_cube_shape_and_presence(self):
        d = fixture();self.assertTrue(audit(d)['learned_view_is_cube'])
        d['learned_cube']['dimension'] = 4
        self.assertFalse(audit(d)['learned_view_is_cube'])
        d = fixture();d['learned_cube']['view'] = '0'
        self.assertFalse(audit(d)['consumers_match_learned_cube'])

    def test_wrong_capture_rejected(self):
        d = fixture();d['no_replay'] = False
        with self.assertRaises(ValueError): audit(d)

    def test_archived_runtime_capture_when_available(self):
        path = Path(__file__).resolve().parents[1] / 'Builds/native-charger-cube-source-20260927/captured/native_charger_cube_source.json'
        if not path.exists():
            self.skipTest('Local runtime capture is not distributed')
        data = json.loads(path.read_text())
        result = audit(data)
        self.assertTrue(result['learned_view_is_cube'])
        self.assertTrue(result['consumers_match_learned_cube'])
        self.assertTrue(result['body_exit_matches'])
        self.assertTrue(result['transparent_exit_matches'])
        self.assertEqual(data['transparent_consumers']['count'], 41)
        self.assertEqual(data['transparent_consumers']['frame'], 3197)


if __name__ == '__main__': unittest.main()
