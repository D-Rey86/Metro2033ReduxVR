from pathlib import Path
import struct,re,json,numpy as np
r=Path('Builds/prologue-body-grab-20260930');d=(r/'prologue-contact-vertices.bin').read_bytes();ix=np.fromfile(r/'prologue-contact-indices.bin',dtype='<u2');ids=np.unique(np.r_[ix[10614:17088],ix[20742:21252]])
pos=np.array([struct.unpack_from('<3h',d,i) for i in range(0,len(d),32)])/4096
bones=np.array([struct.unpack_from('<4B',d,i+20) for i in range(0,len(d),32)]);weights=np.array([struct.unpack_from('<4B',d,i+24) for i in range(0,len(d),32)])/255
h=Path('ThirdParty/3Dmigoto/DirectX11/EmbeddedPrologueLeftHandPose.h').read_text();p=np.array([float(x) for x in re.findall(r'([-+\d.eE]+)f\b',h)]).reshape(19,3,4)
print('bones',set(bones[ids][weights[ids]>0]),'bounds',pos[ids].min(0),pos[ids].max(0));assert set(bones[ids][weights[ids]>0])<=set(range(0,57,3))
def skin(scale):return np.array([sum(w*(p[b//3]@np.r_[pos[v]*scale,1]) for b,w in zip(bones[v],weights[v]) if w) for v in ids])
src=Path('ThirdParty/3Dmigoto/DirectX11/HackerContext.cpp').read_text()
src=src.replace('#include "PreferredLeftHandPoseRows.inl"',Path('ThirdParty/3Dmigoto/DirectX11/PreferredLeftHandPoseRows.inl').read_text())
block=re.search(r'prologueCentreCoeffs\[\] = \{(.*?)\n\t\};',src,re.S)[1];center=np.zeros(3)
for b,vals in re.findall(r'\{(\d+),\s*\{([^}]+)\}',block):center+=p[int(b)//3]@np.array([float(x.rstrip('f')) for x in vals.split(',')])
assert np.max(np.abs(center-skin(1).mean(0)))<1e-6,(center,skin(1).mean(0))
# Match the existing sleeve-facing wrist selection, and actual VS decode 12/32768.
contact=skin(1.5)[pos[ids,0]<-.525];center=contact.mean(0);_,_,basis=np.linalg.svd(contact-center,full_matrices=False)
# Deterministic right-handed PCA frame.
if np.linalg.det(basis)<0:basis[2]*=-1
local=(contact-center)@basis.T;bc=(local.max(0)+local.min(0))/2@basis+center;half=np.ptp(local,axis=0)/2
m=np.c_[basis.T,bc];print('hand vertices',len(ids),'contact vertices',len(contact),'matrix',m.reshape(-1).tolist(),'half',half.tolist());assert np.all(np.abs((contact-bc)@basis.T)<=half+1e-7)
header=Path('ThirdParty/3Dmigoto/DirectX11/PrologueHandContact.h').read_text()
stored=np.array([float(v) for v in re.findall(r'([-+\d.eE]+)f',re.search(r'm\[12\]=\{([^}]+)',header)[1])]).reshape(3,4)
half=np.array([float(v) for v in re.findall(r'([-+\d.eE]+)f',re.search(r'HalfSize\(\)\{return \{([^}]+)',header)[1])])
assert np.max(np.abs(stored[:,:3].T@stored[:,:3]-np.eye(3)))<1e-7
assert np.all(np.abs((contact-stored[:,3])@stored[:,:3])<=half+1e-7)
assert len(ids)==1344 and len(contact)==1223
print('PASS: independent prologue landmark and all 1223 contact vertices match shipped box')

# The syringe grip must follow this skeleton's palm instead of the normal
# model origin. Compare the shipped retarget with both native skin palettes.
bases=list(map(int,re.findall(r'\d+',re.search(r'gameplayLeftBones\[\] = \{(.*?)\};',src,re.S)[1])))
normal=np.array([float(v) for v in re.findall(r'([-+\d.eE]+)f\b',re.search(r'kEmbeddedPreferredLeftBoneRows\[.*?= \{(.*?)\n\t\};',src,re.S)[1])]).reshape(-1,3,4)
a=np.eye(4);a[:3]=p[18];b=np.eye(4);b[:3]=normal[bases.index(51)]
retarget=np.array([float(v) for v in re.findall(r'([-+\d.eE]+)f',re.search(r'ModelFromNormalPalm\(\).*?m\[12\]=\{([^}]+)',header,re.S)[1])]).reshape(3,4)
assert np.max(np.abs(retarget-(a@np.linalg.inv(b))[:3]))<1e-7
print('PASS: syringe palm retarget matches both native palettes')
