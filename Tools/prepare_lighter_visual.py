"""Prepare the closed native HUD lighter; read-only game/archive inputs."""
import argparse,hashlib,json,shutil,struct
from pathlib import Path
from prepare_gas_mask_visual import dds
from audit_native_gas_mask_asset import audit

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('inventory',type=Path);p.add_argument('filter',type=Path);p.add_argument('output',type=Path)
 a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
 model=a.inventory/'extracted/content/meshes/dynamic/hud/weapon/lighter/lighter.model'
 report,streams=audit(model);part=streams['group-0-part-0'];vertices=bytearray(part['vertices.bin'])
 assert report['parts'][0]['vertex_count']==752 and report['parts'][0]['index_count']==2499
 assert report['parts'][0]['weighted_bone_bytes']==[0,3,6] and report['parts'][0]['weight_sums']==[255]
 for i in range(0,len(vertices),32):vertices[i+20:i+24]=bytes(4)
 out=a.output/'body';out.mkdir();(out/'vertices.bin').write_bytes(vertices)
 indices=struct.unpack('<2499H',part['indices-u16.bin']);(out/'indices.bin').write_bytes(struct.pack('<2499I',*indices))
 for f in ('vertex-shader.bin','cb5.bin','cb8.bin'):shutil.copy2(a.filter/'body'/f,out/f)
 textures=a.inventory/'extracted/content/textures/wpn'
 dds(textures/'wpn_zazig',a.output/'albedo.dds');dds(textures/'wpn_zazig_bump',a.output/'bump.dds')
 report.update(pose='Closed authored geometry; original positions/normals/UV retained; palette remapped to rigid identity',native_scale=3/8192)
 report['files']={str(f.relative_to(a.output)):hashlib.sha256(f.read_bytes()).hexdigest() for f in a.output.rglob('*') if f.is_file()}
 (a.output/'manifest.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
