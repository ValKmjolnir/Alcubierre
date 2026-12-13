"""Angular module vocabulary for the station, v2.

Four large modules -- command/docking, spine/casemate, wing/boom, aft/reactor.
Every volume is built from kit.py lofts/beams with 8-point sections; circular
forms are limited to 8-sided rings and prisms.  Add-on blocks either sink into
the parent hull or stand 0.02-0.05 proud, so no two visible faces share a plane.
"""

import math

import bpy

import kit

HULL = "hull"
PANEL = "panel"
LIGHT = "light"
ACCENT = "accent"

STATION_PALETTE = {
    HULL: ((0.12, 0.22, 0.46), 0.62),
    PANEL: ((0.06, 0.09, 0.15), 0.75),
    LIGHT: ((0.36, 0.48, 0.66), 0.55),
    ACCENT: ((1.00, 0.52, 0.20), 0.35),
}


class Part:
    __slots__ = ("name", "verts", "faces", "material", "bevel")

    def __init__(self, name, geometry, material, bevel=0.02):
        self.name = name
        self.verts, self.faces = geometry
        self.material = material
        self.bevel = bevel


def _p(name, geometry, material, bevel=0.02):
    return Part(name, geometry, material, bevel)


def block(cx, cz, y0, y1, half_w, top, bottom, material,
          profile=kit.section_spar, bevel=0.025, name="block"):
    return _p(name, kit.pod(cx, cz, y0, y1, half_w, top, bottom,
                            end_scale=0.92, pinch=0.04, profile=profile),
              material, bevel)


def hull(rings, material=HULL, bevel=0.02, name="hull"):
    return _p(name, kit.loft([(y, kit.section8(w, t, b))
                              for y, w, t, b in rings]), material, bevel)


def belt(y0, y1, half_w, top, bottom, over=1.055, material=LIGHT,
         bevel=0.012, name="belt"):
    geo = kit.loft([
        (y0, kit.section8(half_w * over, top * over, bottom * over)),
        (y1, kit.section8(half_w * over, top * over, bottom * over)),
    ])
    return _p(name, geo, material, bevel)


def oct_ring(x, z, y0, y1, r_out, r_in, material=PANEL, rim=ACCENT,
             segments=8, name="ring"):
    return [
        _p(name, kit.annulus(x, z, y0, y1, r_out, r_in, segments),
           material, 0.008),
        _p(name + "_rim", kit.annulus(x, z, y0 + 0.01, y0 + 0.08,
                                      r_out + 0.08, r_out - 0.02, segments),
           rim, 0.0),
    ]


def oct_disc(x, y, z0, z1, radius, material=LIGHT, name="disc"):
    return _p(name, kit.disc(x, y, z0, z1, radius, 8), material, 0.0)


def mast(base, tip, half_w=0.07, material=LIGHT, name="mast"):
    return _p(name, kit.strut(base, tip, (half_w, half_w, half_w),
                              (half_w * 0.55, half_w * 0.55, half_w * 0.55),
                              kit.section_spar), material, 0.0)


def beam(points, half_w, top, bottom, scales, material,
         bevel=0.015, name="beam"):
    return _p(name, kit.beam(points, half_w, top, bottom, scales),
              material, bevel)


def window(p0, p1, half_w=0.045, half_t=0.12, material=ACCENT, name="window"):
    return _p(name, kit.strut(p0, p1, (half_w, half_t, half_t),
                              (half_w, half_t * 0.8, half_t * 0.8),
                              kit.section_spar), material, 0.0)


