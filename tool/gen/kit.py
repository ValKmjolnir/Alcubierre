"""Shared mesh kit for the bpy generators in tool/gen/.

Every generator authors geometry in Blender's own frame -- X right, Y along the
hull, Z up -- and lets the glTF exporter rewrite it to glTF axes.  The functions
here are pure geometry: they take numbers and return (verts, faces), so a build
script only carries its data tables and assembly.

Faces are emitted in a fixed order: side bands in ring order, then the first cap
reversed and the last cap forward.  Keeping that order means a refactor that
moves a primitive into this file does not change the exported .glb.
"""

import math

import bmesh
import bpy


def section(half_w, top, bottom):
    """Twelve-point cross-section in XZ: chamfered top, faceted flank, keeled belly."""
    return [
        (half_w * 0.80, -bottom * 0.55),
        (half_w, -bottom * 0.10),
        (half_w, top * 0.45),
        (half_w * 0.72, top * 0.82),
        (half_w * 0.36, top),
        (-half_w * 0.36, top),
        (-half_w * 0.72, top * 0.82),
        (-half_w, top * 0.45),
        (-half_w, -bottom * 0.10),
        (-half_w * 0.80, -bottom * 0.55),
        (-half_w * 0.42, -bottom),
        (half_w * 0.42, -bottom),
    ]


def section8(half_w, top, bottom):
    """Eight-point cross-section: chamfered top corners, angled underside."""
    return [
        (half_w, -bottom * 0.5),
        (half_w * 0.92, top * 0.55),
        (half_w * 0.50, top),
        (-half_w * 0.50, top),
        (-half_w * 0.92, top * 0.55),
        (-half_w, -bottom * 0.5),
        (-half_w * 0.55, -bottom),
        (half_w * 0.55, -bottom),
    ]


def section_spar(half_w, top, bottom):
    """Eight-point spar: vertical sides, flat top, keeled bottom.

    The default section rounds off under bevel and reads as a tube; claw chords
    need machined faces so the segments stay legible.
    """
    return [
        (half_w, -bottom * 0.25),
        (half_w, top * 0.55),
        (half_w * 0.55, top),
        (-half_w * 0.55, top),
        (-half_w, top * 0.55),
        (-half_w, -bottom * 0.25),
        (-half_w * 0.45, -bottom),
        (half_w * 0.45, -bottom),
    ]


def _loft_faces(ring_count, point_count):
    faces = []
    for r in range(ring_count - 1):
        a = r * point_count
        b = (r + 1) * point_count
        for i in range(point_count):
            j = (i + 1) % point_count
            faces.append((a + i, a + j, b + j, b + i))
    faces.append(tuple(range(point_count - 1, -1, -1)))
    last = (ring_count - 1) * point_count
    faces.append(tuple(range(last, last + point_count)))
    return faces


def loft(rings):
    """rings: [(y, [(x, z), ...]), ...] with equal point counts, closed at both ends."""
    verts = []
    for y, pts in rings:
        verts.extend((x, y, z) for x, z in pts)
    return verts, _loft_faces(len(rings), len(rings[0][1]))


def _pod(cx, cz, y0, y1, half_w, top, bottom, end_scale, pinch, profile):
    rings = []
    for y, s in ((y0, end_scale), (y0 + pinch, 1.0), (y1 - pinch, 1.0), (y1, end_scale)):
        pts = [(cx + x, cz + z) for x, z in profile(half_w * s, top * s, bottom * s)]
        rings.append((y, pts))
    return loft(rings)


def pod(cx, cz, y0, y1, half_w, top, bottom, end_scale=0.55, pinch=0.3,
        profile=section):
    """Tapered volume along Y: full section in the middle, pinched at both ends."""
    return _pod(cx, cz, y0, y1, half_w, top, bottom, end_scale,
                (y1 - y0) * pinch, profile)


def spindle(cx, cz, cy, length, half_w, top, bottom, end_scale=0.45):
    """Tapered pod: full section in the middle, pinched at both ends."""
    y0 = cy - length * 0.5
    y1 = cy + length * 0.5
    return _pod(cx, cz, y0, y1, half_w, top, bottom, end_scale,
                length * 0.28, section8)


def slab(cx, cz, y0, y1, half_w, half_t, end_scale=0.94, pinch=0.06):
    """Near-flat horizontal plate with chamfered rims."""
    return pod(cx, cz, y0, y1, half_w, half_t, half_t, end_scale, pinch)


def disc(cx, cy, z0, z1, radius, segments=16):
    """Cylinder along Z, used for hardpoint sockets."""
    verts = []
    for z in (z0, z1):
        for i in range(segments):
            a = 2.0 * math.pi * i / segments
            verts.append((cx + radius * math.cos(a), cy + radius * math.sin(a), z))
    return verts, _loft_faces(2, segments)


