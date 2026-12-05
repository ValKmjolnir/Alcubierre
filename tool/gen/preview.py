"""Verification previews for the bpy generators.

render() produces three flat orthographic silhouettes at 120 px on the longest
axis plus one in-game framing shot at the engine camera's distance and FOV, and
prints the projected hull size.  The silhouettes are white emission on black so
only the outline is judged; the framing shot uses a simple sun rig, so it is for
shape and scale, not for matching the game's tonemap.

It removes cameras and lights left by an earlier preview, so a generator can
render its own turnaround first and this set afterwards in the same process.
"""

import math
import os

import bpy
from mathutils import Matrix, Vector

THUMB_PX = 120


def _game_to_blender(point):
    return (point[0], -point[2], point[1])


def render(out_dir, prefix, engine_scale=1.0, position=(0.0, 0.0, 0.0),
           yaw_deg=0.0, eye=(8.0, 10.0, 38.0), target=(0.0, 0.0, 0.0),
           fovy_deg=45.0, width=1600, height=800, unit="u"):
    os.makedirs(out_dir, exist_ok=True)
    _clean_preview_objects()

    position = _game_to_blender(position)
    eye = _game_to_blender(eye)
    target = _game_to_blender(target)

    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.film_transparent = False
    scene.view_settings.view_transform = "Standard"

    _place(engine_scale, (0.0, 0.0, 0.0), 0.0)
    size_x, size_y, size_z = _extents()

    scene.world = _world((0.0, 0.0, 0.0))
    bpy.context.view_layer.material_override = _silhouette_material()
    _render_ortho(out_dir, prefix, "side", (500.0, 0.0, 0.0), size_y, size_z)
    _render_ortho(out_dir, prefix, "top", (0.0, 0.0, 500.0), size_x, size_y)
    _render_ortho(out_dir, prefix, "front", (0.0, 500.0, 0.0), size_x, size_z)

    _place(engine_scale, position, yaw_deg)
    bpy.context.view_layer.material_override = None
    scene.world = _world((0.02, 0.025, 0.04))
    _sun("preview_key", 4.0, (1.0, 1.0, 1.0), (55.0, 0.0, -35.0))
    _sun("preview_fill", 1.1, (0.55, 0.65, 0.9), (115.0, 0.0, 150.0))

    scene.render.resolution_x = width
    scene.render.resolution_y = height
    scene.cycles.samples = 24
    scene.cycles.use_denoising = True
    cam = _camera(eye, target, fovy_deg=fovy_deg)

    hull_px = _projected_size(cam, width, height, fovy_deg)
    distance = (Vector(target) - Vector(eye)).length
    tan_half_v = math.tan(math.radians(fovy_deg) * 0.5)
    px_per_unit = height / (2.0 * distance * tan_half_v)
    print("ingame check: %dx%d, fovy %.1f deg, camera->target %.1f %s"
          % (width, height, fovy_deg, distance, unit))
    print("  hull %.0f x %.0f px, 1 %s = %.2f px at the target plane"
          % (hull_px[0], hull_px[1], unit, px_per_unit))

    scene.render.filepath = os.path.join(out_dir, "%s_ingame_check.png" % prefix)
    bpy.ops.render.render(write_still=True)
    print("rendered %s" % scene.render.filepath)


def _clean_preview_objects():
    for obj in list(bpy.data.objects):
        if obj.type in {"CAMERA", "LIGHT"}:
            bpy.data.objects.remove(obj, do_unlink=True)
    bpy.context.view_layer.material_override = None


def _bounds():
    lo = [1e30, 1e30, 1e30]
    hi = [-1e30, -1e30, -1e30]
    for obj in bpy.data.objects:
        if obj.type != "MESH":
            continue
        for v in obj.data.vertices:
            co = (v.co.x, v.co.y, v.co.z)
            for i in range(3):
                lo[i] = min(lo[i], co[i])
                hi[i] = max(hi[i], co[i])
    return lo, hi


def _place(scale, position, yaw_deg):
    lo, hi = _bounds()
    center = Vector(((lo[0] + hi[0]) * 0.5, (lo[1] + hi[1]) * 0.5, (lo[2] + hi[2]) * 0.5))
    rotation = Matrix.Rotation(math.radians(yaw_deg), 4, "Z")
    location = Vector(position) - (rotation @ (center * scale))
    for obj in bpy.data.objects:
        if obj.type != "MESH":
            continue
        obj.rotation_euler = (0.0, 0.0, math.radians(yaw_deg))
        obj.scale = (scale, scale, scale)
        obj.location = location
    bpy.context.view_layer.update()