def command_module():
    parts = []
    parts.append(hull([
        (4.00, 3.00, 2.60, 2.80),
        (5.60, 3.45, 2.95, 2.90),
        (7.50, 3.60, 3.10, 2.85),
        (9.00, 2.60, 2.20, 2.20),
        (10.40, 1.50, 1.35, 1.35),
        (11.60, 0.75, 0.70, 0.70),
    ], name="cmd_hull"))
    parts.append(belt(4.02, 4.20, 3.00, 2.60, 2.80, over=1.045,
                      material=LIGHT, name="cmd_belt"))

    parts += [
        block(0.0, 3.15, 2.80, 6.50, 1.80, 0.72, 0.62, LIGHT,
              name="citadel_0"),
        block(0.15, 4.15, 3.40, 5.70, 1.20, 0.55, 0.50, LIGHT,
              name="citadel_1"),
        block(-0.25, 4.95, 3.90, 5.10, 0.78, 0.40, 0.35, PANEL,
              name="citadel_2"),
        block(1.68, 3.55, 3.42, 6.08, 0.62, 0.62, 0.52, PANEL,
              name="cmd_shoulder_port"),
        block(-1.68, 3.55, 3.42, 6.08, 0.62, 0.62, 0.52, PANEL,
              name="cmd_shoulder_star"),
        block(0.0, 2.55, 6.80, 8.80, 1.15, 0.55, 0.50, LIGHT,
              name="cmd_dorsal"),
        block(1.80, 1.55, 6.80, 9.20, 0.62, 0.85, 0.75, PANEL,
              name="cmd_cheek_port"),
        block(-1.80, 1.55, 6.80, 9.20, 0.62, 0.85, 0.75, PANEL,
              name="cmd_cheek_star"),
    ]

    parts += oct_ring(0.0, 0.0, 9.10, 9.80, 2.45, 1.95,
                      material=PANEL, rim=ACCENT, segments=8, name="dock")
    for i in range(4):
        a = math.pi * 0.5 * i + math.pi * 0.25
        c, s = math.cos(a), math.sin(a)
        parts.append(_p("dock_jaw_%d" % i,
                        kit.strut((2.05 * c, 9.45, 2.05 * s),
                                  (3.05 * c, 9.45, 3.05 * s),
                                  (0.40, 0.45, 0.45), (0.26, 0.30, 0.30),
                                  kit.section_spar), LIGHT, 0.012))
    for i in range(4):
        a = math.pi * 0.5 * i
        c, s = math.cos(a), math.sin(a)
        parts.append(_p("dock_strut_%d" % i,
                        kit.strut((1.45 * c, 9.45, 1.45 * s),
                                  (2.05 * c, 9.45, 2.05 * s),
                                  (0.16, 0.16, 0.16), (0.12, 0.12, 0.12),
                                  kit.section_spar), HULL, 0.0))

    parts.append(block(0.25, 5.80, 3.20, 4.80, 0.55, 0.30, 0.28, PANEL,
                       name="sensor_base"))
    parts.append(oct_disc(0.25, 4.00, 5.82, 5.98, 0.62, name="sensor_dish"))
    parts.append(mast((0.40, 4.70, 5.90), (0.62, 6.10, 6.70), 0.065,
                      LIGHT, "mast_fore"))
    parts.append(mast((-1.20, 3.80, 4.95), (-1.42, 4.80, 6.10), 0.055,
                      PANEL, "mast_side"))
    parts.append(mast((0.55, 8.60, 2.95), (0.70, 10.40, 3.55), 0.05,
                      LIGHT, "mast_prow"))

    parts.append(window((-1.55, 6.62, 3.60), (1.55, 6.62, 3.60),
                        half_w=0.045, half_t=0.13, name="bridge_visor"))
    parts.append(window((1.82, 3.70, 3.90), (1.82, 5.40, 3.90),
                        half_w=0.035, half_t=0.10, name="bridge_side_p"))
    parts.append(window((-1.82, 3.70, 3.90), (-1.82, 5.40, 3.90),
                        half_w=0.035, half_t=0.10, name="bridge_side_s"))
    return parts


