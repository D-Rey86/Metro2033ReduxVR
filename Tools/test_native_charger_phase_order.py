import copy
import unittest
from audit_native_charger_phase_order import audit


def fixture():
    segments = []
    for out, frame in ((True, 10), (False, 20)):
        entries = []
        for i in range(6):
            target = '1' if i == 0 else '2' if i < 5 else '3'
            entries.append(dict(ordinal=i, output_count=1, rtv=[target]+['0']*7, depth='4',
                vs='VS', ps='PS', native_slot=i if out else -1, ambient_valid=True, light_valid=True,
                ambient_frame=frame, light_frame=frame, ambient_buffer='5', light_buffer='6',
                ambient_words=[0, 0, 0, 1065353216], light_words=[0]*8))
        segments.append(dict(charger_out=out, frame=frame, finished=True,
                             overflow=False, state_changed=False, entries=entries))
    return dict(schema=1, source='logical_binding_cpu_snapshots', expired=False, segments=segments)


class Tests(unittest.TestCase):
    def test_routes(self):
        result = audit(fixture())
        self.assertEqual(result['segments'][1]['total_output_runs'], 3)
        self.assertEqual(result['segments'][1]['matching_runs'][1]['matching_native_routes'], [1, 2, 3, 4])

    def test_late_ambient_is_separate(self):
        data = fixture()
        data['segments'][1]['entries'][2]['ambient_words'][0] = 1065353216
        runs = audit(data)['segments'][1]['matching_runs'][1]['ambient_runs']
        self.assertEqual(len(runs), 3)

    def test_stale_not_silently_reused(self):
        data = fixture()
        data['segments'][1]['entries'][1]['light_frame'] -= 1
        run = audit(data)['segments'][1]['matching_runs'][1]
        self.assertEqual(run['stale_light_draws'], 1)
        self.assertIsNone(run['ambient_runs'][0]['value'])

    def test_reject_bad_capture(self):
        for key in ('overflow', 'state_changed'):
            data = fixture();data['segments'][0][key] = True
            with self.assertRaises(ValueError): audit(data)
        data = fixture();data['segments'][0]['entries'][3]['native_slot'] = -1
        with self.assertRaises(ValueError): audit(data)

    def test_not_same_phase_when_depth_changes(self):
        data = fixture();data['segments'][1]['entries'][1]['depth'] = '0'
        runs = audit(data)['segments'][1]['matching_runs']
        self.assertEqual(runs[1]['first'], 2)


if __name__ == '__main__':
    unittest.main()
