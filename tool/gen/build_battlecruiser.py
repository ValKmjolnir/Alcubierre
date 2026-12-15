"""Battlecruiser builder: 700 m dagger hull, swept wing pods, seven octagonal bells.

    blender.exe --background --factory-startup --python <repo>/tool/gen/build_battlecruiser.py
"""

import hashlib
import json
import math
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import bpy
from mathutils import Vector

import battlecruiser_modules as bm
import kit
import station_modules_v2 as sm

OUT_DIR = os.path.normpath(os.path.join(HERE, "..", "out", "battlecruiser_ref", "v5"))
GLB = os.path.normpath(os.path.join(
    HERE, "..", "..", "assets", "models", "battlecruiser.glb"))
VIEWS = ("iso", "front", "side", "top")
ENGINE_LENGTH = 70.0


def build():
    kit.reset_scene()
    modules = bm.all_modules()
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
    for a, b, area in misses[:16]:
        print("  coplanar %s / %s area=%.4f" % (a, b, area))

    palette = bm.make_materials()
    for key, mat in palette.items():
        rgb = bm.SHIP_PALETTE[key][0]
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        mat.roughness = bm.SHIP_PALETTE[key][1]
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


def _read_png(path):
    raw = open(path, "rb").read()
    pos = 8
    idat = b""
    w = h = ctype = None
    while pos < len(raw):
        ln, typ = struct.unpack(">I4s", raw[pos:pos + 8])
        data = raw[pos + 8:pos + 8 + ln]
        pos += 12 + ln
        if typ == b"IHDR":
            w, h, _, ctype = struct.unpack(">IIBB", data[:10])
        elif typ == b"IDAT":
            idat += data
        elif typ == b"IEND":
            break
    ch = {2: 3, 6: 4}[ctype]
    dec = zlib.decompress(idat)
    stride = w * ch
    rows = []
    prev = bytearray(stride)
    p = 0
    for _ in range(h):
        ft = dec[p]
        p += 1
        line = bytearray(dec[p:p + stride])
        p += stride
        if ft == 1:
            for i in range(ch, stride):
                line[i] = (line[i] + line[i - ch]) & 255
        elif ft == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 255
        elif ft == 3:
            for i in range(stride):
                a = line[i - ch] if i >= ch else 0
                line[i] = (line[i] + ((a + prev[i]) >> 1)) & 255
        elif ft == 4:
            for i in range(stride):
                a = line[i - ch] if i >= ch else 0
                b = prev[i]
                c = prev[i - ch] if i >= ch else 0
                pa = abs(b - c)
                pb = abs(a - c)
                pc = abs(a + b - 2 * c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[i] = (line[i] + pr) & 255
        rows.append(line)
        prev = line
    return w, h, ch, rows


def _mask_metrics(flags, w, h):
    xs = []
    ys = []
    for y in range(h):
        row = flags[y]
        for x in range(w):
            if row[x]:
                xs.append(x)
                ys.append(y)
    x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
    midy = (y0 + y1) * 0.5
    span = max(1, x1 - x0)
    up = down = 0
    upsum = 0.0
    for y in range(y0, y1 + 1):
        row = flags[y]
        for x in range(x0, x1 + 1):
            if not row[x]:
                continue
            if y < midy:
                up += 1
                upsum += (x - x0) / span
            else:
                down += 1
    return up / float(down), upsum / up, (x0, x1, y0, y1)


def silhouette_metrics(path):
    w, h, ch, rows = _read_png(path)
    bg = rows[2][2 * ch:2 * ch + 3]

    def luma(r, g, b):
        return 0.299 * r + 0.587 * g + 0.114 * b

    bgl = luma(bg[0], bg[1], bg[2])
    full = [[False] * w for _ in range(h)]
    lit = [[False] * w for _ in range(h)]
    for y in range(h):
        row = rows[y]
        for x in range(w):
            r, g, b = row[x * ch], row[x * ch + 1], row[x * ch + 2]
            if ((r - bg[0]) ** 2 + (g - bg[1]) ** 2
                    + (b - bg[2]) ** 2) ** 0.5 > 6.0:
                full[y][x] = True
                if abs(luma(r, g, b) - bgl) > 10.0:
                    lit[y][x] = True
    return {
        "geometric": _mask_metrics(full, w, h),
        "luma": _mask_metrics(lit, w, h),
    }


def append_silhouette_metrics():
    path = os.path.join(OUT_DIR, "side.png")
    metrics = silhouette_metrics(path)
    lines = ["", "## Silhouette (side.png, vertical bbox midline)", "",
             "| mask | upper / lower area ratio | upper area centre x (0 stern, 1 bow) |",
             "|---|---|---|"]
    for name, (ratio, cx, bbox) in metrics.items():
        lines.append("| %s | %.2f | %.3f |" % (name, ratio, cx))
    lines.append("")
    with open(os.path.join(OUT_DIR, "NOTES.md"), "a") as fh:
        fh.write("\n".join(lines))
    print("silhouette: " + " ".join(
        "%s=%.2f/%.3f" % (k, v[0], v[1]) for k, v in metrics.items()))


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
    """Convert Blender-frame socket centers to engine hull-local coordinates."""
    size = hi - lo
    scale = ENGINE_LENGTH / max(size.x, size.y, size.z)
    center_g = ((lo.x + hi.x) * 0.5, (lo.z + hi.z) * 0.5, -(lo.y + hi.y) * 0.5)
    rows = []
    for i, (name, x, y, facing, cls) in enumerate(bm.SOCKETS):
        z_surface = bm.socket_surface(y, facing)
        pg = (x, z_surface, -y)
        local = ((pg[0] - center_g[0]) * scale,
                 (pg[1] - center_g[1]) * scale,
                 (pg[2] - center_g[2]) * scale)
        rows.append((i, name, local, facing, cls, (x, y, z_surface)))
    return rows, scale, center_g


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
           hp_rows, hp_scale, center_g):
    size = hi - lo
    lines = ["# battlecruiser_v5 -- 700 m slim dagger hull / hard straight flat belly / low stepped citadel / swept wing pods / seven bells\n",
             "## Build\n", "```bash",
             "/mnt/d/software/Blender/blender.exe --background --factory-startup \\",
             "  --python 'D:\\code\\Alcubierre\\tool\\gen\\build_battlecruiser.py'",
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
        "| coplanar pairs | %d |" % len(misses),
        "| glb | `assets/models/battlecruiser.glb` (%d bytes) |" % glb_info["bytes"],
        "| glb sha256 | `%s` |" % glb_info["sha256"],
        "| glb nodes | %s |" % ", ".join(glb_info["nodes"]),
        "| glb materials | %s |" % ", ".join(glb_info["materials"]),
        "| glb magic / version | %s / %d |" % (
            glb_info["magic"], glb_info["version"]),
        "",
        "## Modules\n",
        "- hull: thirteen-station slim faceted dagger hull (bow +348, stern -326) on a hard straight flat belly (no keel blade; dead-flat bottom z -26.5 from stern -326 to y +172, then one straight hard chin cut to the bow tip at -2.0 over y +172..+348), one low flush dorsal deck (top +34.8 at y -118, aft deck rib +37.0 at y -235) tapering to the bow; hull top peak +28.5 at y -128, overall height 68.0 m, beam 135.5 m.",
        "- bow: low armoured prow crown with dark top channel, orange visor band across the crown slope, layered light cheek plates with orange flank strips.",
        "- wings: two swept-back outboard wing pods per side with layered light upper and lower armour plates, orange outer bands, mid-pod swept sensor blades, tip pods with orange beacons; beam pulled in to 135.5 m for a crisper plan outline.",
        "- flank: layered light upper flank plates with orange strips between the bow cheeks and the wing roots, plus a lower light flank strake running forward along the belly flank.",
        "- radiators: stern banks of five stacked alternating light/dark vanes per side clamped by a dark root rail, a light outer rail and front/back end rails, with a restrained orange strip along the outer rail.",
        "- citadel: low four-tier stepped command stack flush on the rear-mid deck (hull base y +48..-192, light tier, dark panel tier, light cap; cap top z=39.2) with dark brow, orange visor, side sponsons with orange slits, tier-1 orange slits, a pair of low axial roof sensor blades (top z=40.0), a low octagonal sensor dish (top z=39.8) and two light deck hatches at the citadel nose.",
        "- deck_detail: dark forward centre channel with an orange slit, two light fore hatches, light plates beside the large fore socket, light shoulder armour bays with dark caps and orange slits flanking the citadel, light hatches on the light tier flanks, two light aft hatches by the large aft socket and a dark aft centre channel.",
        "- engines: dark engine cuff with raised light reactor cap and seven eight-segment octagonal bells (one large centre, two mid side, two upper and two lower small bells) with light lips, orange rims and recessed dark plugs.",
        "- seams: two long orange light strips along the dorsal deck top shoulder seams.",
        "- sockets: battery of two large dorsal (fore and aft of the citadel), four medium dorsal forward, two shallow medium ventral (ring lip 1.5 m proud of the flat belly) and four small dorsal empty hardpoint collars (raised octagonal light rings with recessed dark caps).",
        "",
        "## Hardpoints (engine hull-local, scale %.5f)\n" % hp_scale,
        "glTF centre = (%.3f, %.3f, %.3f); forward = {0,0,-1} for every socket\n"
        % (center_g[0], center_g[1], center_g[2]),
        "| # | socket | blender center (x, y, z) | engine local (x, y, z) | facing | size |",
        "|---|---|---|---|---|---|"]
    for i, name, local, facing, cls, bc in hp_rows:
        lines.append("| %d | %s | (%.2f, %.2f, %.2f) | (%.3f, %.3f, %.3f) | %s | %s |" % (
            i, name, bc[0], bc[1], bc[2], local[0], local[1], local[2],
            "up" if facing > 0 else "down", cls))
    lines += ["", "```cpp"] + cpp_hardpoints(hp_rows) + ["```", "",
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
    hp_rows, hp_scale, center_g = engine_hardpoints(lo, hi)
    report(parts_count, misses, module_stats, info, lo, hi, glb_info,
           hp_rows, hp_scale, center_g)
    render_previews()
    append_silhouette_metrics()
    size = hi - lo
    print("final meshes=%d verts=%d tris=%d materials=%s" % (
        info["meshes"], info["verts"], info["tris"], ",".join(info["materials"])))
    print("bbox=%.2f x %.2f x %.2f" % (size.x, size.y, size.z))
    print("glb bytes=%d sha256=%s" % (glb_info["bytes"], glb_info["sha256"]))
    print("glb nodes=%s materials=%s" % (",".join(glb_info["nodes"]),
                                         ",".join(glb_info["materials"])))
    print("coplanar=%d glb=%s" % (len(misses), GLB))
    print("hardpoints (engine hull-local, scale=%.5f):" % hp_scale)
    for i, name, local, facing, cls, _ in hp_rows:
        print("  %d %-20s (%.3f, %.3f, %.3f) %s %s" % (
            i, name, local[0], local[1], local[2],
            "up" if facing > 0 else "down", cls))
    print("cpp hardpoints:")
    for line in cpp_hardpoints(hp_rows):
        print(line)


main()