def _extents():
    lo = [1e30, 1e30, 1e30]
    hi = [-1e30, -1e30, -1e30]
    for obj in bpy.data.objects:
        if obj.type != "MESH":
            continue
        for v in obj.data.vertices:
            p = obj.matrix_world @ v.co
            co = (p.x, p.y, p.z)
            for i in range(3):
                lo[i] = min(lo[i], co[i])
                hi[i] = max(hi[i], co[i])
    return hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]


def _silhouette_material():
    mat = bpy.data.materials.new("silhouette")
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    nodes.clear()
    output = nodes.new("ShaderNodeOutputMaterial")
    emission = nodes.new("ShaderNodeEmission")
    emission.inputs["Color"].default_value = (1.0, 1.0, 1.0, 1.0)
    emission.inputs["Strength"].default_value = 1.0
    mat.node_tree.links.new(emission.outputs["Emission"], output.inputs["Surface"])
    return mat


def _world(rgb):
    world = bpy.data.worlds.new("preview_world")
    world.use_nodes = True
    background = world.node_tree.nodes["Background"]
    background.inputs[0].default_value = (rgb[0], rgb[1], rgb[2], 1.0)
    background.inputs[1].default_value = 1.0
    return world


def _camera(eye, target, ortho_scale=None, fovy_deg=None):
    data = bpy.data.cameras.new("preview_cam")
    data.clip_start = 0.1
    data.clip_end = 5000.0
    if ortho_scale is not None:
        data.type = "ORTHO"
        data.sensor_fit = "AUTO"
        data.ortho_scale = ortho_scale
    else:
        data.type = "PERSP"
        data.sensor_fit = "VERTICAL"
        data.angle_y = math.radians(fovy_deg)
    cam = bpy.data.objects.new("preview_cam", data)
    bpy.context.collection.objects.link(cam)
    cam.location = eye
    cam.rotation_euler = (Vector(target) - Vector(eye)).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.camera = cam
    bpy.context.view_layer.update()
    return cam


def _sun(name, energy, color, euler_deg):
    data = bpy.data.lights.new(name, type="SUN")
    data.energy = energy
    data.color = color
    sun = bpy.data.objects.new(name, data)
    sun.rotation_euler = tuple(math.radians(a) for a in euler_deg)
    bpy.context.collection.objects.link(sun)


def _render_ortho(out_dir, prefix, name, eye, extent_h, extent_v):
    longest = max(extent_h, extent_v)
    res_x = max(1, int(round(extent_h / longest * THUMB_PX)))
    res_y = max(1, int(round(extent_v / longest * THUMB_PX)))
    scene = bpy.context.scene
    scene.render.resolution_x = res_x
    scene.render.resolution_y = res_y
    scene.cycles.samples = 4
    scene.cycles.use_denoising = False
    _camera(eye, (0.0, 0.0, 0.0), ortho_scale=longest * 1.08)
    path = os.path.join(out_dir, "%s_silhouette_%s.png" % (prefix, name))
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print("rendered %s (%dx%d)" % (path, res_x, res_y))


def _projected_size(camera, width, height, fovy_deg):
    tan_v = math.tan(math.radians(fovy_deg) * 0.5)
    tan_h = tan_v * (float(width) / float(height))
    inverse = camera.matrix_world.inverted()
    lo_x = lo_y = 1e30
    hi_x = hi_y = -1e30
    for obj in bpy.data.objects:
        if obj.type != "MESH":
            continue
        for v in obj.data.vertices:
            p = inverse @ (obj.matrix_world @ v.co)
            depth = -p.z
            if depth <= 1e-4:
                continue
            x = p.x / depth / tan_h
            y = p.y / depth / tan_v
            lo_x = min(lo_x, x)
            hi_x = max(hi_x, x)
            lo_y = min(lo_y, y)
            hi_y = max(hi_y, y)
    return (hi_x - lo_x) * 0.5 * width, (hi_y - lo_y) * 0.5 * height
