"""Faceted titan builder: 10 km lean wedge fortress flagship.

Design statement -- colossal, lean, sharply wedge-shaped.  One continuous
faceted core hull carries a low armoured bow crown that hugs the wedge deck,
a broad stepped deck citadel peaking slightly aft of midship, flank bastions
that narrow toward bow and stern, a shallow nearly flat ventral keel, stacked
aft radiator banks and an eight-bell octagonal stern cluster, so the side
silhouette is a slender triangle like a capital cruiser (bow end under half
the peak height) and the plan view is a long tapering wedge while keeping
detail density beyond every escort hull.
Functional story: three centreline pads carry capital sockets, two shallow
ventral sponsons carry large downward sockets, four flank pads carry small
sockets, the flank hangar bands open into dark recessed mouths with bright
lips, ribs and orange light strips, and the radiator comb sheds heat above
the stern bells.  Forbidden: plain cuboids, smooth cylinders or rings,
vertical masts, towers or humps on the spine, whale-belly bulges, modelled
weapon barrels, detached floating hull sections.  Visual events: orange bow
visors, flank seam strips, hangar light strips, citadel slits, radiator
accent rails and eight orange-rimmed octagonal bells.

    blender.exe --background --factory-startup --python <repo>/tool/gen/build_titan.py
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
import titan_modules as tm

OUT_DIR = os.path.normpath(os.path.join(HERE, "..", "out", "titan_ref", "v5"))
GLB = os.path.normpath(os.path.join(HERE, "..", "..", "assets", "models",
                                    "titan.glb"))
VIEWS = ("iso", "front", "side", "top")
ENGINE_LENGTH = 1000.0


def build():
    kit.reset_scene()
    modules = tm.all_modules()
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
    for a, b, area in misses[:24]:
        print("  coplanar %s / %s area=%.4f" % (a, b, area))

    palette = tm.make_materials()
    for key, mat in palette.items():
        rgb = tm.TITAN_PALETTE[key][0]
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        mat.roughness = tm.TITAN_PALETTE[key][1]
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
    """Convert Blender-frame mount points to engine hull-local coordinates."""
    size = [gltf_max[i] - gltf_min[i] for i in range(3)]
    center_g = [(gltf_min[i] + gltf_max[i]) * 0.5 for i in range(3)]
    scale = ENGINE_LENGTH / max(size)
    rows = []
    for i, (x, y, z, up, cls) in enumerate(tm.MOUNTS):
        pg = (x, z, -y)
        local = ((pg[0] - center_g[0]) * scale,
                 (pg[1] - center_g[1]) * scale,
                 (pg[2] - center_g[2]) * scale)
        r_out = tm.SOCKET_SPEC[cls][0]
        rows.append((i, local, up, cls, r_out * scale, (x, y, z)))
    return rows, scale, center_g, size


def cpp_hardpoints(rows):
    lines = []
    for i, local, up, cls, r_out, bc in rows:
        dir_name = "kUp" if up > 0 else "kDown"
        if cls == "capital":
            ang = "180.0f, -10.0f, 80.0f"
        elif cls == "small":
            ang = "180.0f, -10.0f, 75.0f"
        else:
            ang = "180.0f, 0.0f, 70.0f"
        lines.append("                { { %.2ff, %.2ff, %.2ff }, kForward, "
                     "%s, weapon_size::%s, %s }," % (
                         local[0], local[1], local[2], dir_name, cls, ang))
    return lines


def report(parts_count, misses, module_stats, info, lo, hi, glb_info,
           hp_rows, hp_scale, center_g, size_g):
    size = hi - lo
    lines = [
        "# titan_v5 -- 10 km sharp wedge fortress flagship / steep bow taper, "
        "shallow keel\n",
        "## Build\n", "```bash",
        "/mnt/d/software/Blender/blender.exe --background --factory-startup \\",
        "  --python 'D:\\code\\Alcubierre\\tool\\gen\\build_titan.py'",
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
        "| glb | `assets/models/titan.glb` (%d bytes) |"
        % glb_info["bytes"],
        "| glb sha256 | `%s` |" % glb_info["sha256"],
        "| glb nodes | %s |" % ", ".join(glb_info["nodes"]),
        "| glb materials | %s |" % ", ".join(glb_info["materials"]),
        "| glb magic / version | %s / %d |" % (
            glb_info["magic"], glb_info["version"]),
        "",
        "## Modules\n",
        "- hull: fifteen-station sharp wedge core hull tapering from bow hw 4 "
        "to mid-aft hw 43 and stern hw 28 (top falls from z 29 at mid-aft to "
        "z 4 at the tip), shallow ventral keel housing and blade to z -33 "
        "(nearly flat belly line), twelve-station steeply tapered flat-top "
        "deck tier descending from top z 36.5 aft of midship to z 7.5 at the "
        "bow, five over-scaled alternating armour belts and two tapered bow "
        "flank armour plates with orange slits per side.",
        "- prow: low narrow armoured bow crown following the wedge hull (top "
        "z 7 at the tip rising to z 19.5 at the tail, far below the mid-aft "
        "peak), narrow saddle ridge to z 19.6, tapered flank cheek armor with "
        "orange slits, two brow plates with orange bars, an orange front "
        "visor on the crown, a second orange visor on the ridge, a shallow "
        "under-ram and two axial bow antenna rods.",
        "- deck: continuous edge strakes following the tapered deck shoulders, "
        "a low fore saddle with orange bar (z 20.4), a low mid deck step with "
        "orange bar (z 26.4), an aft deck hatch with orange strip (z 33.0), "
        "two orange cross seams and two long aft orange seams.",
        "- citadel: sloped four-tier deck citadel peaking aft of midship "
        "(base half-width 39 top z 30.5->43.5, light tier half-width 29 top "
        "z 33.8->44.6, panel tier half-width 20 top z 40.2->45.6, cap "
        "half-width 12 top z 44.8->46.3) with port/starboard shoulder blocks, "
        "orange shoulder and tier slits, flank roof rails with orange bars, "
        "twin orange front visors, a rear step terrace, two flat sensor plates "
        "to z 46.8 and an octagonal roof dish.",
        "- bastions: flank bastion bodies tapered in plan view (outer width "
        "from 40 at the bow shoulder to 67 at mid-aft and 44 at the stern) "
        "with matching wedge-tapered upper armour tiers (top z 21 at the bow "
        "shoulder rising to z 32 at mid-aft), bow and stern armour wedges with "
        "orange slits, dark recessed hangar mouths with bright lips, four "
        "vertical ribs, six orange light strips per side, shoulder orange "
        "seams, tapered outer light strakes with orange accents, low flank "
        "deckhouses (top z 33.6) and tapered belly skirts with orange slits.",
        "- radiators: aft radiator banks per side with a dark root housing, "
        "bright upper housing, four stacked light/panel vanes, three bright "
        "posts, a top clamp bar and an orange accent rail (top z 29.8).",
        "- engines: low flared stern engine block (top z 30.5) with bright "
        "dorsal cap and orange cross bar (top z 31), two low side shoulder "
        "plates, shallow dark belly (bottom z -30.5), eight eight-segment "
        "octagonal bells (throat 9.4, lip 12.2) with orange rims, bright lip "
        "collars, dark plugs and bright cores, plus two axial stern antenna "
        "rods.",
        "- hardpoints: three low centreline capital pads with orange guide "
        "bars following the wedge deck (tops z 16.2 / 23.0 / 39.0), two "
        "shallow ventral large sponsons (bottom z -29.5), four flank small "
        "pads (tops z 33.6 / 33.8) and nine empty double-collar octagonal "
        "sockets with recessed dark caps (no weapons).",
        "",
        "## Hardpoints (engine hull-local, scale %.6f)\n" % hp_scale,
        "Model is authored at 1000 m; model_target_length = 1000.0 "
        "(scale 1.0 means 1 model unit = 1 engine world unit).\n"
        "glTF bbox centre = (%.3f, %.3f, %.3f); forward = {0,0,-1} for "
        "every socket.\n"
        % (center_g[0], center_g[1], center_g[2]),
        "| # | blender mount (x, y, z) | engine local (x, y, z) | "
        "facing | size | socket r_out |",
        "|---|---|---|---|---|---|"]
    for i, local, up, cls, r_out, bc in hp_rows:
        lines.append(
            "| %d | (%.2f, %.2f, %.2f) | (%.3f, %.3f, %.3f) | %s | %s | "
            "%.1f |" % (i, bc[0], bc[1], bc[2], local[0], local[1],
                        local[2], "up" if up > 0 else "down", cls, r_out))
    lines += ["", "```cpp"] + cpp_hardpoints(hp_rows) + ["```", "",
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
    for i, local, up, cls, r_out, _ in hp_rows:
        print("  %d %-8s (%.3f, %.3f, %.3f) %s r=%.1f" % (
            i, cls, local[0], local[1], local[2],
            "up" if up > 0 else "down", r_out))
    print("cpp hardpoints:")
    for line in cpp_hardpoints(hp_rows):
        print(line)


main()
