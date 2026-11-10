"""Self-contained codec/layout guards; fixtures contain no game asset data."""
import math
import struct
import unittest
import numpy as np
from prepare_mounted_turret_pose import first_pose, prepare


def fixture(permutation=3, negative=False, bad_time=False):
    bones = [dict(index=i, name=f'b{i}', parent='', rotation4=[0,0,0,1],
                  translation3=[0,0,0]) for i in range(56)]
    # Two animated bones put the second translation/scale offsets after the
    # native table's big/little-endian boundary (swap_count=4, entries=6).
    raw = bytearray(56)
    struct.pack_into('>4IHHI', raw, 0, 3,0,0,0,0,0,0)
    offsets = []
    for slot in range(6):
        offsets.append(len(raw))
        endian = '>' if slot < 4 else '<'
        component = slot % 3
        if component == 0:
            header = (0x14 << 24) | (0x25 << 16) | 2
            packed = [100 | ((permutation >> 1) & 1),
                      200 | (permutation & 1), 300 | int(negative)]
            raw.extend(struct.pack(endian+'If2H6h', header, 1000.,
                                   1 if bad_time else 0,100, *packed,*packed))
        elif component == 1:
            raw.extend(struct.pack(endian+'I3f', 0x03020001,1.25,-2.5,3.75))
        else:
            raw.extend(struct.pack(endian+'I', 0x03070000))
    for i, offset in enumerate(offsets):
        struct.pack_into(('>' if i < 4 else '<')+'I', raw, 32+i*4, offset)
    struct.pack_into('>I', raw, 20, len(raw))
    metadata = bytearray(62)
    struct.pack_into('<I', metadata, 42, 56)
    chunks = {0:struct.pack('<IIH',15,4034360282,56),1:metadata,9:raw}
    motion = b''.join(struct.pack('<II',tag,len(data))+data for tag,data in chunks.items())
    return motion,bones


class Codec(unittest.TestCase):
    def test_component_permutation_and_sign(self):
        expected = [(1,-1,-1),(-1,1,-1),(-1,-1,1),(1,1,1)]
        for permutation in range(4):
            for negative in (False,True):
                with self.subTest(permutation=permutation,negative=negative):
                    motion,bones = fixture(permutation,negative)
                    pose = first_pose(motion,bones)
                    # Both sides of the endian transition must agree.
                    np.testing.assert_allclose(pose[0],pose[1],atol=1e-12)
                    np.testing.assert_allclose(np.diag(pose[0])[:3],expected[permutation],atol=.001)
                    np.testing.assert_allclose(pose[0][:3,3],[1.25,-2.5,3.75],atol=0)
                    np.testing.assert_allclose(pose[0][:3,:3].T@pose[0][:3,:3],np.eye(3),atol=1e-12)
                    signed = [pose[0][1,2],-pose[0][0,2],pose[0][0,1],pose[0][0,1]][permutation]
                    self.assertEqual(math.copysign(1,signed),-1 if negative else 1)

    def test_requires_first_authored_key(self):
        motion,bones = fixture(bad_time=True)
        with self.assertRaisesRegex(ValueError,'First key'):
            first_pose(motion,bones)

    def test_truncated_input_and_wrong_rig(self):
        motion,bones = fixture()
        with self.assertRaises(ValueError):
            first_pose(motion[:-1],bones)
        changed = bytearray(motion)
        struct.pack_into('<I',changed,8,14)
        with self.assertRaisesRegex(ValueError,'Unsupported motion'):
            first_pose(changed,bones)

    def test_unrelated_animation_cannot_be_installed_as_grip(self):
        motion,bones = fixture()
        with self.assertRaisesRegex(ValueError,'dshk_idle_front_0'):
            prepare(motion,{'skeleton':{'bones':bones}},'')


if __name__ == '__main__':
    unittest.main()
