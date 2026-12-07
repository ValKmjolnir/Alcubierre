"""Build low-poly industrial Titan blockouts from a JSON spec.

Run on the Windows host:

    blender.exe --background --python tool/gen/build_titan_lowpoly.py

Each variant is authored as data (hull rings + deck + hangars + engines +
aperture), built by the same deterministic path, exported to
build/titan_lowpoly/<id>.glb, and rendered as a 120 px white silhouette set
plus one shaded 3/4 view.  This file does not touch assets/models/titan_py.glb.
"""

import json
import math
import os
import sys

import bpy
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import kit

SPEC = os.path.join(HERE, "titan_lowpoly_specs.json")
OUT = os.path.normpath(os.path.join(HERE, "..", "..", "build", "titan_lowpoly"))

PALETTE = {
    "hull": (0.38, 0.39, 0.38),
    "plate": (0.72, 0.72, 0.66),
    "olive": (0.40, 0.44, 0.30),
    "rust": (0.55, 0.34, 0.18),
    "dark": (0.06, 0.065, 0.07),
    "glow": (1.00, 0.55, 0.18),
}


def _low6(half_w, top, bottom):
    """Six-point hull: flat deck, folded shoulder, vertical side, flat belly."""
    return [
        (half_w, -bottom),
        (half_w, top - 6.0),
        (half_w * 0.55, top),
        (-half_w * 0.55, top),
        (-half_w, top - 6.0),
        (-half_w, -bottom),
    ]


def _beveled(half_w, top, bottom):
    """Ten-point chamfered hull: sloped shoulder, chine and keel, no flat walls."""
    return [
        (half_w * 0.55, -bottom),
        (half_w * 0.85, -bottom * 0.55),
        (half_w, -bottom * 0.05),
        (half_w * 0.88, top - 8.0),
        (half_w * 0.55, top),
        (-half_w * 0.55, top),
        (-half_w * 0.88, top - 8.0),
        (-half_w, -bottom * 0.05),
        (-half_w * 0.85, -bottom * 0.55),
        (-half_w * 0.55, -bottom),
    ]


def _profile(variant):
    kind = variant.get("section")
    if kind == "low6":
        return _low6
    if kind == "beveled":
        return _beveled
    return kit.section_spar


def _hull_at(rings, y):
    for i in range(len(rings) - 1):
        y0, hw0, top0, bot0 = rings[i]
        y1, hw1, top1, bot1 = rings[i + 1]
        if y1 <= y <= y0:
            t = (y - y1) / (y0 - y1)
            return (hw1 + (hw0 - hw1) * t,
                    top1 + (top0 - top1) * t,
                    bot1 + (bot0 - bot1) * t)
    return rings[0][1], rings[0][2], rings[0][3]


def _hw_at(rings, y):
    return _hull_at(rings, y)[0]


def _materials():
    mats = {}
    for name, rgb in PALETTE.items():
        mat = kit.material(name, rgb, roughness=0.68)
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        mats[name] = mat
    return mats


