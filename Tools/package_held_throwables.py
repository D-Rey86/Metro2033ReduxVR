"""Package existing measured grips; do not author/adjust a new item transform."""
import argparse, hashlib, json, re, shutil, struct
from pathlib import Path
import numpy as np

ap=argparse.ArgumentParser()
ap.add_argument('--evidence',type=Path,required=True)
ap.add_argument('--assets',type=Path,required=True)
ap.add_argument('--native-items',type=Path,required=True)
ap.add_argument('--header',type=Path,required=True)
ap.add_argument('--variant-alignment',type=Path,required=True)
a=ap.parse_args(); r=a.evidence
def affine(m):
 out=np.eye(4);out[:3]=np.asarray(m).reshape(3,4);return out
source=Path('ThirdParty/3Dmigoto/DirectX11/HealingGeometry.h').read_text()
grip_source=source.split('inline const float* ModelFromGrip(){',1)[1].split('return m;',1)[0]
clearance=float(re.search(r'constexpr float clearance=([\d.]+)f;',grip_source).group(1))
expressions=re.search(r'static const float m\[12\]=\{([^}]+)',grip_source).group(1).split(',')
left_values=[]
for expression in expressions:
 expression=re.sub(r'(?<=\d)f\b','',expression).replace('clearance',repr(clearance)).strip()
 if not re.fullmatch(r'[\d.eE+\-*/()\s]+',expression):raise ValueError('Unsupported grip expression')
 left_values.append(float(eval(expression,{'__builtins__':{}},{})))
assert len(left_values)==12
left=affine(left_values)
right_source=Path('ThirdParty/3Dmigoto/DirectX11/HealingRightGrip.h').read_text()
numbers=re.search(r'static const float m\[12\]=\{([^}]+)',right_source).group(1)
right_bind=affine([float(x.strip().rstrip('f')) for x in numbers.split(',')])
audit=json.loads((r/'authored-grip-palm-reference-audit-20261010-183.json').read_text())
references=[left,affine(audit['right']['palmSkin'])@right_bind]
props={0:['measured-left-knife-grip-20261010-217.npz','measured-right-knife-grip-20261010-223.npz'],
       1:['measured-grenade-grip-34.npz','measured-right-retargeted-grenade-grip-20261010-204.npz']}
alignments={row['name']:row for row in json.loads(a.variant_alignment.read_text())}
regular_raw=(a.native_items/'grenade/body/vertices.bin').read_bytes()
regular_points=np.array([struct.unpack_from('<3h',regular_raw,i) for i in range(0,len(regular_raw),32)])*3/8192
rows=[]; transforms=np.zeros((2,4,12)); bounds=[]
for item,name in enumerate(['knife','grenade','sticky','incendiary']):
 raw=(a.native_items/name/'body/vertices.bin').read_bytes()
 points=np.array([struct.unpack_from('<3h',raw,i) for i in range(0,len(raw),32)])*3/8192
 offset=np.zeros(3)
 if item>1:
  alignment=alignments[name]
  assert hashlib.sha256(raw).hexdigest()==alignment['sha256']
  assert hashlib.sha256(regular_raw).hexdigest()==alignment['regularSha256']
  offset=np.array(alignment['metresOffset'])
 indices=np.frombuffer((a.native_items/name/'body/indices.bin').read_bytes(),dtype='<u4')
 selected=points[np.unique(indices)]
 if item==0:selected=selected[selected[:,2]<=-.00439453125]
 else:
  body=json.loads((r/'measured-grenade-grip-23.json').read_text())['bodyBand']
  selected=selected[(selected[:,2]>=body[0]+offset[2])&(selected[:,2]<=body[1]+offset[2])]
 centre=np.array([-.5,-9.5,-.5] if item==0 else [-.5,-.5,169.5])*3/8192
 rotation=np.array([[1,0,0],[0,0,-1],[0,1,0]] if item==0 else [[1,0,0],[0,0,1],[0,-1,0]])
 mount=(selected-centre)@rotation.T
 if item==0:
  # Pickup includes the exact rendered pouch as well as the exposed handle.
  # This changes contact bounds only; held reference transforms stay unchanged.
  holder=a.native_items/'knife-holder/body'
  holder_raw=(holder/'vertices.bin').read_bytes()
  holder_points=np.array([struct.unpack_from('<3h',holder_raw,i) for i in range(0,len(holder_raw),32)])*3/8192
  holder_indices=np.frombuffer((holder/'indices.bin').read_bytes(),dtype='<u4')
  holder_points=holder_points[np.unique(holder_indices)]-np.array([-9,-37.5,26])*3/8192
  holder_points[:,2]+=(75+56.5)*3/8192+.002 # BodyThrowableGeometry::HolderBacking(0)
  mount=np.vstack([mount,holder_points])
 bounds.append(np.r_[mount.min(0),mount.max(0)])
 for side in range(2):
  target=np.load(r/props[min(item,1)][side])['item']
  fit_points=points if item<2 else regular_points
  fit=np.linalg.lstsq(np.c_[fit_points,np.ones(len(fit_points))],target,rcond=None)[0].T
  if item>1:
   fit[:,3]-=fit[:,:3]@offset
   target=np.c_[points,np.ones(len(points))]@fit.T
  error=float(np.max(np.abs(np.c_[points,np.ones(len(points))]@fit.T-target)))
  assert error<1e-6 and abs(np.linalg.det(fit[:,:3])-1)<1e-5
  reference=(np.linalg.inv(references[side])@affine(fit))[:3]
  assert np.max(np.abs(references[side][:3]@affine(reference)-fit))<1e-7
  transforms[side,item]=reference.flatten()
  rows.append({'item':name,'hand':side,'meshSha256':hashlib.sha256(raw).hexdigest(),'fitMaxError':error,'referenceFromItem':reference.tolist()})