def bell(cx, cz, y0, y1, r0, r1, segments=16):
    """Cylinder or nozzle along Y: radius r0 at the throat, r1 at the lip."""
    verts = []
    for y, r in ((y0, r0), (y1, r1)):
        for i in range(segments):
            a = 2.0 * math.pi * i / segments
            verts.append((cx + r * math.cos(a), y, cz + r * math.sin(a)))
    return verts, _loft_faces(2, segments)


def annulus(cx, cz, y0, y1, r_out, r_in, segments=32):
    """Washer-shaped drum around the Y axis, used for the doomsday aperture ring."""
    loop_defs = ((y0, r_out), (y0, r_in), (y1, r_in), (y1, r_out))
    verts = []
    for y, r in loop_defs:
        for i in range(segments):
            a = 2.0 * math.pi * i / segments
            verts.append((cx + r * math.cos(a), y, cz + r * math.sin(a)))
    faces = []
    for L in range(4):
        a = L * segments
        b = ((L + 1) % 4) * segments
        for i in range(segments):
            j = (i + 1) % segments
            faces.append((a + i, a + j, b + j, b + i))
    return verts, faces


def strut(p0, p1, s0, s1, fn=section):
    """Straight prism between two points; s = (half_w, top, bottom) at each end."""
    side, up = _frame(vec_sub(p1, p0))
    verts = []
    count = 0
    for p, s in ((p0, s0), (p1, s1)):
        pts = fn(s[0], s[1], s[2])
        count = len(pts)
        for u, v in pts:
            verts.append(
                (
                    p[0] + side[0] * u + up[0] * v,
                    p[1] + side[1] * u + up[1] * v,
                    p[2] + side[2] * u + up[2] * v,
                )
            )
    return verts, _loft_faces(2, count)


def beam(points, half_w, top, bottom, scales):
    """Loft a section along an arbitrary polyline: claws, struts, braces."""
    pts = [tuple(p) for p in points]
    count = 12
    verts = []
    for i, p in enumerate(pts):
        if i == 0:
            t = vec_sub(pts[1], pts[0])
        elif i == len(pts) - 1:
            t = vec_sub(pts[-1], pts[-2])
        else:
            t = vec_sub(pts[i + 1], pts[i - 1])
        t = vec_norm(t)
        side = vec_norm(vec_cross((0.0, 0.0, 1.0), t))
        up = vec_norm(vec_cross(t, side))
        s = scales[i]
        for u, v in section(half_w * s, top * s, bottom * s):
            verts.append(
                (
                    p[0] + side[0] * u + up[0] * v,
                    p[1] + side[1] * u + up[1] * v,
                    p[2] + side[2] * u + up[2] * v,
                )
            )
    return verts, _loft_faces(len(pts), count)


def vec_sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def vec_cross(a, b):
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def vec_norm(a):
    n = math.sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]) or 1.0
    return (a[0] / n, a[1] / n, a[2] / n)


def vec_along(p, d, distance):
    return (p[0] + d[0] * distance, p[1] + d[1] * distance, p[2] + d[2] * distance)


def vec_lerp(a, b, t):
    return (a[0] + (b[0] - a[0]) * t,
            a[1] + (b[1] - a[1]) * t,
            a[2] + (b[2] - a[2]) * t)


def section_lerp(a, b, t):
    return (a[0] + (b[0] - a[0]) * t,
            a[1] + (b[1] - a[1]) * t,
            a[2] + (b[2] - a[2]) * t)


def _frame(t):
    t = vec_norm(t)
    side = vec_cross((0.0, 0.0, 1.0), t)
    if math.sqrt(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]) < 1e-5:
        side = (1.0, 0.0, 0.0)
    side = vec_norm(side)
    return side, vec_norm(vec_cross(t, side))


def material(name, rgb, roughness=0.65):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = (rgb[0], rgb[1], rgb[2], 1.0)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = 0.0
    return mat


def add_mesh(name, verts, faces, mat, bevel=0.0, bevel_angle=35.0):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()

    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    obj.data.materials.append(mat)
    bpy.context.collection.objects.link(obj)

    if bevel > 0.0:
        mod = obj.modifiers.new("bevel", "BEVEL")
        mod.width = bevel
        mod.segments = 1
        mod.limit_method = "ANGLE"
        mod.angle_limit = math.radians(bevel_angle)
    return obj


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def export_glb(path):
    bpy.ops.export_scene.gltf(
        filepath=path,
        export_format="GLB",
        export_apply=True,
    )
    print("wrote %s" % path)