def build_variant(variant, mats):
    profile = _profile(variant)
    rings = [(y, profile(hw, top, bottom))
             for y, hw, top, bottom in variant["rings"]]
    kit.add_mesh("hull", *kit.loft(rings), mats["hull"], bevel=1.0)

    deck = variant.get("deck")
    if deck:
        kit.add_mesh("deck",
                     *kit.pod(deck["x"], deck["z"], deck["y0"], deck["y1"],
                              deck["half_w"], deck["top"], deck["bottom"],
                              0.9, profile=profile),
                     mats[deck.get("material", "olive")], bevel=0.6)

    for i, hangar in enumerate(variant.get("hangars", [])):
        yc = (hangar["y0"] + hangar["y1"]) * 0.5
        hw = _hw_at(variant["rings"], yc)
        zc = (hangar["z0"] + hangar["z1"]) * 0.5
        zh = (hangar["z1"] - hangar["z0"]) * 0.5
        side = hangar["side"]
        kit.add_mesh("hangar_%d_frame" % i,
                     *kit.pod(side * (hw - 0.5), zc,
                              hangar["y0"] - 4.0, hangar["y1"] + 4.0,
                              1.5, zh + 3.0, zh + 3.0, 0.98,
                              profile=profile),
                     mats["plate"], bevel=0.3)
        kit.add_mesh("hangar_%d_door" % i,
                     *kit.pod(side * (hw + 1.0), zc,
                              hangar["y0"], hangar["y1"],
                              1.0, zh, zh, 0.99,
                              profile=profile),
                     mats["dark"])
        kit.add_mesh("hangar_%d_light" % i,
                     *kit.pod(side * (hw + 2.0), hangar["z0"] + 1.5,
                              hangar["y0"], hangar["y1"],
                              0.5, 1.0, 1.0, 0.99,
                              profile=kit.section_spar),
                     mats["glow"])

    for side in (-1.0, 1.0):
        tag = "r" if side > 0 else "l"
        for k, y in enumerate((180, 60, -80, -220)):
            hw = _hw_at(variant["rings"], y)
            kit.add_mesh("window_frame_%s_%d" % (tag, k),
                         *kit.pod(side * (hw + 0.4), 6.0,
                                  y - 18.0, y + 18.0,
                                  1.0, 4.5, 4.5, 0.95,
                                  profile=profile),
                         mats["dark"], bevel=0.0)
            kit.add_mesh("window_%s_%d" % (tag, k),
                         *kit.pod(side * (hw + 1.4), 6.0,
                                  y - 15.0, y + 15.0,
                                  0.6, 3.0, 3.0, 0.9,
                                  profile=profile),
                         mats["glow"], bevel=0.0)

    for i, f in enumerate(variant.get("features", [])):
        yc = (f["y0"] + f["y1"]) * 0.5
        hw, top, bot = _hull_at(variant["rings"], yc)
        anchor = f.get("anchor", "top")
        if anchor == "top":
            x = f.get("x", 0.0)
            z = top + f.get("z_offset", -1.0)
        elif anchor == "bottom":
            x = f.get("x", 0.0)
            z = -bot + f.get("z_offset", 1.0)
        elif anchor == "center":
            x = f.get("x", 0.0)
            z = f.get("z", 0.0)
        else:
            x = f["side"] * (hw + f.get("offset", 0.0))
            z = f.get("z", 0.0)
        kit.add_mesh(f.get("name", "feature_%d" % i),
                     *kit.pod(x, z, f["y0"], f["y1"],
                              f["half_w"], f["top"], f["bottom"],
                              f.get("end_scale", 0.55),
                              profile=profile),
                     mats[f.get("material", "plate")], bevel=0.4)

    for i, engine in enumerate(variant.get("engines", [])):
        kit.add_mesh("engine_%d" % i,
                     *kit.bell(engine["x"], engine["z"],
                               engine["y0"], engine["y1"],
                               engine["r0"], engine["r1"]),
                     mats["dark"])
        kit.add_mesh("engine_%d_lip" % i,
                     *kit.annulus(engine["x"], engine["z"],
                                  engine["y1"] - 3.0, engine["y1"] + 3.0,
                                  engine["r1"] + 2.0, engine["r1"] + 0.4),
                     mats["rust"])
        kit.add_mesh("engine_%d_glow" % i,
                     *kit.bell(engine["x"], engine["z"],
                               engine["y1"] + 2.0, engine["y1"] - 1.0,
                               engine["r1"] * 0.62, engine["r1"] * 0.62),
                     mats["glow"])

    aperture = variant.get("aperture")
    if aperture:
        y = aperture["y"]
        kit.add_mesh("aperture_ring",
                     *kit.annulus(0.0, aperture["z"], y - 8.0, y,
                                  aperture["r_out"], aperture["r_in"]),
                     mats["rust"])
        kit.add_mesh("aperture_core",
                     *kit.bell(0.0, aperture["z"], y - 9.0, y - 1.0,
                               aperture["r_in"], aperture["r_in"] * 0.7),
                     mats["glow"])


def _bounds():
    lo = [1e30, 1e30, 1e30]
    hi = [-1e30, -1e30, -1e30]
    for obj in bpy.data.objects:
        if obj.type != "MESH":
            continue
        for v in obj.data.vertices:
            for i in range(3):
                lo[i] = min(lo[i], v.co[i])
                hi[i] = max(hi[i], v.co[i])
    return lo, hi


def _camera(scene):
    data = bpy.data.cameras.new("study_cam")
    data.clip_start = 1.0
    data.clip_end = 20000.0
    cam = bpy.data.objects.new("study_cam", data)
    bpy.context.collection.objects.link(cam)
    scene.camera = cam
    return cam


