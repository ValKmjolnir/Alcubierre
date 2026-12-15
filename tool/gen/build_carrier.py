"""Carrier builder: 2000 m bastion flight-deck carrier with six stern bells.

    blender.exe --background --factory-startup --python <repo>/tool/gen/build_carrier.py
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

import carrier_modules as cm
import kit
import station_modules_v2 as sm

OUT_DIR = os.path.normpath(os.path.join(HERE, "..", "out", "carrier_ref", "v2"))
GLB = os.path.normpath(os.path.join(
    HERE, "..", "..", "assets", "models", "carrier.glb"))
VIEWS = ("iso", "front", "side", "top")
ENGINE_LENGTH = 200.0


def build():
    kit.reset_scene()
    modules = cm.all_modules()
    parts = []
    module_stats = []
    for name, module_parts in modules:
        tris = sum(max(0, len(face) - 2)
                   for part in module_parts for face in part.faces)
        module_stats.append((name, len(module_parts), tris))
        print("module %-10s parts=%-3d raw_tris=%d" % (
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
    for a, b, area in misses[:20]:
        print("  coplanar %s / %s area=%.4f" % (a, b, area))

    palette = cm.make_materials()
    for key, mat in palette.items():
        rgb = cm.CARRIER_PALETTE[key][0]
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        mat.roughness = cm.CARRIER_PALETTE[key][1]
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
        cam.rotation_quaternion = (
            center - cam.location).normalized().to_track_quat('-Z', 'Y')
        cam_data.ortho_scale = spans[name]
        scene.render.filepath = os.path.join(OUT_DIR, name + ".png")
        bpy.ops.render.render(write_still=True)

    cam_data.type = 'PERSP'
    cam_data.angle_y = math.radians(40.0)
    d = Vector((0.55, 1.00, 0.34)).normalized()
    cam.location = center + d * maxdim * 1.55
    cam.rotation_quaternion = (
        center - cam.location).normalized().to_track_quat('-Z', 'Y')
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
    cam.rotation_quaternion = (
        center - cam.location).normalized().to_track_quat('-Z', 'Y')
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
    lo = [1e30, 1e30, 1e30]
    hi = [-1e30, -1e30, -1e30]
    for mesh in doc.get("meshes", []):
        for prim in mesh.get("primitives", []):
            acc = doc["accessors"][prim["attributes"]["POSITION"]]
            for i in range(3):
                lo[i] = min(lo[i], acc["min"][i])
                hi[i] = max(hi[i], acc["max"][i])
    return {"bytes": len(raw), "sha256": sha, "nodes": names,
            "materials": mats, "magic": magic.decode("ascii"),
            "version": version, "gltf_min": tuple(lo),
            "gltf_max": tuple(hi)}


def engine_hardpoints(gltf_min, gltf_max):
    """Convert Blender-frame socket centers to engine hull-local coordinates."""
    size = [gltf_max[i] - gltf_min[i] for i in range(3)]
    center_g = [(gltf_min[i] + gltf_max[i]) * 0.5 for i in range(3)]
    scale = ENGINE_LENGTH / max(size)
    rows = []
    for i, (name, x, y, facing, cls) in enumerate(cm.SOCKETS):
        zs = cm.socket_surface(x, y, facing, cls)
        pg = (x, zs, -y)
        local = ((pg[0] - center_g[0]) * scale,
                 (pg[1] - center_g[1]) * scale,
                 (pg[2] - center_g[2]) * scale)
        rows.append((i, name, local, facing, cls, (x, y, zs)))
    return rows, scale, center_g, size


def cpp_hardpoints(rows):
    lines = []
    for i, name, local, facing, cls, _ in rows:
        dir_name = "kUp" if facing > 0 else "kDown"
        ang = "180.0f, -10.0f, 80.0f" if facing > 0 else "180.0f, 0.0f, 70.0f"
        lines.append("                { { %.2ff, %.2ff, %.2ff }, kForward, %s, "
                     "weapon_size::%s, %s }," % (
                         local[0], local[1], local[2], dir_name, cls, ang))
    return lines


def report(parts_count, misses, module_stats, info, lo, hi, glb_info,
           hp_rows, hp_scale, center_g, size_g):
    size = hi - lo
    lines = [
        "# carrier_v2 -- 2000 m bastion flight-deck carrier / six stern bells\n",
        "## Build\n", "```bash",
        "/mnt/d/software/Blender/blender.exe --background --factory-startup \\",
        "  --python 'D:\\code\\Alcubierre\\tool\\gen\\build_carrier.py'",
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
        "| bbox (X x Y x Z) | %.2f x %.2f x %.2f |" % (size.x, size.y, size.z),
        "| bbox min / max | (%.2f, %.2f, %.2f) / (%.2f, %.2f, %.2f) |" % (
            lo.x, lo.y, lo.z, hi.x, hi.y, hi.z),
        "| glTF bbox size (x, y, z) | %.2f x %.2f x %.2f |" % (
            size_g[0], size_g[1], size_g[2]),
        "| glTF bbox centre / scale | (%.3f, %.3f, %.3f) / %.6f |" % (
            center_g[0], center_g[1], center_g[2], hp_scale),
        "| coplanar pairs | %d |" % len(misses),
        "| glb | `assets/models/carrier.glb` (%d bytes) |" % glb_info["bytes"],
        "| glb sha256 | `%s` |" % glb_info["sha256"],
        "| glb nodes | %s |" % ", ".join(glb_info["nodes"]),
        "| glb materials | %s |" % ", ".join(glb_info["materials"]),
        "| glb magic / version | %s / %d |" % (
            glb_info["magic"], glb_info["version"]),
        "",
        "## Modules\n",
        "- hull: slender twelve-station faceted wedge core (bow +985, stern -900, flat belly), three stacked eight-point deck tiers: flight deck to z 88 (bow +965, stern -855, half-width 162), gallery to z 113 (y +640..-660, half-width 106), central hangar cathedral to z 128 (y +460..-590, half-width 68).",
        "- prow: light faceted bow blade to +1000, twin raised prow rails, twin axial antenna rods and an orange prow bar.",
        "- deck: raised light shoulder strakes on the flight deck, orange gallery seam lines and two orange cross seams, dark dorsal block with orange strip, four raised large-socket pads (two fore, two aft) on the flight deck.",
        "- cathedral: orange-browed forward hangar mouth on the cathedral front (dark mouth, light brow, twin light jambs, two orange front bars), long light flank rails with orange seams.",
        "- islands: low stepped twin fortress islands (fore starboard three tiers max z 145, aft port three tiers max z 137.5) with orange visor and flank strip on each and a thin axial sensor blade.",
        "- hangars: both flanks carry a deep hangar sponson with dark mouth, bright top/bottom lips, five vertical light ribs and six bays of paired orange light strips.",
        "- wings: oversized outboard wing pods on four heavy root booms per side with deck gap, raised light wing strakes, outboard hangar pod with dark flank plate, orange strip and light roof tier, plus fore wing pads carrying the wing sockets.",
        "- radiators: low aft wing radiator banks of four stacked alternating light/dark vanes per side on a root housing, tied by an inner light spine with a restrained orange dash on the top vane edge.",
        "- engines: dark stern engine block with light reactor cap and orange strip, six eight-segment octagonal bells in a 2x3 cluster (throat 14, lip 20) with light lips, orange rims and recessed dark plugs.",
        "- ventral: two shallow ventral armor sponsons carrying the large downward sockets.",
        "- sockets: four large up (deck pads), two large down (ventral sponsons), two small up on the gallery roof, two small up on the wing pads and two small down on the belly (no weapons).",
        "",
        "## Hardpoints (engine hull-local, scale %.6f)\n" % hp_scale,
        "Model is authored at 2000 m; model_target_length = 200.0 (scale 0.1).\n"
        "glTF bbox centre = (%.3f, %.3f, %.3f); forward = {0,0,-1} for every socket.\n"
        % (center_g[0], center_g[1], center_g[2]),
        "| # | socket | blender mount (x, y, z) | engine local (x, y, z) | facing | size | socket r_out |",
        "|---|---|---|---|---|---|---|"]
    for i, name, local, facing, cls, bc in hp_rows:
        r_out = cm.SOCKET_SPEC[cls][0]
        lines.append(
            "| %d | %s | (%.2f, %.2f, %.2f) | (%.2f, %.2f, %.2f) | %s | %s | %.1f |"
            % (i, name, bc[0], bc[1], bc[2], local[0], local[1], local[2],
               "up" if facing > 0 else "down", cls, r_out))
    lines += ["", "```cpp"] + cpp_hardpoints(hp_rows) + ["```", "",
              "## Preview\n"]
    for name in VIEWS + ("ingame", "thumb_120"):
        lines.append("- `%s.png`" % name)
    lines.append("")
    if misses:
        lines.append("## Coplanar pairs (first 20)\n")
        for a, b, area in misses[:20]:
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
    hp_rows, hp_scale, center_g, size_g = engine_hardpoints(
        glb_info["gltf_min"], glb_info["gltf_max"])
    report(parts_count, misses, module_stats, info, lo, hi, glb_info,
           hp_rows, hp_scale, center_g, size_g)
    render_previews()
    size = hi - lo
    print("final meshes=%d verts=%d tris=%d materials=%s" % (
        info["meshes"], info["verts"], info["tris"],
        ",".join(info["materials"])))
    print("bbox=%.2f x %.2f x %.2f" % (size.x, size.y, size.z))
    print("glb bytes=%d sha256=%s" % (glb_info["bytes"], glb_info["sha256"]))
    print("glb nodes=%s materials=%s" % (",".join(glb_info["nodes"]),
                                         ",".join(glb_info["materials"])))
    print("coplanar=%d glb=%s" % (len(misses), GLB))
    print("glTF bbox min=%s max=%s" % (glb_info["gltf_min"],
                                       glb_info["gltf_max"]))
    print("hardpoints (engine hull-local, scale=%.6f):" % hp_scale)
    for i, name, local, facing, cls, _ in hp_rows:
        print("  %d %-24s (%.3f, %.3f, %.3f) %s %s" % (
            i, name, local[0], local[1], local[2],
            "up" if facing > 0 else "down", cls))
    print("cpp hardpoints:")
    for line in cpp_hardpoints(hp_rows):
        print(line)


main()
