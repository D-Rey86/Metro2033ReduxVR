"""Author, preview and export the original satchel in Blender's background mode."""
import json
import hashlib
import math
import re
import struct
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree


ROOT = Path(__file__).resolve().parents[1]
GEOMETRY = ROOT / "ThirdParty/3Dmigoto/DirectX11/RadioBackpackGeometry.h"
ARGS = sys.argv[sys.argv.index("--") + 1:]
OUTPUT, GAME = map(Path, ARGS[:2])
UNIT = 3 / 8192
POINTS = {
    name: tuple(float(value.strip().rstrip("f")) for value in fields.split(","))
    for name, fields in re.findall(r"constexpr Point (\w+)\{([^}]+)\};", GEOMETRY.read_text())
}
ANGLES = {name: math.radians(float(value)) for name,value in
          re.findall(r"constexpr float (\w+SideDegrees)=([-\d.]+)f;",GEOMETRY.read_text())}
PARTS = []
DETAILS = []
SOLID_PANEL = []


def surface(name, color=None, image=None, relief=None):
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    nodes = material.node_tree.nodes
    shader = nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = .88
    if image:
        albedo = nodes.new("ShaderNodeTexImage")
        albedo.image = bpy.data.images.load(str(image), check_existing=True)
        material.node_tree.links.new(albedo.outputs["Color"], shader.inputs["Base Color"])
    if color:
        shader.inputs["Base Color"].default_value = (*color, 1)
    if relief:
        grain = nodes.new("ShaderNodeTexImage")
        grain.image = bpy.data.images.load(str(relief), check_existing=True)
        grain.image.colorspace_settings.name = "Non-Color"
        bump = nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = .29
        bump.inputs["Distance"].default_value = .004
        material.node_tree.links.new(grain.outputs["Color"], bump.inputs["Height"])
        material.node_tree.links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return material


def mesh(name, vertices, faces, material, coordinates, smooth=False, export=True):
    data = bpy.data.meshes.new(name)
    polygons = []
    for face in faces:
        if len(face) <= 4:
            polygons.append(face)
        else:
            polygons.extend((face[0], face[i], face[i+1]) for i in range(1,len(face)-1))
    data.from_pydata(vertices, [], polygons)
    data.update()
    data.materials.append(material)
    uv = data.uv_layers.new(name="Material atlas")
    for polygon in data.polygons:
        polygon.use_smooth = smooth
        for loop in polygon.loop_indices:
            uv.data[loop].uv = coordinates[data.loops[loop].vertex_index]
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    if export:
        PARTS.append(obj)
    return obj


