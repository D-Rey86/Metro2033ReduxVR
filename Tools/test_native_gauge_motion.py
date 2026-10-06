import struct
import unittest
import numpy as np
from audit_native_gauge_motion import audit


def words(m):
    return list(struct.unpack('<12I', struct.pack('<12f', *m[:3].flatten())))


class GaugeTests(unittest.TestCase):
    def data(self, move=False):
        samples=[]
        for i in range(4):
            a=i*.3
            root=np.eye(4);root[:2,:2]=[[np.cos(a),-np.sin(a)],[np.sin(a),np.cos(a)]]
            root[:3,3]=[i,2*i,-i]
            relative=np.eye(4)
            a=i*.15 if move else 0
            relative[:2,:2]=[[np.cos(a),-np.sin(a)],[np.sin(a),np.cos(a)]]
            samples.append(dict(ms=100*i,frame=i,source_frame=i,valid=True,buffer='1',
                                root_words=words(root),needle_words=words(root@relative)))
        return dict(schema=1,source='pre_patch_cpu_bone_palette',needle_offset=12,root_offset=36,samples=samples)

    def test_common_motion_cancels(self):
        self.assertLess(audit(self.data())['max_relative_matrix_change'],1e-6)

    def test_needle_motion_survives(self):
        self.assertGreater(audit(self.data(True))['max_relative_matrix_change'],.4)

    def test_stale_rejected(self):
        data=self.data();data['samples'][1]['source_frame']=100
        self.assertEqual(audit(data)['rejected_samples'],1)

    def test_singular_rejected(self):
        data=self.data();data['samples'][1]['root_words']=[0]*12
        with self.assertRaises(ValueError):audit(data)

    def test_trigger_state_preserved(self):
        data=self.data(True)
        for i,s in enumerate(data['samples']):s['trigger_down']=i==1
        self.assertEqual([s['trigger_down'] for s in audit(data)['samples']],
                         [False,True,False,False])

    def test_legacy_trigger_unknown(self):
        self.assertTrue(all(s['trigger_down'] is None for s in audit(self.data())['samples']))

    def test_invalid_trigger_rejected(self):
        data=self.data();data['samples'][0]['trigger_down']='false'
        with self.assertRaises(ValueError):audit(data)


if __name__=='__main__':unittest.main()
