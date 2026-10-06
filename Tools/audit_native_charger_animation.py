"""Audit fresh, identified body poses; generate offline C++ transfer fixtures."""
import argparse
import json
import struct
from pathlib import Path
import numpy as np


def audit(data, canonical):
    if data.get('schema') != 2 or data.get('source') != 'identified_native_body_pre_patch_cpu':
        raise ValueError('Unexpected capture schema/source')
    if not data.get('pump_observed') or not 1 <= len(data['samples']) <= 320:
        raise ValueError('Missing pump evidence or invalid count')
    root = np.eye(4); root[:3] = canonical[37:40]
    reference = None; maxima = np.zeros(13); fixtures=[]; changes=[]
    previous_time=-1; previous_serial=None; rejected=0
    for s in data['samples']:
        if s['ms'] <= previous_time: raise ValueError('Non-monotonic samples')
        previous_time=s['ms']
        if s['pump_serial'] != previous_serial:
            changes.append([s['ms'],s['pump_serial']]);previous_serial=s['pump_serial']
        if not s['valid'] or s['frame']!=s['source_frame'] or not s['pass_mask']&1:
            rejected+=1;continue
        if len(s['palette_words'])!=160:raise ValueError('Truncated pose')
        live=np.array(struct.unpack('<160f',struct.pack('<160I',*s['palette_words']))).reshape(40,4)
        if not np.isfinite(live).all():raise ValueError('Nonfinite pose')
        mats=np.repeat(np.eye(4)[None,:,:],13,axis=0);mats[:,:3]=live[1:40].reshape(13,3,4)
        if abs(np.linalg.det(mats[12,:3,:3]))<1e-8:raise ValueError('Singular root')
        relative=np.linalg.solve(mats[12],mats)
        if reference is None:reference=relative.copy()
        maxima=np.maximum(maxima,np.max(np.abs(relative-reference),axis=(1,2)))
        expected=canonical[:40].copy()
        for bone in range(12):expected[1+bone*3:4+bone*3]=(root@relative[bone])[:3]
        assert expected[37:40].tobytes()==canonical[37:40].tobytes()
        fixtures.append(np.concatenate((canonical[:40].ravel(),live.ravel(),expected.ravel())).astype('<f4').tobytes())
    if not fixtures:raise ValueError('No fresh poses')
    return dict(fresh_poses=len(fixtures),rejected_samples=rejected,pump_serial_changes=changes,
                duration_ms=previous_time,timed_out=data['timed_out'],away_frames=data['away_frames'],
                relative_bone_max_changes={str(b*3):float(maxima[b]) for b in range(13)},
                limitations='Bone motion, not a charge percentage. Timeout does not establish post-holster availability.'),fixtures


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('capture',type=Path);p.add_argument('palette',type=Path)
    p.add_argument('--report',type=Path);p.add_argument('--fixtures',type=Path)
    args=p.parse_args()
    canonical=np.frombuffer(args.palette.read_bytes(),dtype='<f4').reshape(-1,4)
    result,fixtures=audit(json.loads(args.capture.read_text()),canonical)
    if args.report:args.report.write_text(json.dumps(result,indent=2))
    if args.fixtures:args.fixtures.write_bytes(struct.pack('<I',len(fixtures))+b''.join(fixtures))
    print(json.dumps(result,indent=2))
