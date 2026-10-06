"""Prepare selected att_filtr native streams; does not write to the game."""
import argparse, hashlib, json, shutil, struct
from pathlib import Path
from PIL import Image

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('audit',type=Path);p.add_argument('mask',type=Path);p.add_argument('output',type=Path)
a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
m=json.loads((a.audit/'manifest.json').read_text())
for i,name in enumerate(['rim','body']):
    src=a.audit/f'group-0-part-{i}';dst=a.output/name;dst.mkdir()
    assert m['parts'][i]['weighted_bone_bytes']==[0] and m['parts'][i]['weight_sums']==[255]
    shutil.copyfile(src/'vertices.bin',dst/'vertices.bin')
    data=(src/'indices-u16.bin').read_bytes();indices=struct.unpack('<%dH'%(len(data)//2),data)
    (dst/'indices.bin').write_bytes(struct.pack('<%dI'%len(indices),*indices))
    for f in ['vertex-shader.bin','cb5.bin','cb8.bin']:shutil.copyfile(a.mask/'body'/f,dst/f)
for f in ['albedo.dds','bump.dds']:shutil.copyfile(a.mask/f,a.output/f)
# Optional private albedo for the curved inventory timer. Original DDS stays
# intact for fallback; runtime modifies only its upper sidewall number area.
with Image.open(a.output/'albedo.dds') as image:
    if image.size != (1024,1024):raise ValueError('Unexpected native filter atlas size')
    (a.output/'timer-albedo.rgba').write_bytes(image.convert('RGBA').tobytes())
m['rendering']='Existing opaque native material adapter for both rigid original submeshes; VR appearance pending.'
m['files']={str(f.relative_to(a.output)):hashlib.sha256(f.read_bytes()).hexdigest() for f in a.output.rglob('*') if f.is_file()}
(a.output/'manifest.json').write_text(json.dumps(m,indent=2)+'\n')
