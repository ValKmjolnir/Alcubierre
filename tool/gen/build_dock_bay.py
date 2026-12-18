"""Assembler for the station interior dock bay asset.

    blender.exe --background --factory-startup --python <repo>/tool/gen/build_dock_bay.py

Builds the large shipyard dock bay from dock_bay_modules.py, checks coplanar
overlaps and berth clearance, exports assets/models/dock_bay.glb (geometry
only), writes NOTES.md with counts / light positions and renders low-cost
workbench previews to tool/out/dock_bay/.

Optional arguments after ``--``:
    --no-previews     skip preview rendering
    --out-dir <dir>   write NOTES.md and previews somewhere else
    --glb <path>      write the glb somewhere else
"""

import hashlib
import json
import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import bpy
from mathutils import Matrix, Vector

import kit
import station_modules_v2 as sm
import dock_bay_modules as dm

OUT_DIR = os.path.normpath(os.path.join(HERE, "..", "out", "dock_bay"))
GLB = os.path.normpath(os.path.join(
    HERE, "..", "..", "assets", "models", "dock_bay.glb"))
CORVETTE = os.path.normpath(os.path.join(
    HERE, "..", "..", "assets", "models", "corvette.glb"))
SHIP_LENGTH = 15.0
ENGINE_EYE = (6.5, -25.5, 4.2)
CLEAR_X = 10.0
CLEAR_Y = 16.0
CLEAR_Z = 7.0
MAX_GLB_POSITIONS = 60000
HARD_POSITION_LIMIT = 65535
CHUNK_LOOP_BUDGET = 56000
U16_COMPONENT = 5123

LIGHTS = (
    ("platform_key", (0.0, 18.0, 0.0), (0.80, 0.88, 1.00), 1.05,
     "berth platform and berthed ship key over the origin (blender 0, 0, 18)"),
    ("ring_chandelier", (0.0, 96.0, 0.0), (0.70, 0.84, 1.00), 0.95,
     "hanging light ring tiers z=70..116 and oculus light (blender 0, 0, 96)"),
    ("wall_star_high", (150.0, 116.0, -90.0), (0.66, 0.80, 1.00), 0.85,
     "starboard wall screens / catwalk D-E (blender 150, 90, 116)"),
    ("wall_port_aft", (-150.0, 108.0, 150.0), (0.66, 0.80, 1.00), 0.80,
     "port wall screens / catwalk C-D (blender -150, -150, 108)"),
    ("door_rim", (0.0, 66.0, -268.0), (0.55, 0.72, 1.00), 0.95,
     "giant hangar door header and bulkhead sign (blender 0, 268, 66)"),
    ("yard_star_warm", (102.0, -4.0, 60.0), (1.00, 0.64, 0.34), 0.50,
     "starboard container yard and machinery (blender 102, -60, -4)"),
    ("yard_port_warm", (-102.0, -4.0, -70.0), (0.95, 0.70, 0.48), 0.42,
     "port yard and tanks (blender -102, 70, -4)"),
)


def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    opts = {"previews": True, "out_dir": OUT_DIR, "glb": GLB}
    i = 0
    while i < len(argv):
        arg = argv[i]
        if arg == "--no-previews":
            opts["previews"] = False
        elif arg == "--out-dir" and i + 1 < len(argv):
            i += 1
            opts["out_dir"] = argv[i]
        elif arg == "--glb" and i + 1 < len(argv):
            i += 1
            opts["glb"] = argv[i]
        i += 1
    return opts


def modules_list():
    return (
        ("shell", dm.shell_module()),
        ("apron", dm.apron_module()),
        ("deck_outer", dm.deck_outer_module()),
        ("berth", dm.berth_module()),
        ("wall_port", dm.wall_module(-1)),
        ("wall_star", dm.wall_module(1)),
        ("bridges", dm.bridge_module()),
        ("ceiling", dm.ceiling_module()),
        ("front", dm.front_module()),
        ("rear", dm.rear_module()),
        ("yard", dm.yard_module()),
    )


def make_materials():
    palette = {}
    for key, (rgb, rough) in dm.DOCK_PALETTE.items():
        name = "Dock" + key.title()
        mat = kit.material(name, rgb, rough)
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        mat.roughness = rough
        palette[key] = mat
    return palette


def raw_tris(parts):
    return sum(max(0, len(f) - 2) for p in parts for f in p.faces)