def spine_module():
    parts = []
    parts.append(hull([
        (-5.00, 3.25, 2.65, 3.00),
        (-3.20, 2.90, 2.45, 2.85),
        (-0.60, 2.45, 2.15, 2.45),
        (2.30, 2.65, 2.30, 2.55),
        (5.00, 3.05, 2.60, 2.85),
    ], name="spine_hull"))
    parts.append(belt(-5.18, -4.99, 3.25, 2.65, 3.00, over=1.04,
                      material=LIGHT, name="spine_belt_aft"))
    parts.append(belt(4.85, 5.05, 3.05, 2.60, 2.85, over=1.05,
                      material=PANEL, name="spine_belt_fore"))

    parts += [
        block(0.0, 2.55, -3.80, -1.60, 1.20, 0.55, 0.50, LIGHT,
              name="spine_block_0"),
        block(0.0, 2.55, -1.20, 1.00, 1.20, 0.55, 0.50, LIGHT,
              name="spine_block_1"),
        block(0.0, 2.55, 1.40, 3.60, 1.20, 0.55, 0.50, LIGHT,
              name="spine_block_2"),
        block(0.0, 2.95, -3.55, -2.05, 1.55, 0.38, 0.34, PANEL,
              name="spine_cap_aft"),
        block(0.0, 2.95, 0.10, 1.60, 1.55, 0.38, 0.34, PANEL,
              name="spine_cap_mid"),
    ]
    for i, y in enumerate((-3.20, -1.40, 0.40, 2.20)):
        parts.append(beam([(-2.20, y, 2.72), (2.20, y, 2.72)],
                          0.16, 0.18, 0.16, [1.0, 1.0], PANEL,
                          bevel=0.0, name="spine_rib_%d" % i))

    for side in (-1.0, 1.0):
        x = side * 2.95
        parts += [
            block(x, 0.00, -3.90, -1.30, 0.72, 0.95, 0.85, HULL,
                  name="casemate_a_%d" % side),
            block(x, 0.92, -3.55, -1.65, 0.54, 0.42, 0.36, LIGHT,
                  name="casemate_a_cap_%d" % side),
            block(x + side * 0.12, 0.10, 0.20, 2.80, 0.78, 1.00, 0.88, HULL,
                  name="casemate_b_%d" % side),
            block(x + side * 0.12, 1.08, 0.45, 2.45, 0.56, 0.44, 0.38, PANEL,
                  name="casemate_b_cap_%d" % side),
        ]
        parts.append(window((x + side * 0.76, -3.50, 0.92),
                            (x + side * 0.76, -1.70, 0.92),
                            half_w=0.035, half_t=0.14,
                            name="casemate_window_a_%d" % side))
        parts.append(window((x + side * 0.78, 0.55, 0.95),
                            (x + side * 0.78, 2.35, 0.95),
                            half_w=0.035, half_t=0.14,
                            name="casemate_window_b_%d" % side))
        parts.append(beam([(side * 2.55, -4.20, 0.35), (side * 2.55, 3.80, 0.35)],
                          0.11, 0.38, 0.38, [1.0, 1.0], LIGHT,
                          bevel=0.0, name="side_rail_%d" % side))

    parts.append(block(0.0, -2.65, -4.40, 3.60, 0.72, 0.50, 0.60, PANEL,
                       name="keel_housing"))
    parts.append(beam([(0.35, -2.00, -2.85), (-0.10, -5.60, -4.20),
                       (-0.40, -8.80, -4.85)],
                      0.38, 0.36, 0.30, [1.0, 0.7, 0.25], PANEL,
                      bevel=0.012, name="keel_blade"))

    for i, (x, y, z, ln, hw, mat) in enumerate((
            (1.95, -3.50, 1.85, 1.10, 0.38, LIGHT),
            (-1.90, -0.20, 1.90, 1.00, 0.36, PANEL),
            (2.25, 2.10, 1.40, 0.95, 0.32, PANEL),
            (-2.35, 2.80, 1.30, 0.90, 0.30, LIGHT),
            (1.20, -4.60, -1.30, 1.20, 0.34, PANEL),
            (-1.30, 3.90, -1.10, 1.00, 0.30, LIGHT))):
        parts.append(block(x, z, y - ln * 0.5, y + ln * 0.5, hw, hw * 0.8,
                           hw * 0.7, mat, name="spine_pod_%d" % i))
    parts.append(oct_disc(0.85, -2.15, 3.00, 3.16, 0.48, name="spine_dish_0"))
    parts.append(oct_disc(-0.95, 2.55, 1.90, 2.06, 0.42, name="spine_dish_1"))
    return parts


