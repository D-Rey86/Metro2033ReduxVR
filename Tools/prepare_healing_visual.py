"""Extract the selected uncapped medkit injector into a private runtime package."""
import argparse, hashlib, json, shutil, struct
from pathlib import Path
from audit_native_gas_mask_asset import audit
from prepare_gas_mask_visual import dds

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('inventory',type=Path);p.add_argument('filter',type=Path);p.add_argument('output',type=Path)
    a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
    model=a.inventory/'extracted/content/meshes/dynamic/hud/weapon/med_kit/med_kit.model'
    report,streams=audit(model);part=streams['group-0-part-0'];raw=part['vertices.bin']
    indices=struct.unpack('<9690H',part['indices-u16.bin'])
    keep={i for i in range(len(raw)//32) if raw[i*32+22]==21 and raw[i*32+26]==255}
    faces=[indices[i:i+3] for i in range(0,len(indices),3) if all(j in keep for j in indices[i:i+3])]
    assert not any(any(j in keep for j in indices[i:i+3]) and not all(j in keep for j in indices[i:i+3]) for i in range(0,len(indices),3))
    used=sorted({i for f in faces for i in f});assert len(used)==420 and len(faces)==416
    remap={old:new for new,old in enumerate(used)};vertices=bytearray()
    for old in used:
        record=bytearray(raw[old*32:(old+1)*32]);record[20:24]=bytes(4);vertices.extend(record)
    out=a.output/'body';out.mkdir();(out/'vertices.bin').write_bytes(vertices)
    (out/'indices.bin').write_bytes(struct.pack('<1248I',*(remap[i] for f in faces for i in f)))
    for f in ('vertex-shader.bin','cb5.bin','cb8.bin'):shutil.copy2(a.filter/'body'/f,out/f)
    textures=a.inventory/'extracted/content/textures/props'
    dds(textures/'props_first_aid',a.output/'albedo.dds');dds(textures/'props_first_aid_bump',a.output/'bump.dds')
    receipt=dict(source=str(model),source_sha256=report['sha256'],selection='shprits_0, bone 7; uncapped',vertices=420,triangles=416,
                 native_scale=3/8192,bounds=[[79,38,-113],[113,67,105]],centre=[96,52.5,-4],needle_tip=[96,53,105],
                 changes='Palette index remapped to rigid identity bone zero; original packed geometry/normals/UV preserved.',
                 files={str(f.relative_to(a.output)):hashlib.sha256(f.read_bytes()).hexdigest() for f in a.output.rglob('*') if f.is_file()})
    (a.output/'manifest.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(receipt,indent=2))
if __name__=='__main__':main()