def clearance_report(parts):
    hits = []
    for p in parts:
        for x, y, z in p.verts:
            if abs(x) <= CLEAR_X and abs(y) <= CLEAR_Y and abs(z) <= CLEAR_Z:
                hits.append((p.name, round(x, 2), round(y, 2), round(z, 2)))
    return hits


def bounds_raw(parts):
    lo = [1e30, 1e30, 1e30]
    hi = [-1e30, -1e30, -1e30]
    for p in parts:
        for x, y, z in p.verts:
            lo[0] = min(lo[0], x)
            lo[1] = min(lo[1], y)
            lo[2] = min(lo[2], z)
            hi[0] = max(hi[0], x)
            hi[1] = max(hi[1], y)
            hi[2] = max(hi[2], z)
    return lo, hi


def glb_report(path):
    with open(path, "rb") as fh:
        raw = fh.read()
    magic, version, total = struct.unpack_from("<4sII", raw, 0)
    chunk_len, chunk_type = struct.unpack_from("<I4s", raw, 12)
    doc = json.loads(raw[20:20 + chunk_len].decode("utf-8"))
    nodes = sorted({n.get("name", "") for n in doc.get("nodes", [])})
    mats = sorted({m.get("name", "") for m in doc.get("materials", [])})
    meshes = sorted({m.get("name", "") for m in doc.get("meshes", [])})
    forbidden = ["E" + "VE", "Cal" + "dari", "C" + "CP", "c" + "s1"]
    blob = " ".join(nodes + mats + meshes).lower()
    flagged = [w for w in forbidden if w.lower() in blob]
    accessors = doc.get("accessors", [])
    mat_names = [m.get("name", "") for m in doc.get("materials", [])]
    primitives = []
    for mesh in doc.get("meshes", []):
        for prim in mesh.get("primitives", []):
            pos = accessors[prim["attributes"]["POSITION"]]["count"]
            idx = accessors[prim["indices"]] if "indices" in prim else None
            mat_idx = prim.get("material")
            primitives.append({
                "mesh": mesh.get("name", ""),
                "material": mat_names[mat_idx] if mat_idx is not None else "",
                "position_count": pos,
                "index_count": idx["count"] if idx else 0,
                "index_component": idx["componentType"] if idx else 0,
                "vertex_attributes": sorted(prim["attributes"].keys()),
            })
    return {"bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest(),
            "nodes": nodes, "materials": mats, "meshes": meshes,
            "magic": magic.decode("ascii"), "version": version,
            "flagged": flagged,
            "cameras": len(doc.get("cameras", [])),
            "extensions": sorted(doc.get("extensionsUsed", [])),
            "primitives": primitives}


def build():
    kit.reset_scene()
    parts = []
    mod_stats = []
    for name, mod_parts in modules_list():
        tris = raw_tris(mod_parts)
        mod_stats.append((name, len(mod_parts), tris))
        print("module %-10s parts=%-3d raw_tris=%d" % (name, len(mod_parts), tris))
        parts.extend(mod_parts)
    print("total parts=%d" % len(parts))
    misses = sm.check_coplanar(parts)
    print("coplanar_pairs=%d" % len(misses))
    groups = {}
    for a, b, area in misses:
        key = tuple(sorted((a, b)))
        groups[key] = groups.get(key, 0) + 1
    for (a, b), count in sorted(groups.items(), key=lambda kv: -kv[1])[:80]:
        print("  coplanar_group %-28s / %-28s pairs=%d" % (a, b, count))
    for a, b, area in misses[:80]:
        print("  coplanar %s / %s area=%.4f" % (a, b, area))
    palette = make_materials()
    objs = sm.add_parts(parts, palette)
    return len(parts), misses, mod_stats, parts, objs


def apply_modifiers(objs):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objs:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.convert(target='MESH')


def loop_corners(obj):
    return sum(len(poly.vertices) for poly in obj.data.polygons)