profiles=[]
for family in ['normal','late']:
 for side in ['left','right']:
  for item in ['knife','regular']:
   if family=='normal':
    number=222 if item=='knife' else 206 if side=='left' else 202
    source=r/f'{item}-held-{side}-native-profile-20261010-{number}.rig'
   elif item=='knife':source=r/f'knife-held-late-{side}-contact-20261010-266.rig'
   else:source=r/f'regular-held-late-{side}-20261010-240/runtime.rig'
   dest=a.assets/f'{item}-{family}-{side}.rig';dest.parent.mkdir(parents=True,exist_ok=True)
   if dest.exists():assert dest.read_bytes()==source.read_bytes()
   else:shutil.copyfile(source,dest)
   profiles.append({'path':str(dest),'sha256':hashlib.sha256(dest.read_bytes()).hexdigest()})
def floats(row):return ','.join(f'{v:.10g}f' if '.' in f'{v:.10g}' or 'e' in f'{v:.10g}' else f'{v:.10g}.f' for v in row)
text='#pragma once\n// Generated by Tools/package_held_throwables.py from exact measured native meshes.\nnamespace BodyThrowableHeldGeometry {\n'
text+='inline unsigned GripProfile(unsigned item){return item<4?(item?1u:0u):2u;}\n'
text+='inline unsigned AvailableItems(unsigned profiles){return (profiles&1u)|((profiles&2u)?14u:0u);}\n'
text+='inline const float* ReferenceFromItem(unsigned hand,unsigned item){\n static const float pose[2][4][12]={\n'
for side in range(2):text+='  {'+','.join('{'+floats(transforms[side,item])+'}' for item in range(4))+'},\n'
text+=' };return hand<2&&item<4?pose[hand][item]:nullptr;\n}\n'
text+='inline const float* PickupBounds(unsigned item){\n static const float bounds[4][6]={'+','.join('{'+floats(row)+'}' for row in bounds)+'};\n return item<4?bounds[item]:nullptr;\n}\n}\n'
a.header.parent.mkdir(parents=True,exist_ok=True);a.header.write_text(text)
(a.assets/'measurement.json').write_text(json.dumps({'grips':rows,'pickupBounds':np.asarray(bounds).tolist(),'profiles':profiles,'variantAlignment':alignments},indent=2))
print(json.dumps({'maxFitError':max(row['fitMaxError'] for row in rows),'profiles':len(profiles),'header':str(a.header)}))
