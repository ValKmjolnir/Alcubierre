"""EVE-style pilot capsule (pod) builder: teardrop pressure hull, canopy band,
two swept stub fins, three rear thruster bells, sensor antennae and greebles.

    blender.exe --background --factory-startup --python tool/gen/build_capsule.py

The model is authored in Blender's frame (X right, Y forward, Z up) and
exported through the glTF Y-up conversion, landing in the ship asset
convention: hull +Y up, nose toward -Z.  Overall size is 3.0 long x 2.0 wide
x 1.8 high in world units (model_target_length = 3.0).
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

import capsule_modules as cm
import kit
import station_modules_v2 as sm

OUT_DIR = os.path.normpath(os.path.join(HERE, "..", "out", "capsule"))
GLB = os.path.normpath(os.path.join(
    HERE, "..", "..", "assets", "models", "capsule.glb"))
VIEWS = ("iso", "rear", "front", "side", "top")


def build():
    kit.reset_scene()
    modules = cm.all_modules()
    parts = []
    module_stats = []
    for name, module_parts in modules:
        tris = sum(max(0, len(face) - 2)
                   for part in module_parts for face in part.faces)
        module_stats.append((name, len(module_parts), tris))
        print("module %-8s parts=%-3d raw_tris=%d" % (
            name, len(module_parts), tris))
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
    for a, b, area in misses[:24]:
        print("  coplanar %s / %s area=%.4f" % (a, b, area))

    palette = cm.make_materials()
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

    cam_data = bpy.data.cameras.new("CapsulePreviewCam")
    cam = bpy.data.objects.new("CapsulePreviewCam", cam_data)
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam_data.type = 'ORTHO'
    cam_data.clip_start = maxdim * 0.01
    cam_data.clip_end = maxdim * 12.0
    directions = {
        "iso": Vector((0.55, 0.95, 0.42)),
        "rear": Vector((-0.50, -1.00, 0.32)),
        "front": Vector((0.0, 1.0, 0.0)),
        "side": Vector((1.0, 0.0, 0.0)),
        "top": Vector((0.0, 0.0, 1.0)),
    }
    spans = {
        "iso": maxdim * 1.06,
        "rear": maxdim * 1.06,
        "front": max(size.x, size.z) * 1.12,
        "side": max(size.y, size.z) * 1.12,
        "top": max(size.x, size.y) * 1.12,
    }
    for name in VIEWS:
        d = directions[name].normalized()
        cam.location = center + d * maxdim * 2.6
        cam.rotation_mode = 'QUATERNION'
        cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat(
            '-Z', 'Y')
        cam_data.ortho_scale = spans[name]
        scene.render.filepath = os.path.join(OUT_DIR, name + ".png")
        bpy.ops.render.render(write_still=True)

    cam_data.type = 'PERSP'
    cam_data.angle_y = math.radians(40.0)
    d = Vector((0.55, 1.00, 0.34)).normalized()
    cam.location = center + d * maxdim * 1.55
    cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat(
        '-Z', 'Y')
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
    cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat(
        '-Z', 'Y')
    scene.render.filepath = os.path.join(OUT_DIR, "thumb_120.png")
    bpy.ops.render.render(write_still=True)
    print("previews rendered to %s" % OUT_DIR)


def glb_report(path):
    with open(path, "rb") as fh:
        raw = fh.read()
    magic, version, total = struct.unpack_from("<4sII", raw, 0)
    chunk_len, chunk_type = struct.unpack_from("<I4s", raw, 12)
    doc = json.loads(raw[20:20 + chunk_len].decode("utf-8"))
    names = sorted({n.get("name", "") for n in doc.get("nodes", [])})
    mats = sorted({m.get("name", "") for m in doc.get("materials", [])})
    accessors = doc.get("accessors", [])
    mat_names = [m.get("name", "") for m in doc.get("materials", [])]
    lo = [1e30, 1e30, 1e30]
    hi = [-1e30, -1e30, -1e30]
    prims = []
    for mesh in doc.get("meshes", []):
        for prim in mesh.get("primitives", []):
            acc = accessors[prim["attributes"]["POSITION"]]
            pmin, pmax = acc.get("min"), acc.get("max")
            if pmin and pmax:
                for i in range(3):
                    lo[i] = min(lo[i], pmin[i])
                    hi[i] = max(hi[i], pmax[i])
            idx = accessors[prim["indices"]] if "indices" in prim else None
            prims.append({
                "mesh": mesh.get("name", ""),
                "material": mat_names[prim.get("material", -1)]
                if "material" in prim else "",
                "positions": acc["count"],
                "indices": idx["count"] if idx else 0,
            })
    return {"bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest(),
            "nodes": names, "materials": mats,
            "magic": magic.decode("ascii"), "version": version,
            "lo": lo, "hi": hi, "primitives": prims}


def report(parts_count, misses, module_stats, info, lo, hi, glb_info):
    size = hi - lo
    gsize = [glb_info["hi"][i] - glb_info["lo"][i] for i in range(3)]
    lines = [
        "# capsule_v1 -- EVE-style pilot capsule (pod)\n", "## Build\n",
        "```bash",
        "cd /mnt/d/code/Alcubierre && /mnt/d/software/Blender/blender.exe \\",
        "  --background --factory-startup --python 'D:\\code\\Alcubierre\\tool\\gen\\build_capsule.py'",
        "```\n",
        "## Counts\n", "| item | value |", "|---|---|",
        "| parts | %d |" % parts_count]
    for name, part_count, tris in module_stats:
        lines.append("| module %s (raw) | %d parts / %d tris |" % (
            name, part_count, tris))
    lines += [
        "| meshes / materials | %d / %d |" % (
            info["meshes"], len(info["materials"])),
        "| vertices / triangles | %d / %d |" % (info["verts"], info["tris"]),
        "| blender bbox (X x Y x Z) | %.2f x %.2f x %.2f |" % (
            size.x, size.y, size.z),
        "| blender bbox min / max | (%.2f, %.2f, %.2f) / (%.2f, %.2f, %.2f) |" % (
            lo.x, lo.y, lo.z, hi.x, hi.y, hi.z),
        "| glb bbox (X x Y x Z) | %.2f x %.2f x %.2f |" % tuple(gsize),
        "| glb bbox min / max | (%.2f, %.2f, %.2f) / (%.2f, %.2f, %.2f) |" % (
            glb_info["lo"][0], glb_info["lo"][1], glb_info["lo"][2],
            glb_info["hi"][0], glb_info["hi"][1], glb_info["hi"][2]),
        "| coplanar pairs | %d |" % len(misses),
        "| glb | `assets/models/capsule.glb` (%d bytes) |" % glb_info["bytes"],
        "| glb sha256 | `%s` |" % glb_info["sha256"],
        "| glb nodes | %s |" % ", ".join(glb_info["nodes"]),
        "| glb materials | %s |" % ", ".join(glb_info["materials"]), "",
        "Orientation: authored in Blender (X right, Y forward/nose = +Y, Z up);"
        " glTF export maps this to hull +Y up and nose toward -Z, matching"
        " `corvette.glb` / `titan.glb`. With `model_target_length = 3.0` the"
        " model's longest axis is already 3.0, so it needs no rescale.",
        "",
        "## Modules\n",
        "- hull: 16-point ellipse pressure hull (15 stations, rounded nose at"
        " y=+1.50 to tail at y=-1.31), wrap-around canopy band (dark frame,"
        " proud cyan glass, orange brow strip), forward light and aft dark"
        " seam belts, dorsal spine ridge, ventral keel fairing with a light"
        " skid pad.",
        "- fins: one short swept stub fin per side (dark root collar, light"
        " blade, orange top strip) reaching x = +/-1.00.",
        "- greeble: aft dorsal equipment pod with light cap and orange"
        " indicator slit, both flank access hatches with orange slits, four"
        " dark forward/aft RCS blocks.",
        "- antenna: two thin swept sensor antennae with orange beacon tips.",
        "- engine: dark tailcone, three 10-sided thruster bells in a triangle"
        " (each a dark bell, light lip ring proud to y=-1.50 and recessed"
        " orange accent disc), tips set the 3.00 overall length.",
        "",
        "## Preview\n"]
    for name in VIEWS + ("ingame", "thumb_120"):
        lines.append("- `%s.png`" % name)
    lines.append("")
    if misses:
        lines.append("## Coplanar pairs (first 24)\n")
        for a, b, area in misses[:24]:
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
    gsize = [glb_info["hi"][i] - glb_info["lo"][i] for i in range(3)]
    print("final meshes=%d verts=%d tris=%d materials=%s" % (
        info["meshes"], info["verts"], info["tris"], ",".join(info["materials"])))
    print("blender bbox=%.3f x %.3f x %.3f (X width, Y length, Z height)" % (
        size.x, size.y, size.z))
    print("glb bbox=%.3f x %.3f x %.3f (X width, Y up, Z length) min=(%.3f, %.3f, %.3f) max=(%.3f, %.3f, %.3f)" % (
        gsize[0], gsize[1], gsize[2],
        glb_info["lo"][0], glb_info["lo"][1], glb_info["lo"][2],
        glb_info["hi"][0], glb_info["hi"][1], glb_info["hi"][2]))
    print("glb bytes=%d sha256=%s" % (glb_info["bytes"], glb_info["sha256"]))
    print("glb nodes=%s materials=%s" % (",".join(glb_info["nodes"]),
                                         ",".join(glb_info["materials"])))
    print("glb primitives:")
    for prim in glb_info["primitives"]:
        print("  %-12s %-14s positions=%-5d indices=%d" % (
            prim["mesh"], prim["material"], prim["positions"],
            prim["indices"]))
    print("coplanar=%d parts=%d glb=%s" % (len(misses), parts_count, GLB))


main()