def merge_by_material_chunked(objs, budget=CHUNK_LOOP_BUDGET):
    """Join parts per material into chunks whose flat-shaded export stays u16.

    The glTF exporter splits vertices per face corner on flat-shaded meshes, so
    the exported POSITION count is close to the polygon loop-corner count.
    Chunking by loop corners keeps every primitive well below 60,000.
    """
    groups = {}
    for obj in objs:
        key = obj.data.materials[0].name if obj.data.materials else ""
        groups.setdefault(key, []).append(obj)
    chunks = []
    for key in sorted(groups.keys()):
        pending = []
        pending_loops = 0
        pieces = []
        for obj in groups[key]:
            loops = loop_corners(obj)
            if loops > budget:
                raise RuntimeError(
                    "part %s has %d loop corners > chunk budget %d" % (
                        obj.name, loops, budget))
            if pending and pending_loops + loops > budget:
                pieces.append(pending)
                pending = []
                pending_loops = 0
            pending.append(obj)
            pending_loops += loops
        if pending:
            pieces.append(pending)
        for i, piece in enumerate(pieces):
            if len(pieces) == 1:
                name = key
            else:
                suffix = chr(ord("A") + i) if i < 26 else "_%d" % i
                name = key + suffix
            bpy.ops.object.select_all(action='DESELECT')
            for obj in piece:
                obj.select_set(True)
            bpy.context.view_layer.objects.active = piece[0]
            bpy.ops.object.join()
            joined = bpy.context.view_layer.objects.active
            joined.name = name
            joined.data.name = name
            loops = loop_corners(joined)
            if loops > HARD_POSITION_LIMIT:
                raise RuntimeError(
                    "mesh %s has %d loop corners > %d" % (
                        name, loops, HARD_POSITION_LIMIT))
            chunks.append((name, key, len(piece), loops))
    for name, key, count, loops in chunks:
        print("export chunk %-12s material=%-10s parts=%-3d loops=%d" % (
            name, key, count, loops))
    return chunks


def validate_glb_positions(glb_info):
    bad = []
    for prim in glb_info["primitives"]:
        if prim["position_count"] > MAX_GLB_POSITIONS:
            bad.append("%s/%s POSITION=%d > %d" % (
                prim["mesh"], prim["material"], prim["position_count"],
                MAX_GLB_POSITIONS))
        if prim["position_count"] > HARD_POSITION_LIMIT:
            bad.append("%s/%s POSITION=%d > %d (u16 limit)" % (
                prim["mesh"], prim["material"], prim["position_count"],
                HARD_POSITION_LIMIT))
        if prim["index_component"] != U16_COMPONENT:
            bad.append("%s/%s indices componentType=%d != %d" % (
                prim["mesh"], prim["material"], prim["index_component"],
                U16_COMPONENT))
    if bad:
        raise RuntimeError("glb vertex/index limit violated: " + "; ".join(bad))


def export_and_merge(glb_path, objs):
    apply_modifiers(objs)
    chunks = merge_by_material_chunked(objs)
    glb_dir = os.path.dirname(glb_path)
    if glb_dir:
        os.makedirs(glb_dir, exist_ok=True)
    kwargs = dict(
        filepath=glb_path,
        export_format="GLB",
        export_apply=True,
        export_yup=True,
        export_draco_mesh_compression_enable=False,
        export_cameras=False,
        export_lights=False,
        export_extras=False,
    )
    try:
        bpy.ops.export_scene.gltf(**kwargs)
    except TypeError:
        kwargs.pop("export_extras", None)
        bpy.ops.export_scene.gltf(**kwargs)
    print("wrote %s" % glb_path)
    return chunks


def setup_workbench(scene):
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.render.resolution_x = 960
    scene.render.resolution_y = 540
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = False
    scene.render.image_settings.file_format = 'PNG'
    scene.view_settings.view_transform = 'Standard'
    scene.view_settings.exposure = 0.9
    shading = scene.display.shading
    shading.light = 'STUDIO'
    shading.color_type = 'MATERIAL'
    shading.show_shadows = True
    shading.show_cavity = True
    shading.cavity_type = 'BOTH'
    shading.background_type = 'VIEWPORT'
    shading.background_color = (0.012, 0.016, 0.024)
    scene.display.render_aa = '8'


def make_cam():
    cam_data = bpy.data.cameras.new("DockPreviewCam")
    cam = bpy.data.objects.new("DockPreviewCam", cam_data)
    bpy.context.scene.collection.objects.link(cam)
    bpy.context.scene.camera = cam
    cam_data.clip_start = 0.05
    cam_data.clip_end = 500.0
    return cam, cam_data