def wing_module():
    parts = []
    parts.append(beam([(-2.35, 5.30, 0.35), (-4.15, 5.05, 0.75)],
                      1.70, 0.58, 0.50, [1.0, 0.88], HULL,
                      bevel=0.02, name="wing_root"))
    parts.append(beam([(-4.00, 5.20, 0.85), (-6.20, 4.80, 1.15),
                       (-8.80, 4.00, 1.35)],
                      2.00, 0.34, 0.30, [1.0, 0.82, 0.42], LIGHT,
                      bevel=0.018, name="wing_main"))
    parts.append(beam([(-4.25, 7.10, 0.95), (-6.30, 6.65, 1.20),
                       (-8.80, 5.85, 1.40)],
                      0.13, 0.30, 0.28, [1.0, 0.85, 0.5], HULL,
                      bevel=0.0, name="wing_leading_spar"))
    parts.append(beam([(-4.70, 5.00, 1.24), (-7.70, 4.35, 1.50)],
                      1.40, 0.16, 0.13, [1.0, 0.55], LIGHT,
                      bevel=0.012, name="wing_panel_top"))
    parts.append(beam([(-4.70, 4.75, 0.74), (-7.40, 4.20, 0.94)],
                      1.30, 0.13, 0.11, [1.0, 0.55], PANEL,
                      bevel=0.01, name="wing_panel_bottom"))
    for i, (dy, dz, mat) in enumerate(((0.75, 0.27, PANEL),
                                       (-0.55, 0.26, PANEL),
                                       (-1.60, 0.24, PANEL))):
        pts = [(-4.30 + i * 0.25, 5.20 + dy, 0.88 + dz),
               (-6.30 + i * 0.20, 4.80 + dy, 1.15 + dz),
               (-8.60 + i * 0.10, 4.00 + dy, 1.35 + dz)]
        parts.append(beam(pts, 0.10, 0.05, 0.04,
                          [1.0, 0.82, 0.42], mat, bevel=0.0,
                          name="wing_strip_%d" % i))
    parts.append(block(-3.00, 1.35, 5.30, 6.55, 0.55, 0.42, 0.36, PANEL,
                       name="wing_root_block_a"))
    parts.append(block(-4.12, 1.30, 4.55, 5.55, 0.50, 0.38, 0.34, LIGHT,
                       name="wing_root_block_b"))
    parts.append(beam([(-8.80, 4.00, 1.35), (-9.45, 3.72, 1.45)],
                      0.72, 0.45, 0.38, [1.0, 0.55], HULL,
                      bevel=0.018, name="wing_tip_pod"))

    parts.append(beam([(2.35, 1.20, 0.20), (5.00, -0.40, 0.60),
                       (6.80, -1.90, 1.00)],
                      0.82, 0.58, 0.48, [1.0, 0.74, 0.34], HULL,
                      bevel=0.018, name="boom_main"))
    parts.append(beam([(6.80, -1.90, 1.00), (7.15, -3.40, 2.60),
                       (6.95, -4.20, 3.40)],
                      0.15, 0.82, 0.66, [1.0, 0.62, 0.30], LIGHT,
                      bevel=0.0, name="boom_fin"))
    parts.append(block(6.25, -2.10, -0.20, 1.70, 0.68, 0.58, 0.48, PANEL,
                       name="boom_pod"))
    parts.append(beam([(6.62, -1.65, 0.55), (6.38, 0.55, -1.45)],
                      0.22, 0.22, 0.18, [1.0, 0.82], LIGHT,
                      bevel=0.012, name="boom_pod_pylon"))
    parts.append(block(4.30, 0.95, -0.15, 1.15, 0.50, 0.48, 0.40, LIGHT,
                       name="boom_block_a"))
    parts.append(block(5.55, 1.15, -0.65, 0.85, 0.44, 0.42, 0.35, PANEL,
                       name="boom_block_b"))
    parts.append(mast((6.95, -4.20, 3.40), (7.05, -4.55, 4.15), 0.04,
                      PANEL, "boom_mast"))
    return parts