def _render_silhouettes(scene, cam, variant_id, lo, hi):
    width = hi[0] - lo[0]
    length = hi[1] - lo[1]
    height = hi[2] - lo[2]
    center_z = (lo[2] + hi[2]) * 0.5
    target = Vector((0.0, 0.0, center_z))
    cam_data = cam.data

    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "FLAT"
    scene.display.shading.color_type = "SINGLE"
    scene.display.shading.single_color = (1.0, 1.0, 1.0)
    scene.display.shading.show_shadows = False
    scene.display.shading.show_cavity = False
    scene.display.shading.background_type = "VIEWPORT"
    scene.display.shading.background_color = (0.0, 0.0, 0.0)
    scene.display.render_aa = "8"
    scene.render.image_settings.file_format = "PNG"
    scene.render.film_transparent = False

    views = [
        ("side", (1400.0, 0.0, center_z), length, length,
         360, max(1, int(round(360.0 * height / length)))),
        ("top", (0.0, 0.0, 1400.0), length, width,
         max(1, int(round(360.0 * width / length))), 360),
        ("front", (0.0, 1400.0, center_z), max(width, height), width,
         360, max(1, int(round(360.0 * height / max(width, height))))),
    ]
    for name, eye, ortho, _extent, res_x, res_y in views:
        cam.location = Vector(eye)
        if name == "top":
            cam.rotation_euler = (0.0, 0.0, 0.0)
        else:
            cam.rotation_euler = (
                target - cam.location).to_track_quat("-Z", "Y").to_euler()
        cam_data.type = "ORTHO"
        cam_data.ortho_scale = ortho * 1.08
        scene.render.resolution_x = res_x
        scene.render.resolution_y = res_y
        scene.render.filepath = os.path.join(
            OUT, "%s_silhouette_%s.png" % (variant_id, name))
        bpy.ops.render.render(write_still=True)
        print("rendered", scene.render.filepath)


def _render_shaded(scene, cam, variant_id, lo, hi):
    center_z = (lo[2] + hi[2]) * 0.5
    target = Vector((0.0, 0.0, center_z))
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "SINGLE"
    scene.display.shading.single_color = (0.70, 0.70, 0.66)
    scene.display.shading.show_shadows = True
    scene.display.shading.show_cavity = True
    scene.display.shading.cavity_type = "BOTH"
    scene.display.shading.cavity_ridge_factor = 1.0
    scene.display.shading.cavity_valley_factor = 1.2
    scene.display.shading.background_type = "VIEWPORT"
    scene.display.shading.background_color = (0.035, 0.04, 0.05)
    scene.display.render_aa = "8"
    scene.render.resolution_x = 900
    scene.render.resolution_y = 506
    cam.data.type = "PERSP"
    cam.data.angle = math.radians(36.0)

    views = [
        ("three_quarter", (-1200.0, 1200.0, 800.0)),
        ("stern_quarter", (-1200.0, -1200.0, 800.0)),
        ("bow_quarter", (1200.0, 1200.0, 700.0)),
        ("top_three_quarter", (-700.0, 900.0, 1500.0)),
    ]
    for name, eye in views:
        cam.location = Vector(eye)
        cam.rotation_euler = (
            target - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(
            OUT, "%s_%s.png" % (variant_id, name))
        bpy.ops.render.render(write_still=True)
        print("rendered", scene.render.filepath)

    scene.display.shading.color_type = "MATERIAL"
    cam.location = Vector((-1200.0, 1200.0, 800.0))
    cam.rotation_euler = (
        target - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = os.path.join(OUT, "%s_palette.png" % variant_id)
    bpy.ops.render.render(write_still=True)
    print("rendered", scene.render.filepath)

    cam.location = Vector((-700.0, 900.0, 1500.0))
    cam.rotation_euler = (
        target - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = os.path.join(
        OUT, "%s_palette_top_three_quarter.png" % variant_id)
    bpy.ops.render.render(write_still=True)
    print("rendered", scene.render.filepath)


def build_one(variant):
    kit.reset_scene()
    os.makedirs(OUT, exist_ok=True)
    mats = _materials()
    build_variant(variant, mats)

    lo, hi = _bounds()
    width = hi[0] - lo[0]
    length = hi[1] - lo[1]
    height = hi[2] - lo[2]
    meshes = [o for o in bpy.data.objects if o.type == "MESH"]
    faces = sum(len(o.data.polygons) for o in meshes)
    print("%s %s: %d objects, %d faces, bbox %.0f x %.0f x %.0f"
          % (variant["id"], variant["title"], len(meshes), faces,
             width, length, height))

    kit.export_glb(os.path.join(OUT, "%s.glb" % variant["id"]))

    scene = bpy.context.scene
    cam = _camera(scene)
    _render_silhouettes(scene, cam, variant["id"], lo, hi)
    _render_shaded(scene, cam, variant["id"], lo, hi)


with open(SPEC, "r", encoding="utf-8") as handle:
    data = json.load(handle)

for variant in data["variants"]:
    build_one(variant)
