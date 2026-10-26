"""Offline measurement of the native normal left-hand contact mesh."""
from pathlib import Path
import argparse
import re
import struct
import numpy as np

root = Path(__file__).resolve().parents[1]
source = (root/'ThirdParty/3Dmigoto/DirectX11/HackerContext.cpp').read_text()
source = source.replace('#include "PreferredLeftHandPoseRows.inl"',
    (root/'ThirdParty/3Dmigoto/DirectX11/PreferredLeftHandPoseRows.inl').read_text())
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--reference-folder', type=Path,
    default=Path('C:/Projects/Metro2033ReduxVR/Builds/normal-hand-reference'))
folder = parser.parse_args().reference_folder
data = (folder/'vertices.bin').read_bytes()
positions = np.array([struct.unpack_from('<3h', data, i) for i in range(0,len(data),32)])*(12/32768)
print('Bind bounds:', positions.min(0), positions.max(0))
block = re.search(r'gameplayLeftBones\[\] = \{(.*?)\};', source, re.S)[1]
bases = [int(n) for n in re.findall(r'\d+',block)]
block = re.search(r'kEmbeddedPreferredLeftBoneRows\[.*?= \{(.*?)\n\t\};',source,re.S)[1]
values = [float(n) for n in re.findall(r'([-+]?\d*\.\d+(?:e[-+]?\d+)?)f',block)]
palette = dict(zip(bases,np.array(values).reshape(-1,3,4)))
indices = struct.unpack('<12132H',(folder/'indices.bin').read_bytes())
adj = {n:set() for n in indices}
for start in range(0,len(indices),3):
    triangle=indices[start:start+3]
    for n in triangle: adj[n].update(triangle)
while adj:
    pending=[next(iter(adj))]; component=set()
    while pending:
        n=pending.pop()
        if n not in adj:continue
        component.add(n);pending.extend(adj.pop(n))
    ids=sorted(component)
    print('Component:',len(ids),'bind:',positions[ids].min(0),positions[ids].max(0))
    posed=[]
    for n in ids:
        bones=struct.unpack_from('<4B',data,n*32+20)
        weights=struct.unpack_from('<4B',data,n*32+24)
        if any(w and b not in palette for b,w in zip(bones,weights)):break
        posed.append(sum((w/255)*(palette[b] @ np.append(positions[n],1)) for b,w in zip(bones,weights) if w))
    else:
        points=np.array(posed)
        print('Posed bounds:',points.min(0),points.max(0),'size:',np.ptp(points,axis=0))
        print('Centre:',points.mean(0))
        # Independent existing runtime landmark, measured from the same mesh.
        centre_block=re.search(r'gameplayCentreCoeffs\[\] = \{(.*?)\n\t\};',source,re.S)[1]
        centroid=np.zeros(3)
        for row in centre_block.splitlines():
            match=re.search(r'\{(\d+), \{(.*?)\}\}',row)
            if match:
                coeff=np.array([float(n) for n in re.findall(r'([-+]?\d*\.\d+(?:e[-+]?\d+)?)f',match[2])])
                centroid+=palette[int(match[1])] @ coeff
        assert np.max(np.abs(centroid-points.mean(0)))<1e-6,(centroid,points.mean(0))
        wrist_block=re.search(r'gameplayWristCoeffs\[\] = \{(.*?)\n\t\};',source,re.S)[1]
        wrist_rows=[float(n) for n in re.findall(r'([-+]?\d*\.\d+(?:e[-+]?\d+)?)f',wrist_block)]
        wrist_x=np.array(wrist_rows).reshape(-1,4)[:,0].sum()
        contact=points[positions[ids,0]<=wrist_x]
        print('Wrist cut',wrist_x,'contact points',len(contact))
        centered=contact-contact.mean(0)
        _,_,basis=np.linalg.svd(centered,full_matrices=False)
        projected=centered @ basis.T
        print('Measured hand box dimensions:',np.ptp(projected,axis=0))
        box_center=(projected.min(0)+projected.max(0))/2 @ basis+contact.mean(0)
        print('ModelFromBox:',np.column_stack((basis.T,box_center)).reshape(-1).tolist())
        print('HalfExtents:',(np.ptp(projected,axis=0)/2).tolist())
        header=(root/'ThirdParty/3Dmigoto/DirectX11/ChargerHandleGrab.h').read_text()
        measured=re.search(r'static const float m\[12\]=\{(.*?)\};',header,re.S)[1]
        stored=np.array([float(n) for n in re.findall(r'([-+]?\d*\.\d+(?:e[-+]?\d+)?)f',measured)]).reshape(3,4)
        half_text=re.search(r'ContactHalfSize\([^)]*\).*?return \{(.*?)\}',header)[1]
        half=np.array([float(n) for n in re.findall(r'([-+]?\d*\.\d+(?:e[-+]?\d+)?)f',half_text)])
        assert np.max(np.abs(stored[:,:3].T @ stored[:,:3]-np.eye(3)))<1e-7
        local=(contact-stored[:,3]) @ stored[:,:3]
        assert np.all(np.abs(local)<=half+1e-7)
        print('PASS: all1109 measured palm/finger vertices within shipped contact box; no equipment padding.')