def aft_module():
    parts = []
    parts.append(hull([
        (-4.80, 3.25, 2.65, 3.00),
        (-6.00, 3.60, 2.95, 3.25),
        (-7.60, 3.85, 3.05, 3.40),
        (-9.00, 2.85, 2.25, 2.70),
        (-10.00, 1.35, 1.00, 1.20),
    ], name="aft_hull"))
    parts.append(belt(-4.97, -4.81, 3.25, 2.65, 3.00, over=1.045,
                      material=PANEL, name="aft_belt"))

    parts += [
        block(0.0, 3.55, -8.80, -5.60, 2.00, 0.80, 0.70, LIGHT,
              name="reactor_cap_0"),
        block(-0.35, 4.55, -8.20, -6.20, 1.25, 0.55, 0.50, PANEL,
              name="reactor_cap_1"),
        block(0.40, 4.95, -7.80, -6.80, 0.70, 0.35, 0.30, LIGHT,
              name="reactor_cap_2"),
        block(2.90, 0.10, -8.20, -5.50, 0.80, 1.10, 0.95, HULL,
              name="aft_armor_port"),
        block(-2.90, 0.10, -8.20, -5.50, 0.80, 1.10, 0.95, HULL,
              name="aft_armor_star"),
        block(2.46, 0.00, -5.48, -4.90, 0.55, 0.80, 0.70, PANEL,
              name="aft_armor_port_b"),
        block(-2.46, 0.00, -5.48, -4.90, 0.55, 0.80, 0.70, PANEL,
              name="aft_armor_star_b"),
    ]

    for side in (-1.0, 1.0):
        x0 = side * 3.35
        parts.append(beam([(x0, -8.30, 1.20), (x0, -4.20, 1.20)],
                          0.24, 0.28, 0.24, [1.0, 1.0], PANEL,
                          bevel=0.0, name="rad_base_%d" % side))
        for i, y in enumerate((-8.00, -7.20, -6.40, -5.60, -4.80)):
            parts.append(beam([(side * 3.55, y, 1.15),
                               (side * 5.50, y - 0.12, 1.38),
                               (side * 6.90, y - 0.22, 1.50)],
                              0.72, 0.12, 0.10, [1.0, 0.82, 0.45],
                              LIGHT if i in (1, 3) else PANEL,
                              bevel=0.0, name="rad_vane_%d_%d" % (side, i)))
        parts.append(beam([(side * 6.90, -8.22, 1.50), (side * 6.90, -5.02, 1.50)],
                          0.13, 0.18, 0.14, [1.0, 1.0], LIGHT,
                          bevel=0.0, name="rad_frame_%d" % side))

    parts += oct_ring(0.0, 0.0, -10.20, -9.60, 1.35, 1.02,
                      material=PANEL, rim=ACCENT, segments=8, name="aft_hatch")
    for i in range(4):
        a = math.pi * 0.5 * i + math.pi * 0.25
        c, s = math.cos(a), math.sin(a)
        parts.append(_p("aft_hatch_jaw_%d" % i,
                        kit.strut((1.10 * c, -9.90, 1.10 * s),
                                  (1.65 * c, -9.90, 1.65 * s),
                                  (0.28, 0.30, 0.30), (0.18, 0.20, 0.20),
                                  kit.section_spar), LIGHT, 0.01))
    for i, x in enumerate((-1.75, 0.0, 1.75)):
        parts.append(_p("thruster_%d" % i,
                        kit.bell(x, 0.15, -9.80, -10.45, 0.30, 0.46, 8),
                        PANEL, 0.0))

    parts.append(block(0.0, -2.85, -9.20, -4.60, 0.62, 0.52, 0.62, PANEL,
                       name="aft_keel_housing"))
    parts.append(beam([(0.20, -5.00, -3.00), (-0.15, -7.20, -4.20),
                       (-0.35, -9.40, -4.85)],
                      0.34, 0.32, 0.28, [1.0, 0.72, 0.30], HULL,
                      bevel=0.012, name="aft_keel_blade"))
    for i, (x, y, z) in enumerate(((1.95, -6.10, 1.75), (-2.05, -7.40, 1.55),
                                   (1.30, -8.90, -1.20), (-1.45, -5.30, -1.30))):
        parts.append(block(x, z, y - 0.55, y + 0.55, 0.30, 0.26, 0.22,
                           LIGHT if i % 2 == 0 else PANEL,
                           name="aft_pod_%d" % i))
    return parts


