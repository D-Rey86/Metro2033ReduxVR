import unittest
import json
from pathlib import Path
from audit_native_charger_boundary_gpu import audit


def fixture():
    samples = []
    for k, frame in enumerate((10, 10, 20)):
        constants = [dict(slot=slot, hr=0, first_constant=0, num_constants=16,
                     cpu_valid=True, cpu_frame=frame, cpu_buffer='1', gpu_buffer='1',
                     cpu=[0]*20, gpu=[0]*20) for slot in (3, 12)]
        samples.append(dict(kind=k, frame=frame, taken=True, constants=constants,
                            rtv=['2']+['0']*7, depth='3', textures=['0']*4))
    return dict(schema=1, purpose='native_glow_and_transparent_exit_gpu_validation', samples=samples)


class Tests(unittest.TestCase):
    def test_archived_game_capture_when_available(self):
        path = Path(__file__).resolve().parents[1] / 'Builds/native-charger-boundary-gpu-20260927/captured/native_charger_boundary_gpu.json'
        if not path.exists(): self.skipTest('Local game capture not distributed')
        r = audit(json.loads(path.read_text()))
        self.assertTrue(r['out_boundary_matches_native_ambient'])
        self.assertTrue(r['out_boundary_matches_native_light'])
        for s in r['samples']:
            self.assertTrue(s['same_output_as_native'])
            for c in s['constants'].values():
                self.assertTrue(c['current_cpu'] and c['same_buffer'] and c['relevant_words_match'])

    def test_matches(self):
        self.assertTrue(audit(fixture())['out_boundary_matches_native_ambient'])

    def test_untracked_write_is_visible(self):
        d = fixture();d['samples'][1]['constants'][0]['gpu'][16] = 123
        r = audit(d)
        self.assertFalse(r['out_boundary_matches_native_ambient'])
        self.assertFalse(r['samples'][1]['constants'][3]['relevant_words_match'])

    def test_stale_and_different_buffer_reported(self):
        d = fixture();c = d['samples'][2]['constants'][1]
        c['cpu_frame'] -= 1;c['gpu_buffer'] = '8'
        r = audit(d)['samples'][2]['constants'][12]
        self.assertFalse(r['current_cpu']);self.assertFalse(r['same_buffer'])

    def test_missing_and_subrange_rejected(self):
        d = fixture();d['samples'][2]['taken'] = False
        with self.assertRaises(ValueError): audit(d)
        d = fixture();d['samples'][0]['constants'][0]['first_constant'] = 16
        with self.assertRaises(ValueError): audit(d)


if __name__ == '__main__': unittest.main()
