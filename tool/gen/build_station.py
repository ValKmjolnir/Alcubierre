"""Station assembler: main modules from the registry placed on one mid-axis.

The station is a set of independent main modules, each defined in its own
``station_modules_*.py`` file and registered in ``station_module_registry``.
This script only walks the enabled registry entries, applies their placement
transforms, checks for coplanar faces across all parts, builds materials,
exports the merged glb, prints statistics and renders preview images.

Current modules:
  hub      +X habitat-ring hull, forward harbour at +Y
  bastion  -X heavy bastion, flipped 180 degrees about Z (harbour at -Y)
  link     transverse link platform on the shared mid-axis
  hab      forward-centre habitation quarter bridging link and both hulls
  port     outboard open-space capital ship port on the starboard quarter

    blender.exe --background --factory-startup --python <repo>/tool/gen/build_station.py

Optional arguments after ``--``:
    --disable hab            build without one or more main modules (comma list)
    --no-previews            skip preview rendering
    --out-dir <dir>          write NOTES.md and previews somewhere else
    --glb <path>             write the glb somewhere else (baseline checks)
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
from mathutils import Vector

import kit
import station_modules_v2 as sm
import station_module_registry as registry

OUT_DIR = os.path.normpath(os.path.join(HERE, "..", "out", "station_ref", "v4"))
OUT_HAB = os.path.normpath(os.path.join(HERE, "..", "out", "station_ref", "hab"))
OUT_PORT = os.path.normpath(os.path.join(HERE, "..", "out", "station_ref", "port"))
GLB = os.path.normpath(os.path.join(HERE, "..", "..", "assets", "models", "station.glb"))
VIEWS = ("iso", "front", "side", "top")
EXTRA_VIEWS = ("dock", "iso_port")
PORT_BERTH_CENTER = (59.0, 17.32, 0.0)
PORT_SHIP_BOX = (57.0, 8.0, 4.6)

SIDE_OFFSET = 10.0

PRE_PORT_BASELINE = {
    "parts": 957,
    "verts": 40836,
    "tris": 77904,
    "bbox": "40.06 x 31.65 x 14.92",
    "bytes": 4086132,
    "sha256": "c47340efa29b6e78168ce7324688c0a890c5de094f1b1b4f3bf5055f46f87487",
}

TWIN_BASELINE = {
    "parts": 775,
    "verts": 34228,
    "tris": 65416,
    "bbox": "40.06 x 28.02 x 14.92",
    "bytes": 3433396,
    "sha256": "090d300d2c7049bf5eff67d5cf0b55c8590f13fd4ba8690ccc9b4ba8fe5df762",
}


def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    opts = {"disabled": [], "previews": True, "out_dir": OUT_DIR,
            "glb": GLB}
    i = 0
    while i < len(argv):
        arg = argv[i]
        if arg == "--disable" and i + 1 < len(argv):
            i += 1
            opts["disabled"].extend(argv[i].split(","))
        elif arg == "--no-previews":
            opts["previews"] = False
        elif arg == "--out-dir" and i + 1 < len(argv):
            i += 1
            opts["out_dir"] = argv[i]
        elif arg == "--glb" and i + 1 < len(argv):
            i += 1
            opts["glb"] = argv[i]
        i += 1
    return opts


def apply_palette(palette):
    for key, mat in palette.items():
        rgb = sm.STATION_PALETTE[key][0]
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        mat.roughness = sm.STATION_PALETTE[key][1]


# -------------------------------------------------------------- assembly --

def assemble(modules):
    parts = []
    module_stats = []
    for mod in modules:
        mod_parts = []
        for sub_name, sub_parts in mod.submodules():
            label = mod.part_prefix + sub_name
            tris = sum(max(0, len(face) - 2)
                       for part in sub_parts for face in part.faces)
            module_stats.append((label, len(sub_parts), tris))
            print("module %-14s parts=%-3d raw_tris=%d" % (
                label, len(sub_parts), tris))
            mod_parts.extend(sub_parts)
        placed = mod.place(mod_parts)
        print("main module %-8s placed parts=%d" % (mod.key, len(placed)))
        parts.extend(placed)
    print("total parts=%d" % len(parts))
    return parts, module_stats


def report_coplanar(misses):
    print("coplanar_pairs=%d" % len(misses))
    groups = {}
    for a, b, area in misses:
        key = tuple(sorted((a, b)))
        groups[key] = groups.get(key, 0) + 1
    for (a, b), count in sorted(groups.items(), key=lambda kv: -kv[1])[:30]:
        print("  coplanar_group %-30s / %-30s pairs=%d" % (a, b, count))
    for a, b, area in misses[:16]:
        print("  coplanar %s / %s area=%.4f" % (a, b, area))


def build(modules):
    kit.reset_scene()
    parts, module_stats = assemble(modules)
    misses = sm.check_coplanar(parts)
    report_coplanar(misses)
    palette = sm.make_materials()
    apply_palette(palette)
    sm.add_parts(parts, palette)
    return len(parts), misses, module_stats


# -------------------------------------------------------------- previews --

def setup_workbench(scene):
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.render.resolution_x = 800
    scene.render.resolution_y = 800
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


def render_hab_previews(hab_mod):
    """Workbench previews of the habitation main module on its own."""
    kit.reset_scene()
    sub_parts = []
    for _, parts in hab_mod.submodules():
        sub_parts.extend(parts)
    hab_parts = hab_mod.place(sub_parts)
    palette = sm.make_materials()
    apply_palette(palette)
    sm.add_parts(hab_parts, palette)

    os.makedirs(OUT_HAB, exist_ok=True)
    scene = bpy.context.scene
    setup_workbench(scene)
    lo, hi = sm.bounds()
    size = hi - lo
    center = (lo + hi) * 0.5
    maxdim = max(size.x, size.y, size.z)

    cam_data = bpy.data.cameras.new("HabPreviewCam")
    cam = bpy.data.objects.new("HabPreviewCam", cam_data)
    bpy.context.scene.collection.objects.link(cam)
    scene.camera = cam
    cam_data.type = 'ORTHO'
    cam_data.clip_start = maxdim * 0.01
    cam_data.clip_end = maxdim * 12.0
    directions = {
        "iso": Vector((0.55, 0.95, 0.42)),
        "front": Vector((0.0, 1.0, 0.0)),
        "side": Vector((1.0, 0.0, 0.0)),
        "top": Vector((0.0, 0.0, 1.0)),
    }
    spans = {
        "iso": maxdim * 1.06,
        "front": max(size.x, size.z) * 1.12,
        "side": max(size.y, size.z) * 1.12,
        "top": max(size.x, size.y) * 1.12,
    }
    for name in VIEWS:
        d = directions[name].normalized()
        cam.location = center + d * maxdim * 2.6
        cam.rotation_mode = 'QUATERNION'
        cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
        cam_data.ortho_scale = spans[name]
        scene.render.filepath = os.path.join(OUT_HAB, name + ".png")
        bpy.ops.render.render(write_still=True)

    target = Vector((center.x, center.y + size.y * 0.04,
                     center.z + size.z * 0.06))
    d = Vector((0.62, 0.86, 0.40)).normalized()
    cam.location = target + d * maxdim * 2.6
    cam.rotation_quaternion = (target - cam.location).normalized().to_track_quat('-Z', 'Y')
    cam_data.ortho_scale = maxdim * 0.66
    scene.render.filepath = os.path.join(OUT_HAB, "closeup.png")
    bpy.ops.render.render(write_still=True)


def render_port_previews(port_mod):
    """Workbench previews of the capital port module, plus a titan envelope.

    The titan placeholder box is added only after the module-only previews
    and lives in a scene that the assembler resets before exporting, so it
    never enters station.glb.
    """
    kit.reset_scene()
    sub_parts = []
    for _, parts in port_mod.submodules():
        sub_parts.extend(parts)
    port_parts = port_mod.place(sub_parts)
    palette = sm.make_materials()
    apply_palette(palette)
    sm.add_parts(port_parts, palette)

    os.makedirs(OUT_PORT, exist_ok=True)
    scene = bpy.context.scene
    setup_workbench(scene)
    lo, hi = sm.bounds()
    size = hi - lo
    center = (lo + hi) * 0.5
    maxdim = max(size.x, size.y, size.z)

    cam_data = bpy.data.cameras.new("PortPreviewCam")
    cam = bpy.data.objects.new("PortPreviewCam", cam_data)
    bpy.context.scene.collection.objects.link(cam)
    scene.camera = cam
    cam_data.type = 'ORTHO'
    cam_data.clip_start = maxdim * 0.01
    cam_data.clip_end = maxdim * 12.0
    directions = {
        "iso": Vector((0.55, 0.95, 0.42)),
        "front": Vector((0.0, 1.0, 0.0)),
        "side": Vector((1.0, 0.0, 0.0)),
        "top": Vector((0.0, 0.0, 1.0)),
    }
    spans = {
        "iso": maxdim * 1.06,
        "front": max(size.x, size.z) * 1.12,
        "side": max(size.y, size.z) * 1.12,
        "top": max(size.x, size.y) * 1.12,
    }
    for name in VIEWS:
        d = directions[name].normalized()
        cam.location = center + d * maxdim * 2.6
        cam.rotation_mode = 'QUATERNION'
        cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
        cam_data.ortho_scale = spans[name]
        scene.render.filepath = os.path.join(OUT_PORT, name + ".png")
        bpy.ops.render.render(write_still=True)

    target = Vector((26.0, 10.3, 1.2))
    d = Vector((0.55, 0.85, 0.38)).normalized()
    cam.location = target + d * maxdim * 2.6
    cam.rotation_quaternion = (target - cam.location).normalized().to_track_quat('-Z', 'Y')
    cam_data.ortho_scale = 22.0
    scene.render.filepath = os.path.join(OUT_PORT, "closeup.png")
    bpy.ops.render.render(write_still=True)

    w, dpt, h = PORT_SHIP_BOX
    cx, cy, cz = PORT_BERTH_CENTER
    x0, x1 = cx - w * 0.5, cx + w * 0.5
    y0, y1 = cy - dpt * 0.5, cy + dpt * 0.5
    z0, z1 = cz - h * 0.5, cz + h * 0.5
    box_verts = [
        (x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
        (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1),
    ]
    box_faces = [
        (0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4),
        (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7),
    ]
    ghost = kit.material("ScaleTitanPlaceholder", (0.26, 0.32, 0.40), 0.7)
    ghost.diffuse_color = (0.26, 0.32, 0.40, 1.0)
    kit.add_mesh("ScaleTitanPlaceholder", box_verts, box_faces, ghost, bevel=0.10)
    lo, hi = sm.bounds()
    size = hi - lo
    center = (lo + hi) * 0.5
    maxdim = max(size.x, size.y, size.z)
    cam_data.clip_start = maxdim * 0.01
    cam_data.clip_end = maxdim * 12.0
    d = Vector((0.55, 0.95, 0.42)).normalized()
    cam.location = center + d * maxdim * 2.6
    cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
    cam_data.ortho_scale = maxdim * 1.06
    scene.render.filepath = os.path.join(OUT_PORT, "scale_titan.png")
    bpy.ops.render.render(write_still=True)
    d = Vector((0.0, 0.0, 1.0))
    cam.location = center + d * maxdim * 2.6
    cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
    cam_data.ortho_scale = max(size.x, size.y) * 1.10
    scene.render.filepath = os.path.join(OUT_PORT, "scale_titan_top.png")
    bpy.ops.render.render(write_still=True)


def render_previews(out_dir, with_hab, with_port=False):
    os.makedirs(out_dir, exist_ok=True)
    scene = bpy.context.scene
    setup_workbench(scene)
    lo, hi = sm.bounds()
    size = hi - lo
    center = (lo + hi) * 0.5
    maxdim = max(size.x, size.y, size.z)

    cam_data = bpy.data.cameras.new("PreviewCam")
    cam = bpy.data.objects.new("PreviewCam", cam_data)
    bpy.context.scene.collection.objects.link(cam)
    scene.camera = cam
    cam_data.type = 'ORTHO'
    cam_data.clip_start = maxdim * 0.01
    cam_data.clip_end = maxdim * 12.0
    directions = {
        "iso": Vector((0.55, 0.95, 0.42)),
        "front": Vector((0.0, 1.0, 0.0)),
        "side": Vector((1.0, 0.0, 0.0)),
        "top": Vector((0.0, 0.0, 1.0)),
    }
    spans = {
        "iso": maxdim * 1.06,
        "front": max(size.x, size.z) * 1.12,
        "side": max(size.y, size.z) * 1.12,
        "top": max(size.x, size.y) * 1.12,
    }
    for name in VIEWS:
        d = directions[name].normalized()
        cam.location = center + d * maxdim * 2.6
        cam.rotation_mode = 'QUATERNION'
        cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
        cam_data.ortho_scale = spans[name]
        scene.render.filepath = os.path.join(out_dir, name + ".png")
        bpy.ops.render.render(write_still=True)

    cam_data.type = 'PERSP'
    cam_data.angle_y = math.radians(40.0)
    d = Vector((0.55, 1.00, 0.34)).normalized()
    cam.location = center + d * maxdim * 1.55
    cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
    scene.render.filepath = os.path.join(out_dir, "ingame.png")
    bpy.ops.render.render(write_still=True)

    cam_data.type = 'ORTHO'
    d = Vector((-0.60, 0.85, 0.45)).normalized()
    cam.location = center + d * maxdim * 2.6
    cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
    cam_data.ortho_scale = maxdim * 1.06
    scene.render.filepath = os.path.join(out_dir, "iso_port.png")
    bpy.ops.render.render(write_still=True)

    dock_center = Vector((SIDE_OFFSET, 12.2, 0.0))
    d = Vector((0.38, 1.00, 0.20)).normalized()
    cam.location = dock_center + d * 30.0
    cam.rotation_quaternion = (dock_center - cam.location).normalized().to_track_quat('-Z', 'Y')
    cam_data.ortho_scale = 10.5
    scene.render.filepath = os.path.join(out_dir, "dock.png")
    bpy.ops.render.render(write_still=True)

    if with_hab:
        hab_center = Vector((0.2, 12.4, 2.0))
        d = Vector((0.24, 0.94, 0.30)).normalized()
        cam.location = hab_center + d * 34.0
        cam.rotation_quaternion = (hab_center - cam.location).normalized().to_track_quat('-Z', 'Y')
        cam_data.ortho_scale = 18.0
        scene.render.filepath = os.path.join(out_dir, "hab_close.png")
        bpy.ops.render.render(write_still=True)
    if with_port:
        port_center = Vector((30.0, 10.8, 0.4))
        d = Vector((0.35, 0.95, 0.40)).normalized()
        cam.location = port_center + d * 70.0
        cam.rotation_quaternion = (port_center - cam.location).normalized().to_track_quat('-Z', 'Y')
        cam_data.ortho_scale = 40.0
        scene.render.filepath = os.path.join(out_dir, "port_close.png")
        bpy.ops.render.render(write_still=True)

    shading = scene.display.shading
    shading.color_type = 'SINGLE'
    shading.single_color = (0.86, 0.90, 0.98)
    shading.light = 'FLAT'
    shading.show_shadows = False
    shading.show_cavity = False
    scene.render.resolution_x = 120
    scene.render.resolution_y = 120
    cam_data.type = 'ORTHO'
    cam_data.ortho_scale = maxdim * 1.05
    d = Vector((0.55, 0.95, 0.42)).normalized()
    cam.location = center + d * maxdim * 2.6
    cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
    scene.render.filepath = os.path.join(out_dir, "thumb_120.png")
    bpy.ops.render.render(write_still=True)


# ----------------------------------------------------------------- report --

def glb_report(path):
    with open(path, "rb") as fh:
        raw = fh.read()
    magic, version, total = struct.unpack_from("<4sII", raw, 0)
    chunk_len, chunk_type = struct.unpack_from("<I4s", raw, 12)
    doc = json.loads(raw[20:20 + chunk_len].decode("utf-8"))
    names = sorted({n.get("name", "") for n in doc.get("nodes", [])})
    mats = sorted({m.get("name", "") for m in doc.get("materials", [])})
    sha = hashlib.sha256(raw).hexdigest()
    return {"bytes": len(raw), "sha256": sha, "nodes": names,
            "materials": mats, "magic": magic.decode("ascii"),
            "version": version}


def report(out_dir, modules, parts_count, misses, module_stats, info,
           lo, hi, glb_info):
    size = hi - lo
    module_keys = [mod.key for mod in modules]
    title = ("# station_v4 -- twin parallel hulls on the mid-axis with link "
             "platform"
             + (" and forward habitation quarter" if "hab" in module_keys else "")
             + (" and outboard capital ship port" if "port" in module_keys else "")
             + "\n")
    lines = [title,
             "## Build\n", "```bash",
             "/mnt/d/software/Blender/blender.exe --background --factory-startup \\",
             "  --python 'D:\\code\\Alcubierre\\tool\\gen\\build_station.py'", "```\n",
             "The assembler reads the main-module registry "
             "(`tool/gen/station_module_registry.py`); disable a module with "
             "`-- --disable <key>` after the script path.\n",
             "## Counts\n", "| item | value |", "|---|---|",
             "| parts | %d |" % parts_count]
    for name, part_count, tris in module_stats:
        lines.append("| module %s (raw) | %d parts / %d tris |" % (
            name, part_count, tris))
    lines += ["| meshes / materials | %d / %d |" % (
        info["meshes"], len(info["materials"])),
              "| vertices / triangles | %d / %d |" % (info["verts"], info["tris"]),
              "| bbox (X x Y x Z) | %.2f x %.2f x %.2f |" % (size.x, size.y, size.z),
              "| bbox min / max | (%.2f, %.2f, %.2f) / (%.2f, %.2f, %.2f) |" % (
                  lo.x, lo.y, lo.z, hi.x, hi.y, hi.z),
              "| coplanar pairs | %d |" % len(misses),
              "| glb | `assets/models/station.glb` (%d bytes) |" % glb_info["bytes"],
              "| glb sha256 | `%s` |" % glb_info["sha256"],
              "| glb nodes | %s |" % ", ".join(glb_info["nodes"]),
              "| glb materials | %s |" % ", ".join(glb_info["materials"]), "",
              "## Modules\n"]
    stats_by_label = {name: (count, tris)
                      for name, count, tris in module_stats}
    for mod in modules:
        lines.append("- **%s** (%s) -- anchor `%s`, transform flip_y=%s "
                     "centre=%s offset=%s" % (
                         mod.key, mod.title, mod.info.get("anchor"),
                         mod.flip_y, mod.centre, mod.offset))
        lines.append("  - %s" % mod.info.get("description", ""))
        for conn in mod.info.get("connections", []):
            lines.append("  - connection: %s" % conn)
        sub_notes = mod.info.get("sub_notes", {})
        for sub_name, _ in mod.submodules():
            label = mod.part_prefix + sub_name
            count, tris = stats_by_label.get(label, (0, 0))
            note = sub_notes.get(sub_name, "")
            lines.append("  - **%s** (%d parts / %d raw tris): %s" % (
                label, count, tris, note))
    lines += ["", "## Layout and joints\n",
              "- Hull axes parallel to Y at x = +%.1f (hub, harbour at +Y) and "
              "x = -%.1f (bastion, rotated 180 degrees, harbour at -Y), both "
              "centred in Y/Z; link platform spans x = -9.8..9.8 through "
              "the mid-axis (deck y -2.9..2.9, z -1.2..1.5)." % (
                  SIDE_OFFSET, SIDE_OFFSET)]
    if "hab" in module_keys:
        lines += [
            "- Habitation quarter (hab) placed at offset (0.20, 11.85, 0.0): "
            "base hull world x -4.05..4.45, y 6.95..16.75; prow bay to "
            "y 17.40, entry step to y 17.57 (bbox y max 17.64); centre "
            "x 0.20.",
            "- Hab joints (world): gangway x -2.95..-1.05, y 2.60..7.20, "
            "z 0.30..1.80 (embedded 0.30 into the link deck north edge and "
            "0.40 into the hab aft face); east bridge x 3.80..7.84, "
            "y 8.50..10.10, z -1.30..0.40 (embedded into the hab hull and "
            "0.5-0.6 into the hub bow dock drum, keyed through the port "
            "dock armour lug); west bridge x -9.05..-3.40, y 8.45..10.05, "
            "z 1.03..2.24 (embedded into the hab hull and 0.4-1.7 into the "
            "bastion inner flank; 0.07 above the reactor side cap and 0.85 "
            "above the neighbour radiator bank; the west annex sits 0.12 "
            "above the radiator rail).",
            "- Docking clearance: apart from the east bridge keying into "
            "the dock drum, the habitation quarter stays at world x <= 5.37, "
            "leaving >= 0.73 clear of the hub bow dock and its approach "
            "guide rails (nearest dock part at world x 6.10), so the +Y "
            "harbour and its approach lane stay unobstructed; the -Y "
            "bastion harbour and both outer side berths are untouched.",
        ]
    if "port" in module_keys:
        lines += [
            "- Capital ship port (port) authored in world coordinates with "
            "offset (0, 0, 0): access bridge x 12.05..21.60, y 8.58..10.22, "
            "z -1.44..0.14 keyed into the outer flank of the hub bow dock "
            "drum (embedded through the outer dock armour at x 12.03..12.87, "
            "outside the 1.9-radius dock bore); roof cap, four orange roof "
            "dashes, side strips and an underside strut.",
            "- Pier head x 21.00..27.80, y 7.55..12.45, base z -1.50..0.90, "
            "upper deck to z 1.37, control tower/dish/mast to z 4.60, "
            "transfer gantry beam y 7.86..12.00 at z 3.16..3.62, two service "
            "tanks and deck T guide; head belts stay y 7.48..12.52.",
            "- Mooring spine x 24.40..92.40 on y 10.0 (girder y 9.15..10.85, "
            "z -0.85..0.75; top deck to z 0.92; open under-truss chord to "
            "z -1.71 with 13 hangers and 12 diagonals); six mooring stations "
            "at x 31.0/42.5/54.0/65.5/77.0/88.5 (station span 57.5) with "
            "fender pads at y 12.60..13.10 (z -1.55..1.55, LIGHT caps to "
            "z +/-1.76) and orange warning bars to y 13.16; four umbilical "
            "stations at x 36.75/48.25/71.25/82.75 (ring/plug faces to "
            "y 13.14); centre boarding tower at x 59.75 (to z 4.55) with "
            "enclosed gangway to an airlock at y 13.14 (orange hatch strip "
            "to y 13.18); far-end approach pylon at x 91.02 to z 3.44.",
            "- Capital berth envelope: open outboard of the spine on the +Y "
            "side. Designed for the 57 x 8 x 4.6 glb-unit titan envelope "
            "centred at (59.0, 17.32, 0.0), i.e. hull x 30.5..87.5, "
            "y 13.32..21.32, z -2.3..2.3 (inboard clearance 0.14 from the "
            "furthest orange bars at y 13.16 and 0.22 from the pads at "
            "y 13.10). The whole +Y outboard side (y > 13.18), the top and "
            "both X ends are free of port geometry: no docking collar, no "
            "hoop and no enclosing frame; mooring arms and pads all reach "
            "out from the inboard spine only. Approach can be made along the "
            "open +Y side or from the open +X end of the 67-unit spine.",
            "- Port clearance: port geometry stays at y >= 7.48 (pier belt) "
            "and x >= 21.00 except the access bridge, so the starboard "
            "small-ship berth (x 12.03..19.73, y 2.78..6.94) keeps >= 0.54 "
            "in Y and >= 1.27 in X, and its +X approach stays clear. The "
            "hub +Y harbour and approach lane (x 6.10..13.34, y > 14.01) "
            "are untouched: the bridge enters the dock drum at y 8.58..10.22, "
            "well below the lane, and every pier/spine/arm part is at "
            "x >= 21.00. Habitation quarter (x <= 5.44), bastion, -Y "
            "harbour and -X side berth are not touched.",
        ]
    lines += ["- Forward main port (+Y, right hull): 16-sided collar outer "
              "radius 3.05 (diameter 6.10), deep recessed dark basin, four "
              "diagonal jaws, two guide rails and eight orange collar beacons.",
              "- Aft main port (-Y, left hull rotated 180 degrees): 16-sided "
              "collar outer radius 3.10 (diameter 6.20), deep recessed dark "
              "basin, six inward-curling claws, two guide rails and eight "
              "orange collar beacons.",
              "- Outer side berths (+X on the right hull, -X on the rotated "
              "left hull): open pads with orange T guides, clamp arms and "
              "corner beacon posts.",
              "", "## Pre-port baseline equivalence\n",
              "| item | pre-port full station (port disabled) | current full station |",
              "|---|---|---|",
              "| parts | %d | %d |" % (PRE_PORT_BASELINE["parts"], parts_count),
              "| vertices | %d | %d |" % (PRE_PORT_BASELINE["verts"], info["verts"]),
              "| triangles | %d | %d |" % (PRE_PORT_BASELINE["tris"], info["tris"]),
              "| bbox (X x Y x Z) | %s | %.2f x %.2f x %.2f |" % (
                  PRE_PORT_BASELINE["bbox"], size.x, size.y, size.z),
              "| glb bytes | %d | %d |" % (PRE_PORT_BASELINE["bytes"],
                                          glb_info["bytes"]),
              "| glb sha256 | `%s` | `%s` |" % (
                  PRE_PORT_BASELINE["sha256"], glb_info["sha256"]),
              "",
              "Re-run with `-- --disable port` to reproduce the pre-port full "
              "station byte for byte; the geometry, transforms and ordering "
              "of hub, bastion, link and hab are untouched by the port "
              "module.",
              "", "## Twin-hull baseline equivalence\n",
              "| item | twin baseline (hab and port disabled) | pre-port full station |",
              "|---|---|---|",
              "| parts | %d | %d |" % (TWIN_BASELINE["parts"],
                                       PRE_PORT_BASELINE["parts"]),
              "| vertices | %d | %d |" % (TWIN_BASELINE["verts"],
                                          PRE_PORT_BASELINE["verts"]),
              "| triangles | %d | %d |" % (TWIN_BASELINE["tris"],
                                           PRE_PORT_BASELINE["tris"]),
              "| bbox (X x Y x Z) | %s | %s |" % (
                  TWIN_BASELINE["bbox"], PRE_PORT_BASELINE["bbox"]),
              "| glb bytes | %d | %d |" % (TWIN_BASELINE["bytes"],
                                         PRE_PORT_BASELINE["bytes"]),
              "| glb sha256 | `%s` | `%s` |" % (
                  TWIN_BASELINE["sha256"], PRE_PORT_BASELINE["sha256"]),
              "",
              "Re-run with `-- --disable hab,port` to reproduce the twin-hull "
              "baseline (hub, bastion, link only).",
              "", "## Preview\n"]
    for name in VIEWS + ("ingame", "thumb_120") + EXTRA_VIEWS:
        lines.append("- `%s.png`" % name)
    if "hab" in module_keys:
        lines.append("- `hab_close.png` (habitation quarter close-up on the station)")
        lines.append("- habitation module alone: `../hab/iso.png`, `../hab/front.png`, "
                     "`../hab/side.png`, `../hab/top.png`, `../hab/closeup.png`")
    if "port" in module_keys:
        lines.append("- `port_close.png` (pier head and near mooring stations on the station)")
        lines.append("- capital port module alone: `../port/iso.png`, `../port/front.png`, "
                     "`../port/side.png`, `../port/top.png`, `../port/closeup.png`")
        lines.append("- scale check with a non-exported 57 x 8 x 4.6 glb-unit "
                     "titan placeholder box: `../port/scale_titan.png`, "
                     "`../port/scale_titan_top.png`")
    lines.append("")
    if misses:
        lines.append("## Coplanar pairs (first 16)\n")
        for a, b, area in misses[:16]:
            lines.append("- `%s` / `%s` area %.4f" % (a, b, area))
        lines.append("")
    open(os.path.join(out_dir, "NOTES.md"), "w").write("\n".join(lines))


def main():
    opts = parse_args()
    modules = registry.select_modules(opts["disabled"])
    hab_mod = next((mod for mod in modules if mod.key == "hab"), None)
    port_mod = next((mod for mod in modules if mod.key == "port"), None)
    if opts["previews"] and hab_mod is not None:
        render_hab_previews(hab_mod)
    if opts["previews"] and port_mod is not None:
        render_port_previews(port_mod)

    parts_count, misses, module_stats = build(modules)
    sm.merge_by_material()
    os.makedirs(opts["out_dir"], exist_ok=True)
    glb_path = opts["glb"]
    glb_dir = os.path.dirname(glb_path)
    if glb_dir:
        os.makedirs(glb_dir, exist_ok=True)
    kit.export_glb(glb_path)
    glb_info = glb_report(glb_path)
    info = sm.counts()
    lo, hi = sm.bounds()
    report(opts["out_dir"], modules, parts_count, misses, module_stats,
           info, lo, hi, glb_info)
    if opts["previews"]:
        render_previews(opts["out_dir"], hab_mod is not None,
                        port_mod is not None)
    size = hi - lo
    print("final meshes=%d verts=%d tris=%d materials=%s" % (
        info["meshes"], info["verts"], info["tris"], ",".join(info["materials"])))
    print("bbox=%.2f x %.2f x %.2f" % (size.x, size.y, size.z))
    print("glb bytes=%d sha256=%s" % (glb_info["bytes"], glb_info["sha256"]))
    print("glb nodes=%s materials=%s" % (",".join(glb_info["nodes"]),
                                         ",".join(glb_info["materials"])))
    print("coplanar=%d glb=%s" % (len(misses), glb_path))


main()
