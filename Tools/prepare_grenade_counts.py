"""Map count ink onto original grenade sidewalls; no game/archive writes.

Rasterize original UV triangles, interpolate native positions, then select a
wearer-facing sidewall patch. The original mesh supplies curvature and depth.
"""
import argparse
import json
import hashlib
import shutil
import struct
from pathlib import Path
import numpy as np
from PIL import Image

def rgba_dds(path, image):
    size=image.width;levels=size.bit_length()
    header=[124,0x2100F,size,size,size*4,0,levels]+[0]*11
    header += [32,0x41,0,32,0xff,0xff00,0xff0000,0xff000000,0x401008,0,0,0,0]
    payload=b''
    for mip in range(levels):
        payload+=image.tobytes()
        if image.width>1:image=image.resize((image.width//2,image.height//2),Image.Resampling.BOX)
    path.write_bytes(b'DDS '+struct.pack('<31I',*header)+payload)

def unwrap_incendiary(folder):
    # Original atlas x=340..503,y=170..503 is unused by EVERY triangle.
    # Main casing reuses UVs across different faces, so give that casing a
    # unique cylindrical chart here and bake its original albedo/bump into it.
    # Positions, normals, tangent basis, weights and triangle order stay exact.
    body=folder/'body';raw=(body/'vertices.bin').read_bytes();ib=(body/'indices.bin').read_bytes()
    vertices=[bytearray(raw[i:i+32]) for i in range(0,len(raw),32)]
    ids=list(struct.unpack('<%dI'%(len(ib)//4),ib))
    uv=np.array([struct.unpack_from('<2h',v,28) for v in vertices],dtype=float)/4
    for i in range(0,len(ids),3):
        lo=uv[ids[i:i+3]].min(0);hi=uv[ids[i:i+3]].max(0)
        assert not (hi[0]>=338 and lo[0]<=505 and hi[1]>=168 and lo[1]<=505), 'Atlas area including gutter is occupied'
    images=[np.array(Image.open(folder/n).convert('RGBA')) for n in ('albedo.dds','bump.dds')]
    originals=[im.copy() for im in images];painted=np.zeros((512,512),dtype=bool)
    remapped={};new_vertices=vertices[:]
    for i in range(3834,len(ids),3):
        tri=ids[i:i+3]
        points=np.array([struct.unpack_from('<3h',vertices[v]) for v in tri],dtype=float)
        if points[:,2].max()-points[:,2].min()<300:continue # keep end-cap UVs exact
        # Twenty-sided casing: a chart column per measured angular edge.
        # Quantizing chart columns (not positions) aligns the slightly offset
        # upper/lower seam vertices and keeps both seam copies in the chart.
        angle=np.round(np.arctan2(points[:,0]+.5,points[:,1]+.5)/(np.pi/10))*(np.pi/10)
        angle[angle<=-np.pi+1e-8]=np.pi
        if angle.max()-angle.min()>np.pi:angle[angle>0]-=2*np.pi
        u=340+(angle+np.pi)/(2*np.pi)*163
        v=170+(193-points[:,2])/366*333
        new_uv=np.round(np.column_stack((u,v))*4).astype(int)
        tex=new_uv/4
        assert (tex.min(0)>=np.array([340,170])).all() and (tex.max(0)<=np.array([503,503])).all(),(tri,points.tolist(),angle.tolist(),tex.tolist())
        for j,old in enumerate(tri):
            key=(old,*new_uv[j]);index=remapped.get(key)
            if index is None:
                index=len(new_vertices);remapped[key]=index;vertex=vertices[old][:]
                struct.pack_into('<2h',vertex,28,*new_uv[j]);new_vertices.append(vertex)
            ids[i+j]=index
        matrix=np.column_stack((tex[1]-tex[0],tex[2]-tex[0]))
        if abs(np.linalg.det(matrix))<1e-8:continue
        low=np.floor(tex.min(0)).astype(int);high=np.ceil(tex.max(0)).astype(int)
        xx,yy=np.meshgrid(np.arange(low[0],high[0]+1),np.arange(low[1],high[1]+1))
        pixels=np.column_stack((xx.ravel(),yy.ravel()))
        bary=(pixels+.5-tex[0])@np.linalg.inv(matrix).T
        valid=(bary.min(1)>=-1e-6)&(bary.sum(1)<=1+1e-6)
        pixels=pixels[valid];bary=bary[valid]
        source=uv[tri[0]]+bary[:,0,None]*(uv[tri[1]]-uv[tri[0]])+bary[:,1,None]*(uv[tri[2]]-uv[tri[0]])-.5
        low_source=np.floor(source).astype(int);fraction=source-low_source
        low_source=np.clip(low_source,0,510)
        for image,original in zip(images,originals):
            values=np.zeros((len(source),4))
            for dx,dy in ((0,0),(1,0),(0,1),(1,1)):
                weight=(fraction[:,0] if dx else 1-fraction[:,0])*(fraction[:,1] if dy else 1-fraction[:,1])
                values+=original[low_source[:,1]+dy,low_source[:,0]+dx]*weight[:,None]
            values=np.round(values).astype(np.uint8)
            overlap=painted[pixels[:,1],pixels[:,0]]
            if overlap.any():
                assert abs(image[pixels[overlap,1],pixels[overlap,0]].astype(int)-values[overlap]).max()<=2,'Conflicting original casing colors'
            image[pixels[:,1],pixels[:,0]]=values
        painted[pixels[:,1],pixels[:,0]]=True
    # Extend the chart edge into a two-pixel gutter for bilinear sampling.
    for image in images:
        image[168:170,340:503]=image[170:171,340:503]
        image[503:505,340:503]=image[502:503,340:503]
        image[168:505,338:340]=image[168:505,340:341]
        image[168:505,503:505]=image[168:505,502:503]
    for name,image in zip(('albedo.dds','bump.dds'),images):rgba_dds(folder/name,Image.fromarray(image))
    (body/'vertices.bin').write_bytes(b''.join(new_vertices))
    (body/'indices.bin').write_bytes(struct.pack('<%dI'%len(ids),*ids))
    return len(new_vertices)

def sidewall_map(xyz, uv, triangles, size, low_z, high_z):
    records={}
    for tri in triangles:
        pos=xyz[tri];tex=uv[tri]*size
        if pos[:,2].max()-pos[:,2].min()<300 or pos[:,1].max()<40:
            continue
        matrix=np.column_stack((tex[1]-tex[0],tex[2]-tex[0]))
        if abs(np.linalg.det(matrix))<1e-8:continue
        low=np.maximum(0,np.floor(tex.min(0)).astype(int))
        high=np.minimum(size-1,np.ceil(tex.max(0)).astype(int))
        xx,yy=np.meshgrid(np.arange(low[0],high[0]+1),np.arange(low[1],high[1]+1))
        pixels=np.column_stack((xx.ravel(),yy.ravel()))
        bary=(pixels+.5-tex[0])@np.linalg.inv(matrix).T
        points=pos[0]+bary[:,0,None]*(pos[1]-pos[0])+bary[:,1,None]*(pos[2]-pos[0])
        valid=(bary.min(1)>=-1e-6)&(bary.sum(1)<=1+1e-6)
        valid&=(points[:,1]>40)&(abs(points[:,0])<=39)&(points[:,2]>=low_z)&(points[:,2]<=high_z)
        for pixel,p in zip(pixels[valid],points[valid]):
            index=int(pixel[1]*size+pixel[0])
            logical=(int(round((p[0]+39)/78*95)),int(round((high_z-p[2])/(high_z-low_z)*95)))
            if index in records and records[index]!=logical:
                raise ValueError(('Overlapping incompatible UVs',index,records[index],logical,tri.tolist(),p.tolist()))
            records[index]=logical
    if len(records)<=300:
        raise ValueError(('Insufficient sidewall texels',low_z,high_z,len(records)))
    payload=struct.pack('<4I',0x31434E47,size,size,len(records))
    payload+=b''.join(struct.pack('<IHH',i,*xy) for i,xy in sorted(records.items()))
    return payload

def prepare(source, output):
    if output.exists():
        raise ValueError('Preserve existing package')
    shutil.copytree(source, output)
    incendiary_vertices=unwrap_incendiary(output/'incendiary')
    reports=[]
    for name in ('grenade','sticky','incendiary'):
        folder=output/name
        raw=(folder/'body/vertices.bin').read_bytes()
        xyz=np.array([struct.unpack_from('<3h',raw,i) for i in range(0,len(raw),32)], dtype=float)
        uv=np.array([struct.unpack_from('<2h',raw,i+28) for i in range(0,len(raw),32)],dtype=float)/2048
        ib=(folder/'body/indices.bin').read_bytes()
        triangles=np.array(struct.unpack('<%dI'%(len(ib)//4),ib)).reshape(-1,3)
        image=Image.open(folder/'albedo.dds').convert('RGBA')
        size=image.width
        assert image.size==(size,size) and size in (512,1024)
        # Sticky has the same source casing translated +178 X / +4 Z.
        origin=np.array([178,0,4]) if name=='sticky' else np.zeros(3)
        xyz-=origin
        # Main original long casing spans about Z=-180..191. Use its upper
        # sidewall, below the cap. 28.6mm wide by 33mm tall; +Y faces wearer.
        payload=sidewall_map(xyz,uv,triangles,size,15,105)
        pack_payload=sidewall_map(xyz,uv,triangles,size,-155,-65)
        (folder/'count-map-backpack.bin').write_bytes(pack_payload)
        (folder/'count-map.bin').write_bytes(payload)
        (folder/'count-albedo.rgba').write_bytes(image.tobytes())
        reports.append(dict(name=name,size=size,vertices=len(raw)//32,mapped_pixels=(len(payload)-16)//8,
                            native_patch={'x':[-39,39],'y_min':40,'z':[15,105]},origin=origin.tolist()))
    (output/'count-mapping.json').write_text(json.dumps(reports,indent=2)+'\n')
    manifest=json.loads((output/'manifest.json').read_text())
    for asset in manifest['assets']:
        if asset['name']=='incendiary':asset['vertices']=incendiary_vertices
    manifest['changes']='Original geometry/material appearance retained; incendiary sidewall UVs uniquely unwrapped into unused atlas area. Added count albedo and exact UV-to-sidewall maps.'
    manifest['files']={str(f.relative_to(output)):hashlib.sha256(f.read_bytes()).hexdigest()
                       for f in output.rglob('*') if f.is_file() and f.name!='manifest.json'}
    (output/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    return reports

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path);parser.add_argument('output',type=Path)
    args=parser.parse_args();print(json.dumps(prepare(args.source,args.output),indent=2))
