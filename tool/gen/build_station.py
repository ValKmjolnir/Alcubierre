"""Station builder: habitat-ring hub and heavy bastion side by side on one axis.

The ring hub (station_modules_v4) sits at +X with its docking harbour at +Y;
the bastion (station_modules_v4a) is rotated 180 degrees about Z so its own
harbour faces -Y and sits at -X.  A transverse link platform bridges the two
hulls at the shared mid-axis.

    blender.exe --background --factory-startup --python <repo>/tool/gen/build_station.py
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
import station_modules_v4 as v4
import station_modules_v4a as v4a
import station_modules_v4_link as v4link

OUT_DIR = os.path.normpath(os.path.join(HERE, "..", "out", "station_ref", "v4"))
GLB = os.path.normpath(os.path.join(HERE, "..", "..", "assets", "models", "station.glb"))
VIEWS = ("iso", "front", "side", "top")
EXTRA_VIEWS = ("dock", "iso_port")

MODULE_NOTES = [
    ("core", "command citadel: stepped four-tier tower on the core hull, orange visor/window bands, shoulder blocks, port casemate, flank armour and dorsal spine."),
    ("ring", "16-bay faceted habitat/commercial ring: grooved armour shells, raised panel plates and orange bars on both faces, inner drum/rail, six ring pods on short spokes and four diagonal bracing spokes."),
    ("dock", "bow docking harbour at +Y: 16-sided collar (o.d. 6.1) with a deep recessed dark basin, lit inner ribs, orange guide strips, target-marked back wall, eight collar beacons, eight drum armour blocks, four forward jaws and two long approach rails with channel lamps."),
    ("berth", "starboard lateral docking berth: cantilevered deck with raised pad, orange T guide, control cab, boarding gangway, two C-clamp arms and four corner beacon posts (open berth between the clamps)."),
    ("reactor", "aft reactor engineering block: lofted housing, stepped reactor deck with orange slit, twin side coolant housings and three 12-sided thruster bells with orange glow discs."),
    ("radiator", "port and starboard radiator banks: five framed twin-layer vanes per side on a base beam with an outer tip rail and orange tip strip."),
    ("cargo", "port-aft cargo/fuel cluster: pallet rack, four base containers, two stacked containers, straps and two 12-sided vertical fuel tanks with caps and orange vents."),
    ("sensor", "port forward sensor/comm wing: root fairing, cantilever arm, stepped comm tower with two faceted dishes, tall mast with crossbar, beacons and two antenna rods."),
    ("crane", "starboard mid maintenance crane hung off the ring pod: boom and piston, head block, two hangers and an open cradle with clamp fingers and orange guide strip."),
    ("keel", "ventral keel/support housing: deep keel blade with down-facing hatch and glow, tail block, and two offset support pods with caps and orange slits."),
    ("a_core", "bastion continuous three-loft hull with junction belts, flank armour bays, dorsal plates, vent block and ventral cheeks."),
    ("a_command", "stepped four-tier command citadel with visors, twin shoulder buttresses, aft tower, roof dish and mast."),
    ("a_dock", "bow docking harbour (rotated to -Y): 16-sided collar (o.d. 6.20), deep recessed dark basin, orange bore guide strips, four armour lugs, eight collar beacons, six inward-curling claws and two approach rails with channel lamps."),
    ("a_berth", "secondary side berth (rotated to -X): cantilevered deck and pad, orange T guide, control cab, twin gantry posts with clamp arms and four bollards."),
    ("a_hab", "habitation/commercial decks amidships: stacked galleries, orange window rows, roof atriums, port annex and starboard gallery."),
    ("a_cargo", "cargo/fuel cluster: pallet and skirt, four containers, two stacked racks, orange markers, two octagonal fuel tanks with caps, vents and bands."),
    ("a_reactor", "aft engineering/reactor block: stepped reactor deck, twin side coolant housings, stern plate, three 12-sided thruster bells with orange glow discs, stern pods and dorsal deck."),
    ("a_radiator", "framed radiator banks on both aft flanks: five tapering fins per side on a base beam, outer tip rail and orange strip."),
    ("a_sensor", "sensor/comm tower: buttress base, two tiers, two faceted dishes, tall mast with crossbar, two antenna rods and orange beacon."),
    ("a_wing", "cargo wing: root fairing, swept main wing, leading spar, raised/lower panels, three orange strips, tip pod with mast, hanging cargo pod and crate."),
    ("a_crane", "mid truss crane arm: root fairing, twin chords with six diagonal braces, boom head, jib, cable and hanging V-cradle with orange marker."),
    ("a_keel", "ventral keel/support bay: long keel housing and blade, two support pods, ventral hatch with orange glow and three skid blocks."),
    ("link", "transverse link platform at the shared mid-axis: main deck, armoured walkways, end coupling cuffs, stepped central control hub with dish/masts, underside trusses, conduits and belly pods."),
]

SIDE_OFFSET = 10.0


def parts_bounds(parts):
    lo = [1e30, 1e30, 1e30]
    hi = [-1e30, -1e30, -1e30]
    for part in parts:
        for v in part.verts:
            for i in range(3):
                lo[i] = min(lo[i], v[i])
                hi[i] = max(hi[i], v[i])
    return lo, hi


def moved_parts(parts, prefix="", flip_y=False, offset=(0.0, 0.0, 0.0)):
    out = []
    dx, dy, dz = offset
    for part in parts:
        verts = []
        for x, y, z in part.verts:
            if flip_y:
                x, y = -x, -y
            verts.append((x + dx, y + dy, z + dz))
        out.append(sm.Part(prefix + part.name, (verts, part.faces),
                           part.material, part.bevel))
    return out


def centered_parts(parts, prefix="", flip_y=False):
    base = moved_parts(parts, prefix=prefix, flip_y=flip_y)
    lo, hi = parts_bounds(base)
    center = [(lo[i] + hi[i]) * 0.5 for i in range(3)]
    return moved_parts(base, offset=(-center[0], -center[1], -center[2]))


def build():
    kit.reset_scene()
    hub_parts = []
    bastion_parts = []
    module_stats = []
    for name, module_parts in v4.all_modules():
        tris = sum(max(0, len(face) - 2)
                   for part in module_parts for face in part.faces)
        module_stats.append((name, len(module_parts), tris))
        print("module %-12s parts=%-3d raw_tris=%d" % (name, len(module_parts), tris))
        hub_parts.extend(module_parts)
    for name, module_parts in v4a.all_modules():
        tris = sum(max(0, len(face) - 2)
                   for part in module_parts for face in part.faces)
        module_stats.append(("a_" + name, len(module_parts), tris))
        print("module %-12s parts=%-3d raw_tris=%d" % ("a_" + name, len(module_parts), tris))
        bastion_parts.extend(module_parts)
    link_parts = v4link.link_module()
    link_tris = sum(max(0, len(face) - 2)
                    for part in link_parts for face in part.faces)
    module_stats.append(("link", len(link_parts), link_tris))
    print("module %-12s parts=%-3d raw_tris=%d" % ("link", len(link_parts), link_tris))

    hub = centered_parts(hub_parts)
    bastion = centered_parts(bastion_parts, prefix="a_", flip_y=True)
    parts = (moved_parts(hub, offset=(SIDE_OFFSET, 0.0, 0.0)) +
             moved_parts(bastion, offset=(-SIDE_OFFSET, 0.0, 0.0)) +
             moved_parts(link_parts))
    print("total parts=%d" % len(parts))

    misses = sm.check_coplanar(parts)
    print("coplanar_pairs=%d" % len(misses))
    groups = {}
    for a, b, area in misses:
        key = tuple(sorted((a, b)))
        groups[key] = groups.get(key, 0) + 1
    for (a, b), count in sorted(groups.items(), key=lambda kv: -kv[1])[:30]:
        print("  coplanar_group %-30s / %-30s pairs=%d" % (a, b, count))
    for a, b, area in misses[:16]:
        print("  coplanar %s / %s area=%.4f" % (a, b, area))

    palette = sm.make_materials()
    for key, mat in palette.items():
        rgb = sm.STATION_PALETTE[key][0]
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        mat.roughness = sm.STATION_PALETTE[key][1]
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

    cam_data.type = 'ORTHO'
    d = Vector((-0.60, 0.85, 0.45)).normalized()
    cam.location = center + d * maxdim * 2.6
    cam.rotation_quaternion = (center - cam.location).normalized().to_track_quat('-Z', 'Y')
    cam_data.ortho_scale = maxdim * 1.06
    scene.render.filepath = os.path.join(OUT_DIR, "iso_port.png")
    bpy.ops.render.render(write_still=True)

    dock_center = Vector((SIDE_OFFSET, 12.2, 0.0))
    d = Vector((0.38, 1.00, 0.20)).normalized()
    cam.location = dock_center + d * 30.0
    cam.rotation_quaternion = (dock_center - cam.location).normalized().to_track_quat('-Z', 'Y')
    cam_data.ortho_scale = 10.5
    scene.render.filepath = os.path.join(OUT_DIR, "dock.png")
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
    lines = ["# station_v4 -- twin parallel hulls on one mid-axis with a transverse link platform\n",
             "## Build\n", "```bash",
             "/mnt/d/software/Blender/blender.exe --background --factory-startup \\",
             "  --python 'D:\\code\\Alcubierre\\tool\\gen\\build_station.py'", "```\n",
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
              "| glb | `assets/models/station.glb` (%d bytes) |" % glb_info["bytes"],
              "| glb sha256 | `%s` |" % glb_info["sha256"],
              "| glb nodes | %s |" % ", ".join(glb_info["nodes"]),
              "| glb materials | %s |" % ", ".join(glb_info["materials"]), "",
              "## Modules\n"]
    for name, note in MODULE_NOTES:
        lines.append("- **%s**: %s" % (name, note))
    lines += ["", "## Docking entries\n",
              "- Forward main port (+Y, right hull): 16-sided collar outer radius 3.05 (diameter 6.10), deep recessed dark basin, four diagonal jaws, two guide rails and eight orange collar beacons.",
              "- Aft main port (-Y, left hull rotated 180 degrees): 16-sided collar outer radius 3.10 (diameter 6.20), deep recessed dark basin, six inward-curling claws, two guide rails and eight orange collar beacons.",
              "- Outer side berths (+X on the right hull, -X on the rotated left hull): open pads with orange T guides, clamp arms and corner beacon posts.",
              "- Layout: hull axes parallel to Y at x = +%.1f (hub) and x = -%.1f (bastion), both centred in Y/Z; link platform spans x = -9.8..9.8 through the mid-axis." % (SIDE_OFFSET, SIDE_OFFSET),
              "", "## Preview\n"]
    for name in VIEWS + ("ingame", "thumb_120") + EXTRA_VIEWS:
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
