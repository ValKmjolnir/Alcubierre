"""Talon corvette builder: 150 m low-profile lozenge hull, swept wings, six bells.

Design statement -- compact, low, layered.  The hull keeps a low smooth upper
line: a flush prow beak, a wide flat armour deck, a broad low stepped command
block and a low engine cuff carry all detail along the hull rather than above
it.  Forbidden: plain cuboids, smooth tubes, vertical bridge towers, humps or a
scaled-down destroyer wedge.  Visual event: orange prow band, low bridge visor
and wing-edge strips against steel-blue plates and dark recesses.

    blender.exe --background --factory-startup --python <repo>/tool/gen/build_corvette.py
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
import corvette_modules as smd
import station_modules_v2 as sm

OUT_DIR = os.path.normpath(os.path.join(HERE, "..", "out", "ship_ref", "v3"))
GLB = os.path.normpath(os.path.join(
    HERE, "..", "..", "assets", "models", "corvette.glb"))
VIEWS = ("iso", "front", "side", "top")
ENGINE_LENGTH = 15.0


def build():
    kit.reset_scene()
    modules = smd.all_modules()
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
    for a, b, area in misses[:16]:
        print("  coplanar %s / %s area=%.4f" % (a, b, area))

    palette = smd.make_materials()
    for key, mat in palette.items():
        rgb = smd.SHIP_PALETTE[key][0]
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        mat.roughness = smd.SHIP_PALETTE[key][1]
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


def engine_hardpoints(lo, hi):
    """Convert Blender-frame socket centres to engine hull-local coordinates."""
    center = (lo + hi) * 0.5
    size = hi - lo
    scale = ENGINE_LENGTH / max(size.x, size.y, size.z)
    rows = []
    for i, (name, x, y, facing) in enumerate(smd.SOCKETS):
        z_surface = smd.socket_surface(y, facing)
        pg = (x, z_surface, -y)
        cg = (center.x, center.z, -center.y)
        local = ((pg[0] - cg[0]) * scale,
                 (pg[1] - cg[1]) * scale,
                 (pg[2] - cg[2]) * scale)
        r_out = smd.SOCKET_R_OUT * scale
        rows.append((i, name, local, facing, "small", r_out,
                     (x, y, z_surface)))
    return rows, scale


def cpp_hardpoints(rows):
    lines = []
    for i, name, local, facing, size_class, r_out, bc in rows:
        dir_name = "kUp" if facing > 0 else "kDown"
        ang = "180.0f, -10.0f, 80.0f" if facing > 0 else "180.0f, 0.0f, 70.0f"
        lines.append("                { { %.2ff, %.2ff, %.2ff }, kForward, %s, "
                     "weapon_size::small, %s }," % (
                         local[0], local[1], local[2], dir_name, ang))
    return lines


def report(parts_count, misses, module_stats, info, lo, hi, glb_info,
           hp_rows, hp_scale):
    size = hi - lo
    lines = ["# corvette_v3 -- 150 m low-profile talon corvette / swept wing blades\n",
             "## Build\n", "```bash",
             "/mnt/d/software/Blender/blender.exe --background --factory-startup \\",
             "  --python 'D:\\code\\Alcubierre\\tool\\gen\\build_corvette.py'", "```\n",
             "## Counts\n", "| item | value |", "|---|---|",
             "| parts | %d |" % parts_count]
    for name, part_count, tris in module_stats:
        lines.append("| module %s (raw) | %d parts / %d tris |" % (
            name, part_count, tris))
    lines += [
        "| meshes / materials | %d / %d |" % (info["meshes"], len(info["materials"])),
        "| vertices / triangles | %d / %d |" % (info["verts"], info["tris"]),
        "| bbox (X x Y x Z) | %.2f x %.2f x %.2f |" % (size.x, size.y, size.z),
        "| bbox min / max | (%.2f, %.2f, %.2f) / (%.2f, %.2f, %.2f) |" % (
            lo.x, lo.y, lo.z, hi.x, hi.y, hi.z),
        "| coplanar pairs | %d |" % len(misses),
        "| glb | `assets/models/corvette.glb` (%d bytes) |" % glb_info["bytes"],
        "| glb sha256 | `%s` |" % glb_info["sha256"],
        "| glb nodes | %s |" % ", ".join(glb_info["nodes"]),
        "| glb materials | %s |" % ", ".join(glb_info["materials"]), "",
        "## Modules\n",
        "- hull: nine-station low eight-point lozenge hull (bow +68, stern -64), dark ventral keel blade, wide low flat-topped dorsal armour deck, layered light deck plates with dark slots and low aft deck hatch.",
        "- bow: low flush prow beak with light spine ridge and orange visor band, mirrored light bow cheek strakes with orange flank strips.",
        "- command: broad low stepped command block flush on the forward deck (hull / light / panel tiers), low orange bridge visor, flush orange flank slits and a low octagonal sensor base+dish; no tower or hump.",
        "- wing: two short swept wing blades with light armour plates, dark vents, orange outer edge strips, dark root belts and swept wingtip fins with orange caps.",
        "- aft: low dark engine cuff, flush light engine cap with orange slit, six octagonal bells in a 2x2 quad plus outboard pair (light lips, orange rims, recessed dark plugs), three stacked radiator vanes per side.",
        "- sockets: five dorsal and two ventral empty small sockets; each has a low dark base pad, raised octagonal light ring and recessed dark cap.",
        "", "## Hardpoints (engine hull-local, scale %.5f)\n" % hp_scale,
        "| # | socket | blender center (x, y, z) | engine local (x, y, z) | facing | class | socket r |",
        "|---|---|---|---|---|---|---|"]
    for i, name, local, facing, size_class, r_out, bc in hp_rows:
        lines.append("| %d | %s | (%.2f, %.2f, %.2f) | (%.3f, %.3f, %.3f) | %s | %s | %.2f |" % (
            i, name, bc[0], bc[1], bc[2],
            local[0], local[1], local[2],
            "up" if facing > 0 else "down", size_class, r_out))
    lines += ["",
              "Forward is {0, 0, -1} for all sockets; up-facing sockets use facing {0, 1, 0}, down-facing use {0, -1, 0}.",
              "", "```cpp"] + cpp_hardpoints(hp_rows) + ["```", "",
              "## Preview\n"]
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
    hp_rows, hp_scale = engine_hardpoints(lo, hi)
    report(parts_count, misses, module_stats, info, lo, hi, glb_info,
           hp_rows, hp_scale)
    render_previews()
    size = hi - lo
    print("final meshes=%d verts=%d tris=%d materials=%s" % (
        info["meshes"], info["verts"], info["tris"], ",".join(info["materials"])))
    print("bbox=%.2f x %.2f x %.2f" % (size.x, size.y, size.z))
    print("glb bytes=%d sha256=%s" % (glb_info["bytes"], glb_info["sha256"]))
    print("glb nodes=%s materials=%s" % (",".join(glb_info["nodes"]),
                                         ",".join(glb_info["materials"])))
    print("coplanar=%d glb=%s" % (len(misses), GLB))
    print("hardpoints (engine hull-local, scale=%.5f):" % hp_scale)
    for i, name, local, facing, size_class, r_out, bc in hp_rows:
        print("  %d: %-20s (%.3f, %.3f, %.3f) facing %s %s r=%.2f" % (
            i, name, local[0], local[1], local[2],
            "up" if facing > 0 else "down", size_class, r_out))
    print("cpp hardpoints:")
    for line in cpp_hardpoints(hp_rows):
        print(line)


main()