def atlas(material, u, v):
    inset = .025
    return ((material % 4 + inset + (1 - 2 * inset) * u) / 4,
            1 - (material // 4 + inset + (1 - 2 * inset) * v) / 4)


def contour(width, height, radius, center_y):
    ring = []
    corners = ((1, 1), (-1, 1), (-1, -1), (1, -1))
    for corner, (sx, sy) in enumerate(corners):
        for i in range(9):
            angle = (corner + i / 8) * math.pi / 2
            x = sx * (width - radius) + math.cos(angle) * radius
            y = center_y + sy * (height - radius) + math.sin(angle) * radius
            ring.append((x, y))
    return ring


def rounded_outline(width, height, center_y, power=.69):
    ring=[]
    for step in range(80):
        t=2*math.pi*step/80
        c,s=math.cos(t),math.sin(t)
        x=width*math.copysign(abs(c)**power,c)
        y=height*math.copysign(abs(s)**power,s)
        # Narrow the shoulders and let the weight pull on the lower corners.
        x*=1-.10*max(0,s)+.026*math.sin(7*t+.4)
        y+=.005*math.sin(5*t+.6)+.002*math.sin(12*t)
        ring.append((x,y+center_y))
    return ring


def bag():
    center_y = -.245
    outline = rounded_outline(.273,.309,center_y)
    rings = ((.17,-.183),(.36,-.185),(.55,-.184),(.70,-.176),(.84,-.165),(.94,-.145),
             (1.,-.106),(1.,-.049),(.974,.011),(.91,.061),(.78,.079),(.50,.090),(.18,.081))
    vertices, coordinates = [], []
    for scale, depth in rings:
        for x, y in outline:
            dx, dy = x * scale, (y - center_y) * scale
            x = dx * (1 + .018 * math.sin(dy * 11)) + .006 * math.sin(dy * 9)
            y = center_y + dy + .005 * math.cos(dx * 12 + dy * 7)
            wrinkle = .0032*math.cos(40*dy+14*dx)*math.sin(31*dx-7*dy)
            wrinkle += .007*math.sin(60*dx+25*dy)*scale**3
            vertices.append((x, y, depth + wrinkle))
            coordinates.append(atlas(0,.5+x/.591,.5-(y-center_y)/.681))
    count = len(outline)
    faces = [tuple(reversed(range(count)))]
    for ring in range(len(rings) - 1):
        for i in range(count):
            j = (i + 1) % count
            a, b = ring * count, (ring + 1) * count
            faces.append((a + i, a + j, b + j, b + i))
    faces.append(tuple(range(len(vertices) - count, len(vertices))))
    SOLID_PANEL.append(mesh("Soft waxed canvas shell",vertices,faces,FABRIC,coordinates,True))
    return outline


def eased_path(path):
    sequence = list(map(Vector,path))
    result = []
    for i,(p,q) in enumerate(zip(sequence,sequence[1:])):
        a=sequence[max(i-1,0)]
        b=sequence[min(i+2,len(sequence)-1)]
        for t in (0., .25, .5, .75):
            result.append(tuple((2*p + (q-a)*t + (2*a-5*p+4*q-b)*t*t + (3*p-a-3*q+b)*t*t*t)*.5))
    return result+[tuple(sequence[-1])]


def ribbon(name, path, width, depth, tile, axis):
    points = list(map(Vector, path))
    along = [0.]
    for i in range(1, len(points)):
        along.append(along[-1] + (points[i] - points[i - 1]).length)
    vertices, uv, faces = [], [], []
    for i, point in enumerate(points):
        tangent = (points[min(i + 1, len(points) - 1)] - points[max(0, i - 1)]).normalized()
        across = Vector(axis)
        across = (across - tangent * tangent.dot(across)).normalized()
        normal = tangent.cross(across)
        for s, t in ((-1,-1), (1,-1), (1,1), (-1,1)):
            vertices.append(tuple(point + across * (s * width / 2) + normal * (t * depth / 2)))
            uv.append(atlas(tile, along[i] / along[-1], s * .45 + .5 + t * .035))
        if i:
            a, b = (i - 1) * 4, i * 4
            for j in range(4):
                k = (j + 1) % 4
                faces.append((a + j, a + k, b + k, b + j))
    faces.append((3,2,1,0))
    faces.append(tuple(range(len(vertices) - 4, len(vertices))))
    return mesh(name, vertices, faces, FABRIC, uv)


def seam(name, outline, depth, tile, closed=True, pitch=.012):
    vertices, faces, uv = [], [], []
    for i in range(len(outline) if closed else len(outline)-1):
        p, q = Vector((*outline[i], depth)), Vector((*outline[(i + 1) % len(outline)], depth))
        length = (q - p).length
        intervals = max(1, round(length / pitch))
        side = Vector((q.y - p.y, p.x - q.x, 0)).normalized() * .0008
        for j in range(intervals):
            a, b = p.lerp(q, (j + .16) / intervals), p.lerp(q, (j + .72) / intervals)
            mid = (a + b) * .5 + Vector((0,0,-.0017))
            start = len(vertices)
            vertices.extend(tuple(v) for v in (a - side, a + side, mid + side, b + side, b - side, mid - side))
            faces.extend(tuple(start + k for k in t) for t in ((0,5,2,1), (5,4,3,2)))
            uv.extend(atlas(tile, u, v) for u, v in ((.2,.2),(.2,.8),(.5,.8),(.8,.8),(.8,.2),(.5,.2)))
    mesh(name, vertices, faces, FABRIC, uv)


def panel(name, outline, depth, tile):
    lo_x, hi_x = min(x for x, _ in outline), max(x for x, _ in outline)
    lo_y, hi_y = min(y for _, y in outline), max(y for _, y in outline)
    vertices = [(x, y, depth + .0015 * math.sin(x * 23 + y * 9)) for x, y in outline]
    coordinates = [atlas(tile, (x - lo_x) / (hi_x - lo_x), (hi_y - y) / (hi_y - lo_y)) for x, y in outline]
    area=sum(x1*y2-y1*x2 for (x1,y1),(x2,y2) in zip(outline,outline[1:]+outline[:1]))
    indices=tuple(range(len(vertices)))
    return mesh(name,vertices,[tuple(reversed(indices)) if area>0 else indices],FABRIC,coordinates)


def build_satchel():
    outline = bag()
    center=-.245
    gusset=[(x*.96,center+(y-center)*.96,-.133+.005*math.sin(x*17+y*29)) for x,y in outline]
    ribbon("Rolled canvas perimeter binding",gusset+gusset[:1],.015,.008,2,(0,0,1))
    front=rounded_outline(.209,.250,-.266,.58)
    inside=[(x*.94,(y+.266)*.947-.266) for x,y in front]
    SOLID_PANEL.append(panel("Sewn front organizer panel",front,-.190,1))
    tape=[(x,y,-.189+.0015*math.sin(y*17+x*31)) for x,y in front]
    ribbon("Padded organizer piping",tape+tape[:1],.011,.005,3,(0,0,1))
    seam("Uneven organizer topstitch",inside,-.193,7,pitch=.011)

    lid=[(-.226,.020),(-.197,.045),(-.127,.060),(-.043,.061),(.056,.062),(.135,.052),
         (.195,.034),(.230,.004),(.215,-.027),(.146,-.041),(.053,-.038),(-.036,-.048),
         (-.111,-.037),(-.197,-.039),(-.233,-.015)]
    panel("Scalloped storm flap",lid,-.175,5)
    ribbon("Rolled storm flap hem",eased_path([(x,y,-.176+.012*abs(x)/.23) for x,y in lid[7:]]),
           .013,.011,3,(0,0,1))
    seam("Storm flap main seam",lid[7:],-.183,10,closed=False)
    top = POINTS["TopGrip"]
    handle=[(-.132,.013,-.180),(-.134,.055,-.166),(-.128,.105,-.133),(-.098,.152,-.092),
             (-.060,.161,-.081),top,(.049,.159,-.079),(.092,.150,-.097),(.120,.111,-.135),
             (.129,.058,-.167),(.135,.010,-.181)]
    ribbon("Double-layer canvas carry handle",eased_path(handle),.038,.0095,3,(0,0,1))
    for side, name in ((-1,"left"),(1,"right")):
        x=.134*side
        patch=[(x-.032,-.028),(x+.028,-.025),(x+.025,.021),(x-.029,.022)]
        panel(f"{name} worn leather grip tab",patch,-.184,4)
        seam(f"{name} box stitching",patch,-.187,7,pitch=.010)
        for a,b in ((patch[0],patch[2]),(patch[1],patch[3])):
            seam("Handle cross stitch",[a,b],-.188,7,closed=False,pitch=.009)
        ribbon(f"{name} curved shoulder strap",eased_path(((x,.007,.042),(x,.005,.090),(x*1.06,-.084,.127),
            (x*1.2,-.247,.139),(x*1.13,-.411,.113),(x*.89,-.516,.043))),.041,.009,3,(1,0,0))
        leather=[(side*.110,-.531),(side*.170,-.535),(side*.220,-.501),(side*.246,-.456),
                 (side*.207,-.463),(side*.173,-.482)]
        panel(f"{name} shaped leather corner",leather,-.168,11)
        seam(f"{name} leather binding stitch",leather,-.171,7,pitch=.010)

    x, y, z = POINTS["Journal"]
    for side in (-1, 1):
        corner=[(side*.090,y-.109),(side*.148,y-.109),(side*.153,y-.057),(side*.143,y-.062)]
        panel("Journal sewn corner", corner, z-.017, 11)
        seam("Journal corner stitching", corner, z-.019, 7,pitch=.009)
    x, y, z = POINTS["Filter"]
    cradle=[(x-.115,y+.001,-.194),(x-.094,y-.019,z+.014),(x-.079,y-.051,z-.050),
            (x-.049,y-.080,z-.054),(x-.005,y-.087,z-.056),(x+.047,y-.081,z-.054),
            (x+.075,y-.052,z-.049),(x+.091,y-.027,z-.035),(x+.115,y+.003,-.192)]
    ribbon("Rounded native filter cradle",eased_path(cradle),.047,.007,9,(0,1,0))
    rim=[(a,b+.025,c-.003) for a,b,c in cradle]
    ribbon("Filter cradle folded lip",eased_path(rim),.010,.006,3,(0,1,0))
    ribbon("Filter cup canvas support",eased_path(((-.07,y-.078,-.189),(-.045,y-.092,-.228),
        (0,y-.098,z-.034),(.045,y-.092,-.228),(.073,y-.077,-.189))),.062,.007,1,(1,0,0))

    for name in ("Grenade", "Sticky", "Incendiary"):
        x,y,z = POINTS[name]
        for offset,width,tile in ((-.019,.047,2),(-.122,.064,8)):
            z_outer=min(z-.030,-.213)
            arc=[(x+.035*math.cos(a*math.pi/10),y+offset,z_outer+.033*(1-math.sin(a*math.pi/10)))
                 for a in range(10,-1,-1)]
            arc=[(x-.041,y+offset,-.181)]+arc+[(x+.041,y+offset,-.181)]
            ribbon(f"{name} sewn retention sleeve",eased_path(arc),width,.005,tile,(0,1,0))
        for direction in (-1,1):
            a=x+.046*direction
            tips=[(a-.005,y-.151),(a+.006,y-.151),(a+.007,y+.012),(a-.005,y+.013)]
            panel(f"{name} sleeve backing",tips,-.192,3)
            seam(f"{name} sleeve bar tack",tips,-.194,7,pitch=.013)
    for name, side in (("Mask",-1),("Charger",1)):
        x,y,z = POINTS[name]
        path=[(side*.207,.003,-.143),(side*.238,-.023,-.150),
              (side*.255,y+.074,z+.028),(x-side*.019,y+.022,z+.008),(x,y+.006,z-.002),
              (x,y-.003,z+.003),(x-side*.018,y-.009,z+.018)]
        ribbon(f"{name} sewn side hanger",eased_path(path),.034,.008,3,(0,0,1))
        patch=[(side*.207,-.034),(side*.250,-.055),(side*.253,-.008),(side*.215,.007)]
        panel(f"{name} hanger leather reinforcement",patch,-.157,4)
        seam(f"{name} hanger stitches",patch,-.161,7,pitch=.009)
    for x,y,r in ((-.129,-.245,.030),(.128,-.514,.026)):
        repair=[(x-r,y-.007),(x-r*.62,y+.007),(x+r*.52,y+.008),(x+r,y-.001),(x+r*.55,y-.011)]
        panel("Field-sewn cloth repair",repair,-.195,12)
        seam("Repair crossover stitches",repair,-.199,7,pitch=.010)


def build_journal():
    start=len(PARTS)
    outline=contour(.147,.113,.013,0)
    panel("Wear-polished journal front cover",outline,-.012,12)
    panel("Journal back leather",outline,.010,11)
    pages=contour(.143,.108,.008,0)
    lip=[(x,y,0) for x,y in pages]
    ribbon("Exposed page edges",lip+lip[:1],.019,.004,15,(0,0,1))
    hem=[(x*.975,y*.971,-.013) for x,y in outline]
    ribbon("Embossed leather border",hem+hem[:1],.0025,.003,4,(0,0,1))
    seam("Journal saddle stitching",[(x*.965,y*.957) for x,y in outline],-.014,7,pitch=.013)
    for obj in PARTS[start:]:
        obj.location=POINTS["Journal"]
    DETAILS.extend(PARTS[start:])
    del PARTS[start:]


def pack_vector(vector, extra=0):
    return bytes([round((max(-1,min(1,v))+1)*127.5) for v in reversed(vector)] + [extra])


def export_mesh(objects, name):
    vertices, indices, offsets = bytearray(), [], {}
    for obj in objects:
        data = obj.data
        data.calc_loop_triangles()
        data.calc_tangents(uvmap=data.uv_layers.active.name)
        uv = data.uv_layers.active.data
        for triangle in data.loop_triangles:
            for index in triangle.loops:
                loop = data.loops[index]
                position = data.vertices[loop.vertex_index].co
                normal = data.corner_normals[index].vector
                face_normal = triangle.normal
                tangent = loop.tangent
                if tangent.length_squared < .1 or normal.cross(tangent).length_squared < .1:
                    tangent = Vector((1,0,0)) if abs(normal.x) < .9 else Vector((0,1,0))
                    tangent = (tangent - normal * tangent.dot(normal)).normalized()
                bitangent = normal.cross(tangent) * (1 if loop.bitangent_sign >= 0 else -1)
                u, v = uv[index].uv
                record = struct.pack("<4h", *(round(a / UNIT) for a in position), 1)
                record += pack_vector(normal if normal.dot(face_normal) > 0 else face_normal, 128)
                record += pack_vector(tangent) + pack_vector(bitangent)
                # Redux's vertex shader starts skinning at WEIGHTS.z/BONES.z.
                record += bytes((0,0,0,0,0,0,255,0))
                record += struct.pack("<2h", round(2048*u), round(2048*(1-v)))
                if record not in offsets:
                    offsets[record] = len(vertices)//32
                    vertices.extend(record)
                indices.append(offsets[record])
    body = OUTPUT / "candidate-assets" / name / "body"
    body.mkdir(parents=True,exist_ok=True)
    (body/"vertices.bin").write_bytes(vertices)
    (body/"indices.bin").write_bytes(struct.pack(f"<{len(indices)}I",*indices))
    return dict(vertices=len(vertices)//32,indices=len(indices))


def gear(name, folder, parts, transform, albedo=None, capture=None):
    root = GAME / "VisualGestures" / folder
    material = surface(name, image=albedo or root/"albedo.dds")
    objects=[]
    for part in parts:
        raw = (root/part/"vertices.bin").read_bytes()
        baked = None
        if capture:
            original = ROOT/"Builds/native-charger-approved-runtime-20260926"/part
            streams=("vertices.bin","indices.bin","instance.bin")
            if part=="body":
                streams+=("cb8.bin",)
            for file in streams:
                assert hashlib.sha256((root/part/file).read_bytes()).digest() == hashlib.sha256((original/file).read_bytes()).digest()
            baked = (original/"expected.bin").read_bytes()
            assert len(baked)==len(raw)
        vertices, coordinates = [], []
        for i in range(0,len(raw),32):
            xyz = struct.unpack_from("<3f",baked,i) if baked is not None else [v*UNIT for v in struct.unpack_from("<3h",raw,i)]
            vertices.append(transform(xyz))
            u,v=struct.unpack_from("<2h",raw,i+28)
            coordinates.append((u/2048,1-v/2048))
        faces = [f for f in struct.iter_unpack("<3I",(root/part/"indices.bin").read_bytes()) if max(f)<len(vertices)]
        objects.append(mesh(f"Preview | {name} | {part}",vertices,faces,material,coordinates,True,False))
    return objects


def turn_at(point, rotated, angle):
    x,y,z=point
    a,b,c=rotated
    u,v=math.cos(angle),math.sin(angle)
    return x+u*a+v*c,y+b,z-v*a+u*c


def tree(obj):
    mesh_data=obj.data
    return BVHTree.FromPolygons([vertex.co for vertex in mesh_data.vertices],
                               [tuple(poly.vertices) for poly in mesh_data.polygons],epsilon=0)


def verify_side_clearance(attachments):
    solids=[tree(obj) for obj in SOLID_PANEL]
    result={}
    for name,parts in attachments.items():
        intersections=sum(len(solid.overlap(tree(obj))) for obj in parts for solid in solids)
        closest=min(solids[0].find_nearest(vertex.co)[3]
                    for obj in parts for vertex in obj.data.vertices)
        result[name]={"panel_intersections":intersections,"shell_clearance_mm":round(1000*closest,2)}
    (OUTPUT/"side-clearance.json").write_text(json.dumps(result,indent=2)+"\n")
    print(result,flush=True)


def preview(render=True):
    # Preview meshes are the installed native Redux items. They are excluded
    # from the editable original .blend and from all exported pack streams.
    x,y,z=POINTS["Filter"]
    gear("Redux filter","native-filter",["body","rim"],lambda p:(x-p[0]-.5*UNIT,y+p[1]+.5*UNIT,z-p[2]+140.5*UNIT))
    x,y,z=POINTS["Mask"]
    strap=(24*UNIT-.00018310546875,507*UNIT-.00787353515625,-331*UNIT+.02783203125)
    length=math.hypot(strap[1],strap[2]); c,s=strap[1]/length,-strap[2]/length
    def mask(p):
        a,b,d = -p[0]-.00018310546875,p[1]-.00787353515625,-p[2]+.02783203125
        return turn_at((x,y,z),(-a+strap[0],c*b-s*d-length,-s*b-c*d),ANGLES["MaskSideDegrees"])
    mask_parts=gear("Gas mask","native-gas-mask",["body"],mask)
    mask_parts+=gear("Gas mask lenses","native-gas-mask",["glass"],mask,GAME/"VisualGestures/native-gas-mask/glass.dds")
    x,y,z=POINTS["Charger"]
    mount=json.loads((ROOT/"Builds/native-charger-waist-mount-20260927/mount-audit.json").read_text())
    def charger(p):
        a,b,c=(Matrix(mount["captured_to_body"]) @ Vector((*p,1)))[:3]
        return turn_at((x,y,z),(-a+.05,b+.66,-c+.18),ANGLES["ChargerSideDegrees"])
    charger_parts=gear("Charger","approved-native-charger",["body"],charger,
                       GAME/"VisualGestures/charger_76d55570.dds",capture=True)
    details=gear("Charger material passes","approved-native-charger",
                 ["detail-99","detail-180-a","detail-84","detail-180-b","detail-180-c"],charger,
                 GAME/"VisualGestures/charger_76d55570.dds",capture=True)
    for obj in details:
        obj.hide_render=True
    charger_parts+=details
    verify_side_clearance({"Mask":mask_parts,"Charger":charger_parts})
    if not render:
        return
    for point,folder,cx,cz in (("Grenade","grenade",-.5,169.5),("Sticky","sticky",177.5,173.5),("Incendiary","incendiary",-.5,174)):
        x,y,z=POINTS[point]
        gear(point,"native-throwables/"+folder,["body"],lambda p:(x+p[0]-cx*UNIT,y+p[2]-cz*UNIT,z-p[1]-.5*UNIT))
    for obj in bpy.context.scene.objects:
        if obj.type=="MESH":
            obj.scale.x=-1
            obj.location.x=-obj.location.x
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 26
    scene.cycles.use_denoising = True
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 4
    scene.render.resolution_x = 820
    scene.render.resolution_y = 910
    scene.render.resolution_percentage = 100
    scene.world.color = (.047,.050,.061)
    scene.view_settings.view_transform = "AgX"
    def aim(obj, target):
        forward=(Vector(target)-obj.location).normalized()
        right=forward.cross(Vector((0,1,0))).normalized()
        up=right.cross(forward).normalized()
        obj.rotation_euler=Matrix((right,up,-forward)).transposed().to_euler()
    for name,co,power,size,color in (("Tunnel bounce",(.65,.55,-1.1),32.,1.25,(.84,.89,1.)),
                                     ("Wall fill",(-.75,-.18,-.7),12.,1.2,(1.,.90,.77)),
                                     ("Shoulder spill",(.0,.15,.55),21.,1.15,(.85,.93,1.))):
        data=bpy.data.lights.new(name,"AREA"); data.energy=power; data.shape="DISK"; data.size=size; data.color=color
        obj=bpy.data.objects.new(name,data); bpy.context.collection.objects.link(obj); obj.location=co; aim(obj,(0,-.27,0))
    data=bpy.data.cameras.new("VR reach evaluation"); data.lens=52
    camera=bpy.data.objects.new(data.name,data); bpy.context.collection.objects.link(camera)
    camera.location=(-.29,.015,-1.77); aim(camera,(.033,-.224,-.05)); scene.camera=camera
    scene.render.image_settings.file_format="PNG"
    scene.render.filepath=str(OUTPUT/"radio-satchel-native-gear.png")
    bpy.ops.render.render(write_still=True)


bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)
bpy.context.preferences.filepaths.save_version = 0
FABRIC = surface("Original satchel atlas",image=OUTPUT/"satchel-albedo.png",relief=OUTPUT/"satchel-relief.png")
build_satchel()
build_journal()
meta=export_mesh(PARTS,"native-backpack")
meta.update(journal=export_mesh(DETAILS,"native-backpack-journal"),points=POINTS)
(OUTPUT/"mesh.json").write_text(json.dumps(meta,indent=2)+"\n")
print(meta,flush=True)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(OUTPUT/"radio-satchel.blend"))
if "--preview" in ARGS:
    preview()
elif "--clearance-only" in ARGS:
    preview(render=False)