def make_materials(palette=STATION_PALETTE):
    return {key: kit.material("Station" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in palette.items()}


def add_parts(parts, palette):
    objs = []
    for part in parts:
        objs.append(kit.add_mesh(part.name, part.verts, part.faces,
                                 palette[part.material], bevel=part.bevel))
    return objs


def merge_by_material():
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    for obj in meshes:
        bpy.context.view_layer.objects.active = obj
        for mod in list(obj.modifiers):
            bpy.ops.object.modifier_apply(modifier=mod.name)

    groups = {}
    for obj in meshes:
        key = obj.data.materials[0].name if obj.data.materials else ""
        groups.setdefault(key, []).append(obj)

    for key, objs in groups.items():
        bpy.ops.object.select_all(action='DESELECT')
        for obj in objs:
            obj.select_set(True)
        bpy.context.view_layer.objects.active = objs[0]
        bpy.ops.object.join()
        joined = bpy.context.view_layer.objects.active
        joined.name = key
        joined.data.name = key


def bounds():
    from mathutils import Vector

    lo = Vector((1e30, 1e30, 1e30))
    hi = Vector((-1e30, -1e30, -1e30))
    for obj in bpy.context.scene.objects:
        if obj.type != 'MESH':
            continue
        for v in obj.data.vertices:
            w = obj.matrix_world @ v.co
            lo = Vector((min(lo.x, w.x), min(lo.y, w.y), min(lo.z, w.z)))
            hi = Vector((max(hi.x, w.x), max(hi.y, w.y), max(hi.z, w.z)))
    return lo, hi


def counts():
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    verts = tris = 0
    for obj in meshes:
        obj.data.calc_loop_triangles()
        verts += len(obj.data.vertices)
        tris += len(obj.data.loop_triangles)
    materials = {m.name for o in meshes for m in o.data.materials}
    return {"meshes": len(meshes), "verts": verts, "tris": tris,
            "materials": sorted(materials)}


def check_coplanar(parts, atol=2e-3):
    """Report coplanar face pairs from different parts that overlap in-plane."""
    groups = {}
    for pi, part in enumerate(parts):
        vs = part.verts
        for fi, face in enumerate(part.faces):
            if len(face) < 3:
                continue
            a, b, c = vs[face[0]], vs[face[1]], vs[face[2]]
            n = kit.vec_cross(kit.vec_sub(b, a), kit.vec_sub(c, a))
            ln = math.sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2])
            if ln < 1e-9:
                continue
            n = (n[0] / ln, n[1] / ln, n[2] / ln)
            d = n[0] * a[0] + n[1] * a[1] + n[2] * a[2]
            if (n[0], n[1], n[2]) < (0.0, 0.0, 0.0):
                n = (-n[0], -n[1], -n[2])
                d = -d
            key = (round(n[0], 2), round(n[1], 2), round(n[2], 2),
                   round(d, 2))
            groups.setdefault(key, []).append((pi, vs, face, n, d))

    def basis(n):
        helper = (0.0, 0.0, 1.0) if abs(n[2]) < 0.9 else (1.0, 0.0, 0.0)
        u = kit.vec_norm(kit.vec_cross(helper, n))
        v = kit.vec_cross(n, u)
        return u, v

    hits = []
    for faces in groups.values():
        if len(faces) < 2:
            continue
        for i in range(len(faces)):
            pi, vsi, fi, ni, di = faces[i]
            ui, vi = basis(ni)
            pts_i = [vsi[k] for k in fi]
            bbox_i = _bbox2(pts_i, ui, vi)
            for j in range(i + 1, len(faces)):
                pj, vsj, fj, nj, dj = faces[j]
                if pi == pj:
                    continue
                uj, vj = basis(nj)
                pts_j = [vsj[k] for k in fj]
                bbox_j = _bbox2(pts_j, uj, vj)
                ox = min(bbox_i[1], bbox_j[1]) - max(bbox_i[0], bbox_j[0])
                oy = min(bbox_i[3], bbox_j[3]) - max(bbox_i[2], bbox_j[2])
                if ox > atol and oy > atol:
                    hits.append((parts[pi].name, parts[pj].name,
                                 round(ox * oy, 4)))
    return hits


def _bbox2(points, u, v):
    xs = [p[0] * u[0] + p[1] * u[1] + p[2] * u[2] for p in points]
    ys = [p[0] * v[0] + p[1] * v[1] + p[2] * v[2] for p in points]
    return min(xs), max(xs), min(ys), max(ys)
