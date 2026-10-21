import copy
import unittest
from prepare_native_arm_rig import prepare


def fixture():
    bones = []
    def bone(name, parent, point):
        bones.append(dict(name=name, parent=parent, rotation4=[0,0,0,1], translation3=point))
    bone('neck', '', [0,.1,0])
    channels = []
    for side, sign in [('l',-1),('r',1)]:
        c,u,f,h=[f'bip01_{side}_{part}' for part in ('clavicle','upperarm','forearm','hand')]
        bone(c,'neck',[sign*.1,0,0]);bone(u,c,[sign*.1,0,0])
        bone(f,u,[.3,0,0]);bone(h,f,[.2,0,0])
        for root,parent,distance in [(f'bip01_{side}uparmtwist',u,.15),(f'bip01_{side}_foretwist',f,.1)]:
            bone(root,parent,[0,0,0]);bone(root+'1',root,[distance,0,0]);channels.extend([root,root+'1'])
    def part(names, index):
        return dict(part=index,index_count=12,vertices_sha256='synthetic',indices_sha256='synthetic',
            palette=[dict(name=name,compact_slot=n,base_row=3*n,first_float4=1+3*n,weighted_vertex_mentions=1)for n,name in enumerate(names)])
    return dict(skeleton=dict(bones=bones,sha256='synthetic'),mesh=dict(sha256='synthetic',parts=[part(channels,0),part([channels[2],channels[3],'bip01_l_hand',channels[6],channels[7],'bip01_r_hand'],1)]))


class ArmRigTest(unittest.TestCase):
    def test_measured_lengths_and_compact_parts(self):
        result=prepare(fixture())
        self.assertAlmostEqual(result['arms']['l']['upper_length'],.3)
        self.assertAlmostEqual(result['arms']['r']['lower_length'],.2)
        self.assertAlmostEqual(result['arms']['l']['channels'][1]['distance_from_hinge'],.15)
        self.assertEqual(result['parts'][1]['palm_rows'],dict(l=6,r=15))
        # The same joint has different rows in the two compact part tables.
        self.assertEqual(result['parts'][0]['channels'][2]['base_row'],6)
        self.assertEqual(result['parts'][1]['channels'][0]['base_row'],0)
        self.assertEqual(result['parts'][0]['other_weighted_arm_rows'],[])
        report=fixture()
        report['mesh']['parts'][0]['palette'].append(dict(name='bip01_l_upperarm',compact_slot=8,base_row=24,first_float4=25,weighted_vertex_mentions=10))
        self.assertEqual(prepare(report)['parts'][0]['other_weighted_arm_rows'][0]['base_row'],24)

    def test_invalid_rigs_fail(self):
        cases=[]
        f=fixture();f['skeleton']['bones'].append(copy.deepcopy(f['skeleton']['bones'][0]));cases.append(f)
        f=fixture();f['skeleton']['bones'][0]['parent']='bip01_l_hand';cases.append(f)
        f=fixture();f['skeleton']['bones'][0]['parent']='missing';cases.append(f)
        f=fixture();f['skeleton']['bones'][3]['translation3']=[0,0,0];cases.append(f)
        f=fixture();f['skeleton']['bones'][2]['parent']='neck';cases.append(f)
        f=fixture();f['skeleton']['bones'][0]['rotation4']=[0,0,0,2];cases.append(f)
        f=fixture();f['skeleton']['bones'][0]['translation3'][0]=float('nan');cases.append(f)
        f=fixture();f['mesh']['parts'][0]['palette'][0]['first_float4']=0;cases.append(f)
        f=fixture();f['mesh']['parts'][0]['palette'][0]['base_row']=3;cases.append(f)
        f=fixture();f['mesh']['parts'][0]['palette'][1]['name']=f['mesh']['parts'][0]['palette'][0]['name'];cases.append(f)
        for case in cases:
            with self.subTest(case=cases.index(case)),self.assertRaises(ValueError):prepare(case)


if __name__=='__main__':unittest.main()
