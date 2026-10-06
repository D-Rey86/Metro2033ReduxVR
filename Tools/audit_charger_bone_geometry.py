"""Read-only packed-mesh bone audit; produces diagnostic plots, not edited assets."""
import json
import struct
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
asset = ROOT / 'Builds/native-charger-approved-runtime-20260926/body'
out = ROOT / 'Builds/native-charger-gauge-audit-20260926'
out.mkdir(exist_ok=True)
raw = (asset / 'vertices.bin').read_bytes()
vertices = [struct.unpack('<4h4B4B4B4B4B2h', raw[i:i+32]) for i in range(0, len(raw), 32)]
assembly = json.loads((ROOT / 'Builds/native-charger-inspection-20260926/assembly.json').read_text())
body = next(p for p in assembly['passes'] if p['pass'] == 'body')
positions = np.array(body['positions'])
faces = np.array(body['faces'])
groups = {}
for i, v in enumerate(vertices[:len(positions)]):
    bones, weights = v[16:20], v[20:24]
    active = [2]
    if weights[1]:
        active.append(1)
        if weights[0]: active += [0, 3]
    key = tuple(sorted(set(bones[s] for s in active if weights[s])))
    groups.setdefault(key, []).append(i)

result = []
canvas = Image.new('RGB', (1500, ((len(groups)+3)//4)*360), 'white')
for index, (bones, ids) in enumerate(sorted(groups.items())):
    points = positions[ids]
    selected = np.isin(faces, ids).all(axis=1)
    local_faces = faces[selected]
    # Native front camera looks along +Z, matching inspection's +BlenderY.
    xy = positions[:, :2] * [-1, -1]
    bounds = np.array([xy[ids].min(axis=0), xy[ids].max(axis=0)])
    extent = max(float(np.max(bounds[1]-bounds[0])), .003)
    center = bounds.mean(axis=0)
    pixels = (xy-center)*280/extent + [187, 185]
    panel = Image.new('RGB', (375, 360), (245,245,245))
    draw = ImageDraw.Draw(panel)
    for face in local_faces:
        draw.polygon([tuple(pixels[v]) for v in face], fill=(70,130,180), outline=(25,55,85))
    draw.text((8,8), f'Palette rows {bones}: {len(ids)} vertices / {len(local_faces)} triangles', fill='black')
    draw.text((8,340), f'Extent {extent:.5f} native units (independent zoom)', fill='black')
    canvas.paste(panel, ((index%4)*375, (index//4)*360))
    result.append(dict(rows=bones, vertices=ids, triangles=len(local_faces),
                       bounds=[points.min(axis=0).tolist(), points.max(axis=0).tolist()]))
canvas.save(out/'bone-groups.png')
# Context view: highlight the independently weighted needle, without changing
# any mesh or claiming that this one static pose proves charge-driven motion.
ids = groups[(12,)]
xy = positions[:, :2] * [-1, -1]
center = xy[ids].mean(axis=0)
pixels = (xy-center)*11000 + [400,400]
image = Image.new('RGB',(800,800),(245,245,245))
draw = ImageDraw.Draw(image)
needle_faces = np.isin(faces, ids).all(axis=1)
for f in np.argsort(-positions[faces,2].mean(axis=1)):
    draw.polygon([tuple(pixels[v]) for v in faces[f]],
                 fill=(230,60,40) if needle_faces[f] else (155,165,175), outline=(65,75,85))
draw.text((15,15),'Native gauge close-up: palette offset 12 highlighted red',fill='black')
image.save(out/'needle-context.png')
assert len(ids)==31 and int(needle_faces.sum())==17
assert all(v[18]==12 and v[20:24]==(0,0,255,0) for v in (vertices[i] for i in ids))
assert all(v[18]==36 and v[20:24]==(0,0,255,0) for v in vertices[len(positions):])
(out/'bone-groups.json').write_text(json.dumps(result, indent=2))
print(json.dumps([{k:v for k,v in r.items() if k!='vertices'} | {'vertex_count':len(r['vertices'])} for r in result], indent=2))