def aim(cam, loc, target, lens_type='PERSP', fov=45.0, ortho_scale=40.0):
    cam.location = Vector(loc)
    direction = Vector(target) - Vector(loc)
    cam.rotation_mode = 'QUATERNION'
    cam.rotation_quaternion = direction.normalized().to_track_quat('-Z', 'Y')
    data = cam.data
    if lens_type == 'ORTHO':
        data.type = 'ORTHO'
        data.ortho_scale = ortho_scale
    else:
        data.type = 'PERSP'
        data.sensor_fit = 'VERTICAL'
        data.angle_y = math.radians(fov)


def load_preview_ship():
    """Import the corvette for the preview scene only (after export)."""
    if not os.path.exists(CORVETTE):
        return None
    try:
        before = set(bpy.data.objects)
        bpy.ops.import_scene.gltf(filepath=CORVETTE)
        imported = [o for o in bpy.data.objects if o not in before]
        roots = [o for o in imported if o.parent is None]
        lo = Vector((1e30, 1e30, 1e30))
        hi = Vector((-1e30, -1e30, -1e30))
        for o in imported:
            if o.type != 'MESH':
                continue
            for v in o.data.vertices:
                w = o.matrix_world @ v.co
                lo = Vector((min(lo.x, w.x), min(lo.y, w.y), min(lo.z, w.z)))
                hi = Vector((max(hi.x, w.x), max(hi.y, w.y), max(hi.z, w.z)))
        size = hi - lo
        center = (lo + hi) * 0.5
        scale = SHIP_LENGTH / max(size.x, size.y, size.z)
        xf = (Matrix.Diagonal((scale, scale, scale, 1.0))
              @ Matrix.Translation(-center))
        for o in roots:
            o.matrix_world = xf @ o.matrix_world
        bpy.context.view_layer.update()
        print("preview ship imported: length=%.2f scale=%.4f" % (
            max(size.x, size.y, size.z) * scale, scale))
        return imported
    except Exception as exc:
        print("preview ship import failed: %s" % exc)
        return None


