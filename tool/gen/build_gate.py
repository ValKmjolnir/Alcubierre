"""Angular gate builder: faceted armour ring clamped by four fortress pylons.

    blender.exe --background --factory-startup --python <repo>/tool/gen/build_gate.py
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

import gate_modules as gm
import kit
import station_modules_v2 as sm

OUT_DIR = os.path.normpath(os.path.join(HERE, "..", "out", "gate_ref", "v1"))
GLB = os.path.normpath(os.path.join(HERE, "..", "..", "assets", "models", "gate.glb"))
VIEWS = ("front", "side", "top", "iso")


def build():
    kit.reset_scene()
    modules = gm.all_modules()
    parts = []
    module_stats = []
    for name, module_parts in modules:
        tris = sum(max(0, len(face) - 2)
                   for part in module_parts for face in part.faces)
        module_stats.append((name, len(module_parts), tris))
        print("module %-8s parts=%-3d raw_tris=%d" % (name, len(module_parts), tris))
        parts.extend(module_parts)
    print("total parts=%d" % len(parts))

    misses = sm.check_coplanar(parts)
    print("coplanar_pairs=%d" % len(misses))
    groups = {}
    for a, b, area in misses:
        key = tuple(sorted((a, b)))
        groups[key] = groups.get(key, 0) + 1
    for (a, b), count in sorted(groups.items(), key=lambda kv: -kv[1]):
        print("  coplanar_group %-30s / %-30s pairs=%d" % (a, b, count))
    for a, b, area in misses[:16]:
        print("  coplanar %s / %s area=%.4f" % (a, b, area))

    palette = gm.make_materials()
    for key, mat in palette.items():
        rgb = gm.GATE_PALETTE[key][0]
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        mat.roughness = gm.GATE_PALETTE[key][1]
    sm.add_parts(parts, palette)
    return len(parts), misses, module_stats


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


def render_previews():
    os.makedirs(OUT_DIR, exist_ok=True)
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
        scene.render.filepath = os.path.join(OUT_DIR, name + ".png")
        bpy.ops.render.render(write_still=True)

    cam_data.type = 'PERSP'
    cam_data.angle_y = math.radians(40.0)
    d = Vector((0.55, 1.00, 0.34)).normalized()
    cam.location = center + d * maxdim * 1.55
    cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
    scene.render.filepath = os.path.join(OUT_DIR, "ingame.png")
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
    d = directions["iso"].normalized()
    cam.location = center + d * maxdim * 2.6
    cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
    scene.render.filepath = os.path.join(OUT_DIR, "thumb_120.png")
    bpy.ops.render.render(write_still=True)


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


def report(parts_count, misses, module_stats, info, lo, hi, glb_info):
    size = hi - lo
    lines = ["# gate_v1 -- faceted armour ring / four fortress pylons\n", "## Build\n", "```bash",
             "/mnt/d/software/Blender/blender.exe --background --factory-startup \\",
             "  --python 'D:\\code\\Alcubierre\\tool\\gen\\build_gate.py'", "```\n",
             "## Counts\n", "| item | value |", "|---|---|",
             "| parts | %d |" % parts_count]
    for name, part_count, tris in module_stats:
        lines.append("| module %s (raw) | %d parts / %d tris |" % (name, part_count, tris))
    lines += ["| meshes / materials | %d / %d |" % (info["meshes"], len(info["materials"])),
              "| vertices / triangles | %d / %d |" % (info["verts"], info["tris"]),
              "| bbox (X x Y x Z) | %.2f x %.2f x %.2f |" % (size.x, size.y, size.z),
              "| bbox min / max | (%.2f, %.2f, %.2f) / (%.2f, %.2f, %.2f) |" % (
                  lo.x, lo.y, lo.z, hi.x, hi.y, hi.z),
              "| coplanar pairs | %d |" % len(misses),
              "| glb | `assets/models/gate.glb` (%d bytes) |" % glb_info["bytes"],
              "| glb sha256 | `%s` |" % glb_info["sha256"],
              "| glb nodes | %s |" % ", ".join(glb_info["nodes"]),
              "| glb materials | %s |" % ", ".join(glb_info["materials"]), "",
              "## Modules\n",
              "- ring: 16 segmented hull armour bays (grooved between bays), raised light/panel face plates, diagonal orange bars, recessed drum, raised emitter rail with 16 orange slits per face.",
              "- pylons: four cardinal stepped blocks (root / mid / head / tip) with face armour, windows, six radiator fins, sensor mast, crossbar and beacon; the top pylon carries a taller mast, cupola plates and a front sensor dish.",
              "- cradles: four diagonal counterweight cradles sitting proud of the shell with an orange slit on each face.",
              "", "## Preview\n"]
    for name in VIEWS + ("ingame", "thumb_120"):
        lines.append("- `%s.png`" % name)
    lines.append("")
    if misses:
        lines.append("## Coplanar pairs (first 16)\n")
        for a, b, area in misses[:16]:
            lines.append("- `%s` / `%s` area %.4f" % (a, b, area))
        lines.append("")
    open(os.path.join(OUT_DIR, "NOTES.md"), "w").write("\n".join(lines))


def main():
    parts_count, misses, module_stats = build()
    sm.merge_by_material()
    os.makedirs(OUT_DIR, exist_ok=True)
    kit.export_glb(GLB)
    glb_info = glb_report(GLB)
    info = sm.counts()
    lo, hi = sm.bounds()
    report(parts_count, misses, module_stats, info, lo, hi, glb_info)
    render_previews()
    size = hi - lo
    print("final meshes=%d verts=%d tris=%d materials=%s" % (
        info["meshes"], info["verts"], info["tris"], ",".join(info["materials"])))
    print("bbox=%.2f x %.2f x %.2f" % (size.x, size.y, size.z))
    print("glb bytes=%d sha256=%s" % (glb_info["bytes"], glb_info["sha256"]))
    print("glb nodes=%s materials=%s" % (",".join(glb_info["nodes"]),
                                         ",".join(glb_info["materials"])))
    print("coplanar=%d glb=%s" % (len(misses), GLB))


main()
