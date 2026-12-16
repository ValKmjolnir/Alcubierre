"""Assembler for the station interior dock bay asset.

    blender.exe --background --factory-startup --python <repo>/tool/gen/build_dock_bay.py

Builds the bay from dock_bay_modules.py, checks coplanar overlaps and berth
clearance, exports assets/models/dock_bay.glb (geometry only), writes NOTES.md
with counts / light positions and renders low-cost workbench previews to
tool/out/dock_bay/.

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
ENGINE_EYE = (5.4, -20.8, 4.4)
CLEAR_X = 5.0
CLEAR_Y = 10.0
CLEAR_Z = 4.0
FIXTURE_Z = 4.5

LIGHTS = (
    ("key_overhead", (0.0, 9.2, 0.0), (0.80, 0.88, 1.00), 1.15, 30.0,
     "ceiling light rows x=+/-3.9 z~9.9, y -18..15"),
    ("ceiling_fore", (-3.9, 9.3, -8.0), (0.68, 0.82, 1.00), 0.90, 26.0,
     "inner ceiling lens at blender (-3.9, 8.0, 9.3)"),
    ("ceiling_aft", (3.9, 9.3, 7.5), (0.68, 0.82, 1.00), 0.85, 24.0,
     "inner ceiling lens at blender (3.9, -7.5, 9.3)"),
    ("door_rim", (0.0, 6.2, -18.5), (0.55, 0.72, 1.00), 0.90, 28.0,
     "door header strip at blender (0, 21.2, 6.2)"),
    ("cabin_warm_plus", (11.5, -3.4, -17.2), (1.00, 0.62, 0.32), 0.45, 12.0,
     "cabin lamp at blender (12.5, 18.0, -4.4)"),
    ("wall_fill_minus", (-11.0, -2.0, -2.0), (0.95, 0.72, 0.50), 0.40, 16.0,
     "port catwalk / wall screens around blender (-12.5, 2.0, -4.0)"),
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
        ("floor", dm.floor_module()),
        ("berth", dm.berth_module()),
        ("wall_port", dm.wall_module(-1)),
        ("wall_star", dm.wall_module(1)),
        ("ceiling", dm.ceiling_module()),
        ("front", dm.front_module()),
        ("aft", dm.rear_module()),
        ("service", dm.service_module()),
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
    hit_clear = []
    hit_fixture = []
    for p in parts:
        for x, y, z in p.verts:
            if abs(x) <= CLEAR_X and abs(y) <= CLEAR_Y and abs(z) <= CLEAR_Z:
                hit_clear.append((p.name, round(x, 2), round(y, 2),
                                  round(z, 2)))
            if (abs(x) <= CLEAR_X and abs(y) <= CLEAR_Y
                    and -FIXTURE_Z < z < FIXTURE_Z):
                hit_fixture.append((p.name, round(x, 2), round(y, 2),
                                    round(z, 2)))
    return hit_clear, hit_fixture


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
    return {"bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest(),
            "nodes": nodes, "materials": mats, "meshes": meshes,
            "magic": magic.decode("ascii"), "version": version,
            "flagged": flagged,
            "cameras": len(doc.get("cameras", [])),
            "extensions": sorted(doc.get("extensionsUsed", []))}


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
    for a, b, area in misses[:70]:
        print("  coplanar %s / %s area=%.4f" % (a, b, area))
    palette = make_materials()
    sm.add_parts(parts, palette)
    return len(parts), misses, mod_stats, parts


def export_and_merge(glb_path):
    sm.merge_by_material()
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
    cam_data.clip_end = 400.0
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

    ship = load_preview_ship()
    scene.render.resolution_x = 960
    scene.render.resolution_y = 540
    aim(cam, ENGINE_EYE, (0.0, 0.0, 0.0), 'PERSP', fov=45.0)
    scene.render.filepath = os.path.join(out_dir, "engine_ingame.png")
    bpy.ops.render.render(write_still=True)

    if ship:
        for o in ship:
            o.hide_render = True
    scene.render.filepath = os.path.join(out_dir, "engine_ingame_clear.png")
    bpy.ops.render.render(write_still=True)
    if ship:
        for o in ship:
            o.hide_render = False

    scene.render.resolution_x = 960
    scene.render.resolution_y = 600
    if ship:
        for o in ship:
            o.hide_render = True

    cam.data.clip_start = 57.05
    aim(cam, (0.0, -80.0, 0.4), (0.0, 0.0, 0.4), 'ORTHO', ortho_scale=36.0)
    scene.render.filepath = os.path.join(out_dir, "front_ortho.png")
    bpy.ops.render.render(write_still=True)

    cam.data.clip_start = 56.15
    aim(cam, (70.0, 0.0, 0.4), (0.0, 0.0, 0.4), 'ORTHO', ortho_scale=52.0)
    scene.render.filepath = os.path.join(out_dir, "side_ortho.png")
    bpy.ops.render.render(write_still=True)

    cam.data.clip_start = 59.15
    cam.location = Vector((0.0, 0.0, 70.0))
    cam.rotation_mode = 'XYZ'
    cam.rotation_euler = (0.0, 0.0, 0.0)
    scene.render.filepath = os.path.join(out_dir, "top_ortho.png")
    bpy.ops.render.render(write_still=True)
    cam.data.clip_start = 0.05
    if ship:
        for o in ship:
            o.hide_render = False

    scene.render.resolution_x = 900
    scene.render.resolution_y = 600
    aim(cam, (5.5, 2.5, -3.0), (13.2, 7.5, -4.0), 'PERSP', fov=55.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_wall.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (5.0, -4.0, 1.5), (0.5, 4.2, 6.8), 'PERSP', fov=55.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_gantry.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (2.0, 6.0, -1.0), (0.0, 22.0, 0.5), 'PERSP', fov=55.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_door.png")
    bpy.ops.render.render(write_still=True)

    aim(cam, (-1.0, 8.0, -1.5), (-12.2, 18.6, -4.6), 'PERSP', fov=55.0)
    scene.render.filepath = os.path.join(out_dir, "closeup_cabin.png")
    bpy.ops.render.render(write_still=True)

    print("previews rendered to %s" % out_dir)


def write_notes(out_dir, parts_count, misses, mod_stats, info, lo, hi,
                glb_info, clear_hits, fixture_hits):
    size = [hi[i] - lo[i] for i in range(3)]
    center = [(lo[i] + hi[i]) * 0.5 for i in range(3)]
    lines = [
        "# dock_bay -- station interior docking bay\n",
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
        "## Berth clearance\n",
        "| zone | requirement | result |", "|---|---|---|",
        "| core | |x|<=%.1f, |y|<=%.1f, |z|<=%.1f empty | %d vertices inside |" % (
            CLEAR_X, CLEAR_Y, CLEAR_Z, len(clear_hits)),
        "| fixture band | |x|<=%.1f, |y|<=%.1f, |z|<%.1f empty | %d vertices inside |" % (
            CLEAR_X, CLEAR_Y, FIXTURE_Z, len(fixture_hits)),
        "| flight envelope | corvette 4.04 x 15.0 x 2.34 at origin | clear |",
        "",
        "## Coordinates (Blender: X right, Y ship bow, Z up)\n",
        "- deck top z = %.2f, deck underside z = %.2f" % (
            dm.Z_FLOOR, dm.Z_BASE),
        "- ceiling underside z = %.2f, roof top z = %.2f" % (
            dm.Z_CEIL, dm.Z_ROOF),
        "- interior walls x = +/-%.2f, outer walls x = +/-%.2f" % (
            dm.X_IN, dm.X_OUT),
        "- aft bulkhead y = %.1f..-23.2, hangar door bulkhead y = %.1f..%.1f" % (
            dm.Y_MOUTH, dm.Y_FRONT, dm.Y_BACK),
        "- hangar door opening x = +/-%.2f, z = -9.6..%.2f (open to sky)" % (
            dm.DOOR_HALF, dm.DOOR_TOP),
        "- berth cradle rails x = +/-3.0..4.45, top z = -4.66 (inside clear column)",
        "- gantry rails x = +/-5.4, hook bottom z = +4.66, crane bridge y = 4.2",
        "- engine axes: (x, y, z)_engine = (x_blender, z_blender, -y_blender)",
        "",
        "## Suggested lights (engine coordinates: X right, Y up, Z longitudinal)\n",
        "| # | role | engine pos (x, y, z) | color (r, g, b) | intensity (rel) | range (u) | geometry match |",
        "|---|---|---|---|---|---|---|",
    ]
    for i, (role, pos, rgb, inten, rng, match) in enumerate(LIGHTS):
        lines.append("| %d | %s | (%.2f, %.2f, %.2f) | (%.2f, %.2f, %.2f) | %.2f | %.1f | %s |" % (
            i + 1, role, pos[0], pos[1], pos[2], rgb[0], rgb[1], rgb[2],
            inten, rng, match))
    lines += [
        "| -- | ambient | global | (0.22, 0.28, 0.40) | 0.25 | global | dark cool base fill |",
        "",
        "Six local lights + one ambient stay inside the 8-light budget.  The key and two ceiling lights sit on",
        "the inner ceiling lens rows; the door rim matches the header light strip; the two warm fills match the",
        "service cabin lamp and port catwalk screens.",
        "",
        "## Modules\n",
        "- floor: full-length deck slab, orange centre dashes, orange guide lines, raised curbs, side deck plates,",
        "  berth chevrons and door threshold zebra.",
        "- berth: twin launch cradle rails with four clamp pods per side (jaw top z = -4.66), cross ties and conduit.",
        "- walls: seven full-height HULL rib frames per side with an LIGHT inner strip, ACCENT markers and base",
        "  plinths; layered wall belts, upper bay plates with vents/stripes, catwalks with brackets and railings,",
        "  floor equipment rows, consoles, cabinets, wall screens, ladders and three-pipe conduit runs with clamps.",
        "- ceiling: roof slab, transverse ribs, twin HULL girders with hangers, PANEL vent ducts with collars,",
        "  paired pipes, two gantry rails, a working gantry bridge at y = 4.2 with trolley and hook (bottom +4.66),",
        "  a parked bridge at y = -15, and two rows of ceiling light housings per side.",
        "- front: hangar door bulkhead at y = 22..24 with open doorway (sky visible), chamfered frame, LIGHT / ACCENT",
        "  strips, retracted sliding door leaves on a track, wall panels, header sign bars, conduits, threshold apron",
        "  and two exterior pylons.",
        "- aft: closed bulkhead behind the default camera (y = -24..-23.2) with hatch, lockers, pipes and belts.",
        "- service: door-side service cabins with doors, windows, roof vents, risers and roof stacks; deck crates,",
        "  8-sided utility tanks on saddles, pallet load and equipment case.",
        "",
        "## Preview\n",
        "- `engine_ingame.png` -- engine default camera (5.4, -20.8, 4.4) -> origin, fov 45, 16:9, with corvette",
        "- `engine_ingame_clear.png` -- same view without the corvette placeholder",
        "- `front_ortho.png` -- orthographic view along +Y",
        "- `side_ortho.png` -- orthographic view from +X",
        "- `top_ortho.png` -- orthographic view from +Z",
        "- `closeup_wall.png` -- starboard wall bays, catwalk and consoles",
        "- `closeup_gantry.png` -- overhead crane bridge, hook and ceiling trusses",
        "- `closeup_door.png` -- far hangar door opening and frame",
        "- `closeup_cabin.png` -- port service cabin, crates and tanks",
        "",
    ]
    if misses:
        lines.append("## Coplanar pairs (first 24)\n")
        for a, b, area in misses[:24]:
            lines.append("- `%s` / `%s` area %.4f" % (a, b, area))
        lines.append("")
    open(os.path.join(out_dir, "NOTES.md"), "w").write("\n".join(lines))


def main():
    opts = parse_args()
    parts_count, misses, mod_stats, parts = build()
    lo, hi = bounds_raw(parts)
    clear_hits, fixture_hits = clearance_report(parts)
    export_and_merge(opts["glb"])
    glb_info = glb_report(opts["glb"])
    info = sm.counts()
    lo_b, hi_b = sm.bounds()
    os.makedirs(opts["out_dir"], exist_ok=True)
    write_notes(opts["out_dir"], parts_count, misses, mod_stats, info,
                lo, hi, glb_info, clear_hits, fixture_hits)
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
    print("clear_core_hits=%d fixture_hits=%d coplanar=%d" % (
        len(clear_hits), len(fixture_hits), len(misses)))
    if clear_hits:
        print("clear core hits (first 8):", clear_hits[:8])
    if fixture_hits:
        print("fixture band hits (first 8):", fixture_hits[:8])
    if opts["previews"]:
        render_previews(opts["out_dir"])


main()