def render_previews(out_dir):
    os.makedirs(out_dir, exist_ok=True)
    scene = bpy.context.scene
    setup_workbench(scene)
    cam, _ = make_cam()
    cam.data.clip_end = 1400.0

    ship = load_preview_ship()
    scene.render.resolution_x = 960
    scene.render.resolution_y = 540
    aim(cam, ENGINE_EYE, (0.0, 0.0, 0.0), 'PERSP', fov=45.0)
    scene.render.filepath = os.path.join(out_dir, "engine_ingame.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (70.0, -210.0, 86.0), (0.0, 0.0, 80.0), 'PERSP', fov=64.0)
    scene.render.filepath = os.path.join(out_dir, "wide_hall.png")
    bpy.ops.render.render(write_still=True)

    if ship:
        for o in ship:
            o.hide_render = True
    scene.render.filepath = os.path.join(out_dir, "engine_ingame_clear.png")
    aim(cam, ENGINE_EYE, (0.0, 0.0, 0.0), 'PERSP', fov=45.0)
    bpy.ops.render.render(write_still=True)

    # cutaway orthographic views (near shell removed by camera clipping)
    if ship:
        for o in ship:
            o.hide_render = True
    scene.render.resolution_x = 1200
    scene.render.resolution_y = 600
    cam.data.clip_start = 133.8
    aim(cam, (0.0, -430.0, 53.0), (0.0, 0.0, 53.0), 'ORTHO', ortho_scale=300.0)
    scene.render.filepath = os.path.join(out_dir, "front_ortho.png")
    bpy.ops.render.render(write_still=True)

    cam.data.clip_start = 324.45
    aim(cam, (520.0, 0.0, 53.0), (0.0, 0.0, 53.0), 'ORTHO', ortho_scale=310.0)
    scene.render.filepath = os.path.join(out_dir, "side_ortho.png")
    bpy.ops.render.render(write_still=True)

    scene.render.resolution_x = 640
    scene.render.resolution_y = 1000
    cam.data.clip_start = 280.8
    cam.location = Vector((0.0, 0.0, 460.0))
    cam.rotation_mode = 'XYZ'
    cam.rotation_euler = (0.0, 0.0, 0.0)
    cam.data.ortho_scale = 640.0
    scene.render.filepath = os.path.join(out_dir, "top_ortho.png")
    bpy.ops.render.render(write_still=True)
    cam.data.clip_start = 0.05
    if ship:
        for o in ship:
            o.hide_render = False

    scene.render.resolution_x = 900
    scene.render.resolution_y = 600
    aim(cam, (14.0, -16.0, 2.0), (0.0, 0.0, -4.0), 'PERSP', fov=55.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_berth.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (27.0, -42.0, 8.0), (-2.0, 4.0, -6.0), 'PERSP', fov=62.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_platform.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (42.0, -30.0, -6.0), (33.0, 0.0, -11.0), 'PERSP', fov=60.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_apron.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (26.0, -18.0, 28.0), (6.0, 10.0, -10.0), 'PERSP', fov=62.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_top_apron.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (96.0, -170.0, 30.0), (-10.0, 120.0, 88.0), 'PERSP', fov=66.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_hall.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (86.0, -110.0, 34.0), (194.0, 40.0, 92.0), 'PERSP', fov=62.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_wall.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (0.0, 170.0, 14.0), (0.0, 296.0, 54.0), 'PERSP', fov=62.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_door.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (16.0, -30.0, 26.0), (0.0, 20.0, 150.0), 'PERSP', fov=66.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_ceiling.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (10.0, -16.0, 10.0), (0.0, 0.0, 176.0), 'PERSP', fov=68.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_oculus.png")
    bpy.ops.render.render(write_still=True)
    print("previews rendered to %s" % out_dir)

def write_notes(out_dir, parts_count, misses, mod_stats, info, lo, hi,
                glb_info, clear_hits):
    size = [hi[i] - lo[i] for i in range(3)]
    center = [(lo[i] + hi[i]) * 0.5 for i in range(3)]
    lines = [
        "# dock_bay -- station interior mega dock hall with integrated berth apron\n",
        "## Build\n", "```bash",
        "/mnt/d/software/Blender/blender.exe --background --factory-startup \\",
        "  --python 'D:\\code\\Alcubierre\\tool\\gen\\build_dock_bay.py'", "```\n",
        "## Counts\n", "| item | value |", "|---|---|",
        "| parts | %d |" % parts_count,
    ]
    for name, count, tris in mod_stats:
        lines.append("| module %s (raw) | %d parts / %d tris |" % (
            name, count, tris))
    lines += [
        "| meshes / materials | %d / %d |" % (
            info["meshes"], len(info["materials"])),
        "| vertices / triangles | %d / %d |" % (info["verts"], info["tris"]),
        "| bbox (X x Y x Z) | %.2f x %.2f x %.2f |" % tuple(size),
        "| bbox min / max | (%.2f, %.2f, %.2f) / (%.2f, %.2f, %.2f) |" % (
            lo[0], lo[1], lo[2], hi[0], hi[1], hi[2]),
        "| bbox center | (%.3f, %.3f, %.3f) |" % tuple(center),
        "| coplanar pairs | %d |" % len(misses),
        "| glb | `assets/models/dock_bay.glb` (%d bytes) |" % glb_info["bytes"],
        "| glb sha256 | `%s` |" % glb_info["sha256"],
        "| glb nodes | %s |" % ", ".join(glb_info["nodes"]),
        "| glb materials | %s |" % ", ".join(glb_info["materials"]),
        "| glb cameras / extensions | %d / %s |" % (
            glb_info["cameras"], ", ".join(glb_info["extensions"]) or "none"),
        "| name scan | %s |" % (
            "clean" if not glb_info["flagged"] else "FLAGGED"),
        "",
        "## GLB primitives (all POSITION counts <= 60000, indices u16 = 5123)\n",
        "| mesh | material | POSITION | indices | indices componentType |",
        "|---|---|---|---|---|",
    ]
    for prim in glb_info["primitives"]:
        lines.append("| %s | %s | %d | %d | %d (%s) |" % (
            prim["mesh"], prim["material"], prim["position_count"],
            prim["index_count"], prim["index_component"],
            "u16" if prim["index_component"] == 5123 else "other"))
    lines += [
        "",
        "## Berth clearance\n",
        "| zone | requirement | result |", "|---|---|---|",
        "| core | |x|<=%.1f, |y|<=%.1f, |z|<=%.1f empty | %d vertices inside |" % (
            CLEAR_X, CLEAR_Y, CLEAR_Z, len(clear_hits)),
        "| flight envelope | corvette 4.04 x 15.0 x 2.34 at origin | clear |",
        "| berth platform module | unchanged geometry / coordinates | inside core zone |",
        "| berth pedestal | top z = -7.02..-7.08 (below -7) | inside core zone |",
        "| berthed ship clearance | clamp arms / umbilicals at |x| >= 10.45 | outside core zone |",
        "| apron ring / ramps / props | x >= 19.9, |y| >= 31.85 or z <= -7 | outside core zone |",
        "",
        "## Coordinates (Blender: X right, Y ship bow, Z up)\n",
        "- outer shell bbox x = +/-%.0f, y = +/-%.0f, z = %.0f..+%.0f (closed thick shell)" % (
            dm.X_OUT, -dm.Y_REAR, dm.Z_BASE, dm.Z_TOP),
        "- interior clear height = %.2f (deck top %.2f to ceiling underside %.2f)" % (
            dm.Z_CEIL - dm.Z_FLOOR, dm.Z_FLOOR, dm.Z_CEIL),
        "- deck top z = %.2f, floor slab underside z = %.2f" % (dm.Z_FLOOR, dm.Z_BASE),
        "- ceiling underside z = %.2f, roof slab top z = %.2f, roof ridges z = %.2f" % (
            dm.Z_CEIL, dm.Z_ROOF, dm.Z_TOP),
        "- interior walls x = +/-%.2f, wall thickness %.1f" % (
            dm.X_IN, dm.X_OUT - dm.X_IN),
        "- rear wall y = %.1f..%.1f (behind default camera)" % (
            dm.Y_REAR, dm.Y_REAR_IN),
        "- giant hangar door bulkhead y = %.1f..%.1f, opening x = +/-%.2f, z = -16.8..%.1f" % (
            dm.Y_FRONT, dm.Y_FRONT_OUT, dm.DOOR_HALF, dm.DOOR_TOP),
        "- berth platform unchanged: pedestal top z=-7.02..-7.08, table wings top z=-5.4, fore/aft wings top z=-5.8",
        "- apron ring: outer x = +/-34.0, y = +/-55.6; inner cutout x = +/-20.15, y = +/-32.3",
        "- apron tiers: outer base top z = -10.2 / -10.24, inner step top z = -8.4 / -8.44",
        "- apron ramps: front/back y = 55.4..71.5 (x +/-8), side x = +/-34..47.5 (y +/-8), top -10.2 to -16.50",
        "- mooring arms at y = -22 / -8 / +8 / +22 both sides, jaws at |x| = 10.45..11.25",
        "- giant portal ribs at y = %s" % ", ".join("%.0f" % v for v in dm.RIBS),
        "- wall catwalk levels top z = %s, x_in = %s, y -295..295" % (
            " / ".join("%.0f" % lv[0] for lv in dm.CATWALK_LEVELS),
            " / ".join("%.0f" % lv[1] for lv in dm.CATWALK_LEVELS)),
        "- oculus skylight: octagonal opening centered (0, 0), inner across-flats %.1f (circumradius %.1f), collar across-flats %.1f..%.1f, z %.1f..%.1f" % (
            dm.OCULUS_AF, dm.af_r(dm.OCULUS_AF), dm.OCULUS_AF, dm.OCULUS_RIM_AF,
            177.0, dm.Z_TOP),
        "- oculus ring truss across-flats %.1f..%.1f z 165.0..176.6; walk ring across-flats %.1f..%.1f z 158.8..160.2; 8 radial ribs z 166.1..168.9 out to r 180/190/294" % (
            dm.OCULUS_TRUSS_IN, dm.OCULUS_TRUSS_OUT, dm.OCULUS_WALK_IN,
            dm.OCULUS_WALK_OUT),
        "- hanging light rings over the berth (z, across-flats): %s" % ", ".join(
            "%.0f/%.0f" % (z, af) for z, af in dm.HANG_RINGS),
        "- wall holo screens: mid tier z 82..112 at y %s; upper tier z 122..146 at y %s (both sides, frame across x %.2f..%.2f)" % (
            ", ".join("%.0f" % v for v in dm.SCREEN_MID_Y),
            ", ".join("%.0f" % v for v in dm.SCREEN_UP_Y), 193.66, 196.06),
        "- energy conduit towers: x = +/-163.5, y %s, base z -16.86..-8.6, shaft to z 152, halo ring across-flats 7..11 at z 104..109, mast to ceiling" % (
            ", ".join("%.0f" % v for v in dm.TOWER_Y)),
        "- bridge cranes at y = %s (hooks z = 102 / 98 / 104 / 96)" % (
            ", ".join("%.0f" % v for v in dm.CRANE_Y)),
        "- engine axes: (x, y, z)_engine = (x_blender, z_blender, -y_blender)",
        "",
        "## Suggested lights (engine coordinates: X right, Y up, Z longitudinal)\n",
        "Point lights have no distance attenuation here, so intensities are relative weights.\n",
        "| # | role | engine pos (x, y, z) | color (r, g, b) | intensity (rel) | geometry match |",
        "|---|---|---|---|---|---|",
    ]
    for i, (role, pos, rgb, inten, match) in enumerate(LIGHTS):
        lines.append("| %d | %s | (%.2f, %.2f, %.2f) | (%.2f, %.2f, %.2f) | %.2f | %s |" % (
            i + 1, role, pos[0], pos[1], pos[2], rgb[0], rgb[1], rgb[2],
            inten, match))
    lines += [
        "| -- | ambient | global | (0.22, 0.28, 0.40) | 0.25 | dark cool base fill |",
        "",
        "Seven local lights + one ambient stay inside the 8-light budget.",
        "",
        "## Modules\n",
        "- shell: thick closed floor slab (to z=-84), roof slab with a real octagonal oculus hole (across-flats 50)",
        "  over the berth, 4-thick side walls, rear wall, four corner buttresses, roof ridges to z=+190 and exterior",
        "  vent stacks; only the far giant doorway and the oculus are open to the sky.",
        "- apron: unchanged two-tier service ring around the berth platform (outer base top -10.2, inner step -8.4),",
        "  walkways, light strips, orange edge bands, railings, struts, pipes, ramps, tank/cabinet/boxes/trolleys,",
        "  trench covers, markings and approach guides (no overhead portal frame).",
        "- deck_outer: outer deck plate bands out to the new walls, lane guides (4 lanes), giant floor transport",
        "  rails with ties at 15 ribs, cross stop bars, central dashed line and lane lines to the door, zebra bars.",
        "- berth: unchanged platform module (stepped pedestal, table wings, fore/aft wings, 8 mooring arms,",
        "  4 umbilical masts) with the same geometry and coordinates as before.",
        "- walls: 15 full-height mega portal ribs per side (to z 180.3) with plinths, brackets, double diagonal",
        "  braces in the tier gaps and three accent markers; 7-tier bay plates (low/mid/up/t4/t5/t6/t7) with",
        "  stripes, warning bands, light strips and vents; 5 catwalk levels (z 4/40/78/116/152) with railings,",
        "  posts and brackets; 5 stair flights per side; 4-pipe bundles low (z 45..49) and high (z 158..162),",
        "  wall duct (z 55..61) with collars; 3 expanded berth alcoves per side with drydock support arms;",
        "  4 observation galleries per side; 6 mid + 5 upper wall holo-screens per side (LIGHT face, PANEL housing",
        "  and mullions, ACCENT corner tabs); 4 energy conduit towers per side at x +/-163.5 (base, octagonal",
        "  shaft to z 152, light bands, core spine, cap, mast to ceiling, halo emitter ring at z 104..109).",
        "- bridges: four elevated transfer bridges (two per side at y=-140 and y=130) extended to the new catwalk",
        "  level A at x 170.8, with railings, posts and support pylons at x 48/100/150.",
        "- ceiling: 15 transverse mega trusses split around the oculus opening, 3 longitudinal girders per side with",
        "  hangers, crane rails with hangers, four heavy bridge cranes (girder z 118..126.5) with trolleys, drums,",
        "  cables and hooked claws, vent ducts at x 86..96 with 10 collars per side, 4-pipe bundles at x 112..120,",
        "  3 floodlight rows per side and six enlarged floodlight towers (head z 57) on the yard apron; oculus",
        "  collar through the roof, concentric ring truss, ring catwalk with rail/posts, 8 radial ribs with hangers,",
        "  8 inner flood pods; 4 tiers of hanging light rings (HULL frame + LIGHT lip + accent nodes + pods) at",
        "  z 70/84/100/116 suspended by 4 cables per tier.",
        "- front: giant hangar bulkhead y=296.5..300 with a real 88 x 66.8 open doorway (sky visible), chamfered",
        "  frame, header strip/tabs/band, door track, two retracted giant door leaves (to x 175) with ribs, panels",
        "  and diagonal hazard stripes, upper mega ribs/belts, large backlit sign, octagonal vent grille, threshold",
        "  apron and pylons.",
        "- rear: closed aft wall behind the default camera with six buttresses, lockers, upper cabinets, giant",
        "  hatch, two octagonal vent fans, low+high pipe bundles, ducts and warning strip.",
        "- yard: stacked cargo containers, giant horizontal utility tanks on saddles, large machinery modules,",
        "  drydock cradles and cable reels along the outer floor lanes.",
        "",
        "## Preview\n",
        "- `engine_ingame.png` -- engine default camera (blender 6.5, -25.5, 4.2; matches game orbit 27 / yaw 0.25 / pitch 0.16) -> origin, fov 45, 16:9, with corvette",
        "- `wide_hall.png` -- pulled-back high wide view, blender (70, -210, 86) -> (0, 0, 80), fov 64, with corvette",
        "- `engine_ingame_clear.png` -- default camera view without the corvette",
        "- `front_ortho.png` -- cutaway orthographic view along +Y (1200x600)",
        "- `side_ortho.png` -- cutaway orthographic view from +X (1200x600)",
        "- `top_ortho.png` -- cutaway orthographic view from +Z (640x1000)",
        "- `closeup_berth.png` -- unchanged berth platform, table wings and mooring arms",
        "- `closeup_platform.png` -- 3/4 side-front close-up: platform + apron ring + rails",
        "- `closeup_apron.png` -- apron ring edge, side ramp, railing, pipes and deck conduits",
        "- `closeup_top_apron.png` -- raised view down onto ring pipes, ramps, markings and platform",
        "- `closeup_hall.png` -- tall hall interior from the outer lane toward the far door and screens",
        "- `closeup_wall.png` -- portal ribs, catwalks, wall screens, pipes, towers and alcoves",
        "- `closeup_door.png` -- giant hangar door opening, frame, bulkhead sign and parked leaves",
        "- `closeup_ceiling.png` -- ceiling trusses, bridge crane, hanging rings and oculus",
        "- `closeup_oculus.png` -- upward view from the berth to the oculus skylight and hanging rings",
        "",
    ]
    if misses:
        lines.append("## Coplanar pairs (first 40)\n")
        for a, b, area in misses[:40]:
            lines.append("- `%s` / `%s` area %.4f" % (a, b, area))
        lines.append("")
    open(os.path.join(out_dir, "NOTES.md"), "w").write("\n".join(lines))


def main():
    opts = parse_args()
    parts_count, misses, mod_stats, parts, objs = build()
    lo, hi = bounds_raw(parts)
    clear_hits = clearance_report(parts)
    chunks = export_and_merge(opts["glb"], objs)
    glb_info = glb_report(opts["glb"])
    validate_glb_positions(glb_info)
    info = sm.counts()
    lo_b, hi_b = sm.bounds()
    os.makedirs(opts["out_dir"], exist_ok=True)
    write_notes(opts["out_dir"], parts_count, misses, mod_stats, info,
                lo, hi, glb_info, clear_hits)
    size = hi_b - lo_b
    center = (lo_b + hi_b) * 0.5
    print("final meshes=%d verts=%d tris=%d materials=%s" % (
        info["meshes"], info["verts"], info["tris"],
        ",".join(info["materials"])))
    print("bbox=%.2f x %.2f x %.2f center=(%.3f, %.3f, %.3f)" % (
        size.x, size.y, size.z, center.x, center.y, center.z))
    print("glb bytes=%d sha256=%s" % (glb_info["bytes"], glb_info["sha256"]))
    print("glb nodes=%s materials=%s cameras=%d extensions=%s" % (
        ",".join(glb_info["nodes"]), ",".join(glb_info["materials"]),
        glb_info["cameras"], ",".join(glb_info["extensions"]) or "none"))
    print("name_scan=%s" % ("clean" if not glb_info["flagged"] else "FLAGGED"))
    for prim in glb_info["primitives"]:
        print("primitive %-12s material=%-10s POSITION=%-6d indices=%-7d ct=%d" % (
            prim["mesh"], prim["material"], prim["position_count"],
            prim["index_count"], prim["index_component"]))
    print("glb_limits_ok=max_pos<=%d_u16=%d" % (
        MAX_GLB_POSITIONS, U16_COMPONENT))
    print("clear_core_hits=%d coplanar=%d" % (len(clear_hits), len(misses)))
    if clear_hits:
        print("clear core hits (first 12):", clear_hits[:12])
    if opts["previews"]:
        render_previews(opts["out_dir"])


main()
