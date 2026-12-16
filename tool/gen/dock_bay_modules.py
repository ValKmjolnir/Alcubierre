"""Geometry modules for the station interior mega dock hall (assets/models/dock_bay.glb).

Authored in Blender's frame: X right, Y along the bay (ship bow = +Y), Z up.
The berth platform module is unchanged (ship hover point at the origin, clear
column |x|<=10, |y|<=16, |z|<=7); the surrounding interior hall is scaled up
four times: outer shell 288 x 480 x 144 (X +/-144, Y +/-240, Z -72..+72), deck
top z = -16.8, ceiling underside z = +66, roof slab to +71.2, roof ridges to
+72.  A closed thick shell wraps the interior; only the far giant hangar door
at +Y is a real opening to the sky.

Volume language follows the station set: 8-point lofted sections, chamfered
plates, exposed trusses, 8-sided pipes and drums only.
"""

import math

import kit

HULL = "hull"
PANEL = "panel"
LIGHT = "light"
ACCENT = "accent"

DOCK_PALETTE = {
    HULL: ((0.12, 0.22, 0.46), 0.62),
    PANEL: ((0.06, 0.09, 0.15), 0.75),
    LIGHT: ((0.36, 0.48, 0.66), 0.55),
    ACCENT: ((1.00, 0.52, 0.20), 0.35),
}

X_IN = 141.0
X_OUT = 144.0
Y_REAR = -240.0
Y_REAR_IN = -236.5
Y_FRONT = 236.5
Y_FRONT_OUT = 240.0
Z_BASE = -72.0
Z_FLOOR = -16.8
Z_CEIL = 66.0
Z_ROOF = 71.2
Z_TOP = 72.0
DOOR_HALF = 36.0
DOOR_TOP = 30.0

RIBS = (-220.0, -180.0, -140.0, -100.0, -60.0, -20.0, 20.0, 60.0,
        100.0, 140.0, 180.0, 220.0)
BAYS = (-200.0, -160.0, -120.0, -80.0, -40.0, 0.0, 40.0, 80.0,
        120.0, 160.0, 200.0)
BAY_HALF = 16.5

CRANE_Y = (40.0, 120.0, 195.0, -130.0)
CAT_A = 4.0
CAT_B = 26.0
CAT_C = 48.0


class Part:
    __slots__ = ("name", "verts", "faces", "material", "bevel")

    def __init__(self, name, geometry, material, bevel=0.02):
        self.name = name
        self.verts, self.faces = geometry
        self.material = material
        self.bevel = bevel


def _p(name, geometry, material, bevel=0.02):
    return Part(name, geometry, material, bevel)


def section_oct(half_w, top, bottom):
    """Eight-point chamfered rectangle centred on the prism axis."""
    c = 0.30 * min(half_w, top, bottom)
    return [
        (half_w, -bottom + c),
        (half_w, top - c),
        (half_w - c, top),
        (-half_w + c, top),
        (-half_w, top - c),
        (-half_w, -bottom + c),
        (-half_w + c, -bottom),
        (half_w - c, -bottom),
    ]


def oct_box(x0, x1, y0, y1, z0, z1, material, bevel=0.035, name="box"):
    """Axis-aligned chamfered block."""
    if x1 < x0:
        x0, x1 = x1, x0
    if y1 < y0:
        y0, y1 = y1, y0
    if z1 < z0:
        z0, z1 = z1, z0
    cx, cy, cz = (x0 + x1) * 0.5, (y0 + y1) * 0.5, (z0 + z1) * 0.5
    dx, dy, dz = x1 - x0, y1 - y0, z1 - z0
    if dx >= dy and dx >= dz:
        p0, p1 = (x0, cy, cz), (x1, cy, cz)
        s = (dy * 0.5, dz * 0.5, dz * 0.5)
    elif dy >= dz:
        p0, p1 = (cx, y0, cz), (cx, y1, cz)
        s = (dx * 0.5, dz * 0.5, dz * 0.5)
    else:
        p0, p1 = (cx, cy, z0), (cx, cy, z1)
        s = (dx * 0.5, dy * 0.5, dy * 0.5)
    return _p(name, kit.strut(p0, p1, s, s, section_oct), material, bevel)


def sx(side, a, b):
    a *= side
    b *= side
    return (a, b) if a <= b else (b, a)


def bar(p0, p1, half_w, half_t, material, bevel=0.02, name="bar",
        taper=1.0, profile=section_oct):
    s0 = (half_w, half_t, half_t)
    s1 = (half_w * taper, half_t * taper, half_t * taper)
    return _p(name, kit.strut(p0, p1, s0, s1, profile), material, bevel)


def pipe_y(cx, cz, y0, y1, radius, material, name="pipe"):
    """Eight-sided conduit along Y."""
    return _p(name, kit.bell(cx, cz, y0, y1, radius, radius, 8),
              material, 0.0)


# ------------------------------------------------------------------ shell --

def shell_module():
    parts = []
    parts.append(oct_box(-143.8, 143.8, -239.8, 239.8, Z_BASE, Z_FLOOR,
                         PANEL, bevel=0.10, name="floor_slab"))
    parts.append(oct_box(-143.8, 143.8, -239.8, 239.8, Z_CEIL, Z_ROOF,
                         PANEL, bevel=0.10, name="roof_slab"))
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, X_IN, X_OUT)
        parts.append(oct_box(x0, x1, -239.6, 239.6, -71.2, 70.8, PANEL,
                             bevel=0.08, name="wall_shell_" + tag))
        x0, x1 = sx(side, 138.5, 143.96)
        parts.append(oct_box(x0, x1, -239.94, -235.5, -71.5, 71.5, HULL,
                             bevel=0.14, name="corner_col_rear_" + tag))
        parts.append(oct_box(x0, x1, 235.5, 239.94, -71.5, 71.5, HULL,
                             bevel=0.14, name="corner_col_front_" + tag))
        x0, x1 = sx(side, 50.0, 98.0)
        parts.append(oct_box(x0, x1, -236.0, 236.0, 71.1, 72.0, HULL,
                             bevel=0.12, name="roof_ridge_a_" + tag))
        x0, x1 = sx(side, 112.0, 134.0)
        parts.append(oct_box(x0, x1, -236.0, 236.0, 71.14, 71.94, PANEL,
                             bevel=0.10, name="roof_ridge_b_" + tag))
        for k, yc in enumerate((-170.0, 0.0, 170.0)):
            x0, x1 = sx(side, 108.0, 126.0)
            parts.append(oct_box(x0, x1, yc - 8.0, yc + 8.0, 71.1, 71.82,
                                 HULL, bevel=0.08,
                                 name="roof_stack_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 106.0, 128.0)
            parts.append(oct_box(x0, x1, yc - 10.0, yc + 10.0, 71.74, 71.97,
                                 PANEL, bevel=0.06,
                                 name="roof_stack_cap_%s_%d" % (tag, k)))
    for k, yc in enumerate((-160.0, -80.0, 0.0, 80.0, 160.0)):
        parts.append(oct_box(-136.0, 136.0, yc - 2.5, yc + 2.5, 71.16, 71.9,
                             HULL if k % 2 == 0 else PANEL, bevel=0.08,
                             name="roof_cross_%d" % k))
    parts.append(oct_box(-143.5, 143.5, Y_REAR, Y_REAR_IN, -71.6, 71.4,
                         PANEL, bevel=0.08, name="rear_wall"))
    return parts


# --------------------------------------------------------------- deck outer --

def deck_outer_module():
    parts = []
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        # inner yard plates
        for i, yc in enumerate((-218.0, -176.0, -132.0, -88.0, -44.0, 0.0,
                                44.0, 88.0, 132.0, 176.0, 218.0)):
            x0, x1 = sx(side, 36.0, 70.0)
            parts.append(oct_box(x0, x1, yc - 20.0, yc + 20.0, -16.88, -16.70,
                                 HULL if i % 2 == 0 else PANEL, bevel=0.05,
                                 name="odeck_plate_a_%s_%d" % (tag, i)))
        # mid band plates
        for i, yc in enumerate((-200.0, -132.0, -64.0, 4.0, 72.0, 140.0, 208.0)):
            x0, x1 = sx(side, 74.0, 110.0)
            parts.append(oct_box(x0, x1, yc - 31.0, yc + 31.0, -16.90, -16.72,
                                 PANEL if i % 2 == 0 else HULL, bevel=0.05,
                                 name="odeck_plate_b_%s_%d" % (tag, i)))
        # wall-side apron plates
        for i, yc in enumerate((-200.0, -120.0, -40.0, 40.0, 120.0, 200.0)):
            x0, x1 = sx(side, 115.0, 140.6)
            parts.append(oct_box(x0, x1, yc - 36.0, yc + 36.0, -16.88, -16.70,
                                 HULL if i % 2 == 0 else PANEL, bevel=0.05,
                                 name="odeck_plate_c_%s_%d" % (tag, i)))
        # lane guides and curb
        x0, x1 = sx(side, 34.95, 35.85)
        parts.append(oct_box(x0, x1, -233.0, 233.0, -16.92, -16.54, LIGHT,
                             bevel=0.04, name="odeck_curb_" + tag))
        x0, x1 = sx(side, 39.9, 41.1)
        parts.append(oct_box(x0, x1, -233.0, 233.0, -16.94, -16.56, ACCENT,
                             bevel=0.0, name="odeck_guide_a_" + tag))
        x0, x1 = sx(side, 72.3, 73.5)
        parts.append(oct_box(x0, x1, -233.0, 233.0, -16.94, -16.54, LIGHT,
                             bevel=0.03, name="odeck_guide_b_" + tag))
        x0, x1 = sx(side, 112.3, 113.5)
        parts.append(oct_box(x0, x1, -232.0, 232.0, -16.92, -16.56, ACCENT,
                             bevel=0.0, name="odeck_guide_c_" + tag))
        # giant floor transport rail
        x0, x1 = sx(side, 84.2, 87.8)
        parts.append(oct_box(x0, x1, -234.0, 226.0, -16.93, -16.20, LIGHT,
                             bevel=0.08, name="odeck_rail_" + tag))
        for k, yc in enumerate(RIBS):
            x0, x1 = sx(side, 83.2, 88.8)
            parts.append(oct_box(x0, x1, yc - 1.5, yc + 1.5, -16.96, -16.02,
                                 HULL, bevel=0.07,
                                 name="odeck_rail_tie_%s_%d" % (tag, k)))
        # cross stop bars on the lanes
        for k, yc in enumerate((-188.0, -68.0, 68.0, 188.0)):
            x0, x1 = sx(side, 41.6, 69.5)
            parts.append(oct_box(x0, x1, yc - 1.0, yc + 1.0, -16.96, -16.58,
                                 ACCENT, bevel=0.03,
                                 name="odeck_stop_a_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 75.0, 83.0)
            parts.append(oct_box(x0, x1, yc - 1.0, yc + 1.0, -16.96, -16.58,
                                 ACCENT, bevel=0.03,
                                 name="odeck_stop_b_%s_%d" % (tag, k)))

    # central dashed line and lane lines beyond the berth wings
    for side in (-1, 1):
        for k in range(8):
            yc = 64.0 + k * 22.0
            yy = yc if side > 0 else -yc
            parts.append(oct_box(-1.6, 1.6, yy - 6.0, yy + 6.0, -16.88, -16.66,
                                 ACCENT, bevel=0.0,
                                 name="odeck_dash_%d_%d" % (side, k)))
        x0, x1 = -2.7, -2.1
        ya, yb = (60.0, 232.0) if side > 0 else (-232.0, -60.0)
        parts.append(oct_box(x0, x1, ya, yb, -16.92, -16.64, LIGHT,
                             bevel=0.02, name="odeck_lane_l_%d" % side))
        parts.append(oct_box(2.1, 2.7, ya, yb, -16.92, -16.64, LIGHT,
                             bevel=0.02, name="odeck_lane_r_%d" % side))
    # huge threshold warning blocks ahead of the giant door
    for k, yc in enumerate((214.0, 218.0, 222.0, 226.0, 230.0)):
        parts.append(oct_box(-30.0, 30.0, yc - 1.1, yc + 1.1, -16.90, -16.62,
                             ACCENT, bevel=0.0, name="odeck_zebra_%d" % k))
    return parts


# ------------------------------------------------------------------ apron --

def pipe_x(yc, cz, x0, x1, radius, material, name="pipe_x"):
    verts = []
    for x in (x0, x1):
        for i in range(8):
            a = 2.0 * math.pi * i / 8
            verts.append((x, yc + radius * math.cos(a),
                          cz + radius * math.sin(a)))
    faces = []
    for i in range(8):
        j = (i + 1) % 8
        faces.append((i, j, 8 + j, 8 + i))
    faces.append(tuple(range(7, -1, -1)))
    faces.append(tuple(range(8, 16)))
    return _p(name, (verts, faces), material, 0.0)


def ramp(p0, p1, half_w, half_t, material, bevel=0.05, name="ramp"):
    """Sloped slab whose TOP surface passes through p0 and p1."""
    d = kit.vec_sub(p1, p0)
    t = kit.vec_norm(d)
    side = kit.vec_norm(kit.vec_cross((0.0, 0.0, 1.0), t))
    up = kit.vec_cross(t, side)
    c0 = (p0[0] - up[0] * half_t, p0[1] - up[1] * half_t,
          p0[2] - up[2] * half_t)
    c1 = (p1[0] - up[0] * half_t, p1[1] - up[1] * half_t,
          p1[2] - up[2] * half_t)
    return _p(name, kit.strut(c0, c1, (half_w, half_t, half_t),
                              (half_w, half_t, half_t), section_oct),
              material, bevel)


def _apron_ring(parts):
    # outer base ring (top z = -10.2 / -10.24), inside cutout x +/-20.15, y +/-32.3
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, 20.15, 34.0)
        parts.append(oct_box(x0, x1, -55.6, 55.6, -17.02, -10.2, PANEL,
                             bevel=0.10, name="apron_base_side_" + tag))
        x0, x1 = sx(side, 19.9, 24.6)
        parts.append(oct_box(x0, x1, -37.6, 37.6, -10.3, -8.4, HULL,
                             bevel=0.08, name="apron_step_side_" + tag))
        x0, x1 = sx(side, 24.15, 24.55)
        parts.append(oct_box(x0, x1, -37.35, 37.35, -8.5, -8.24, ACCENT,
                             bevel=0.03, name="apron_step_edge_" + tag))
        x0, x1 = sx(side, 20.4, 20.9)
        parts.append(oct_box(x0, x1, -36.5, 36.5, -8.48, -8.22, LIGHT,
                             bevel=0.025, name="apron_step_light_" + tag))
    parts.append(oct_box(-20.28, 20.28, 32.3, 55.4, -17.06, -10.24, PANEL,
                         bevel=0.10, name="apron_base_front"))
    parts.append(oct_box(-20.28, 20.28, -55.4, -32.3, -17.08, -10.26, PANEL,
                         bevel=0.10, name="apron_base_back"))
    parts.append(oct_box(-20.25, 20.25, 32.0, 37.2, -10.34, -8.44, HULL,
                         bevel=0.08, name="apron_step_front"))
    parts.append(oct_box(-20.25, 20.25, -37.2, -31.85, -10.34, -8.44, HULL,
                         bevel=0.08, name="apron_step_back"))
    parts.append(oct_box(-19.9, 19.9, 36.75, 37.12, -8.54, -8.28, ACCENT,
                         bevel=0.03, name="apron_step_edge_f"))
    parts.append(oct_box(-19.9, 19.9, -37.12, -36.75, -8.54, -8.28, ACCENT,
                         bevel=0.03, name="apron_step_edge_b"))

    # walkway plates on outer ring top
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for i, yc in enumerate((-47.0, -31.0, -15.0, 1.0, 17.0, 33.0, 47.0)):
            x0, x1 = sx(side, 25.0, 33.3)
            parts.append(oct_box(x0, x1, yc - 6.6, yc + 6.6, -10.28, -10.04,
                                 LIGHT if i % 2 == 0 else PANEL,
                                 bevel=0.04,
                                 name="apron_plate_s_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 25.35, 25.85)
            parts.append(oct_box(x0, x1, yc - 5.75, yc + 5.75, -10.16, -9.9,
                                 LIGHT, bevel=0.03,
                                 name="apron_plate_light_s_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 33.45, 33.95)
            if i < 3:
                parts.append(oct_box(x0, x1, yc - 6.2, yc + 6.2, -10.26, -9.98,
                                     ACCENT, bevel=0.03,
                                     name="apron_edge_s_%s_%d" % (tag, i)))
            elif i > 3:
                parts.append(oct_box(x0, x1, yc - 6.2, yc + 6.2, -10.26, -9.98,
                                     ACCENT, bevel=0.03,
                                     name="apron_edge_s_%s_%d" % (tag, i)))
        # side railing (gap at ramp y -8..8)
        for si, (ya, yb) in enumerate(((-53.8, -9.2), (9.2, 53.8))):
            x0, x1 = sx(side, 33.02, 33.34)
            parts.append(oct_box(x0, x1, ya, yb, -7.85, -7.42, LIGHT,
                                 bevel=0.04,
                                 name="apron_rail_s_%s_%d" % (tag, si)))
            x0, x1 = sx(side, 33.08, 33.28)
            parts.append(oct_box(x0, x1, ya, yb, -9.05, -8.72, LIGHT,
                                 bevel=0.03,
                                 name="apron_midrail_s_%s_%d" % (tag, si)))
        for pi, yc in enumerate((-53.0, -42.0, -31.0, -20.0, -9.8,
                                 9.8, 20.0, 31.0, 42.0, 53.0)):
            x0, x1 = sx(side, 33.06, 33.4)
            parts.append(oct_box(x0, x1, yc - 0.22, yc + 0.22, -10.27, -7.35,
                                 LIGHT, bevel=0.03,
                                 name="apron_post_s_%s_%d" % (tag, pi)))
    for sy in (-1, 1):
        tag = "f" if sy > 0 else "b"
        ya, yb = (37.8, 54.3) if sy > 0 else (-54.3, -37.8)
        pz0, pz1 = (-10.30, -10.08) if sy > 0 else (-10.34, -10.12)
        for k, (xa, xb) in enumerate(((-16.6, -5.5), (-4.5, 4.5),
                                      (5.5, 16.6))):
            parts.append(oct_box(xa, xb, ya, yb, pz0, pz1,
                                 HULL if k != 1 else PANEL, bevel=0.04,
                                 name="apron_plate_%s_%d" % (tag, k)))
        ysp = (53.55, 54.05) if sy > 0 else (-54.05, -53.55)
        lz0, lz1 = (-10.36, -10.06) if sy > 0 else (-10.38, -10.08)
        parts.append(oct_box(-17.0, 17.0, ysp[0], ysp[1], lz0, lz1,
                             LIGHT, bevel=0.03,
                             name="apron_plate_light_" + tag))
        for si, (xa, xb) in enumerate(((-19.5, -9.0), (9.0, 19.5))):
            yy0, yy1 = (54.55, 54.87) if sy > 0 else (-54.87, -54.55)
            parts.append(oct_box(xa, xb, yy0, yy1, -7.89, -7.46, LIGHT,
                                 bevel=0.04,
                                 name="apron_rail_%s_%d" % (tag, si)))
            yy0, yy1 = (54.62, 54.82) if sy > 0 else (-54.82, -54.62)
            parts.append(oct_box(xa, xb, yy0, yy1, -9.08, -8.75, LIGHT,
                                 bevel=0.03,
                                 name="apron_midrail_%s_%d" % (tag, si)))
        for pi, xc in enumerate((-18.8, -9.6, 9.6, 18.8)):
            yy0, yy1 = (54.66, 55.0) if sy > 0 else (-55.0, -54.66)
            parts.append(oct_box(xc - 0.22, xc + 0.22, yy0, yy1,
                                 -10.35, -7.38, LIGHT, bevel=0.03,
                                 name="apron_post_%s_%d" % (tag, pi)))
        ysp = sy * 54.9
        for k, (xa, xb) in enumerate(((-19.6, -8.9), (8.9, 19.6))):
            parts.append(oct_box(xa, xb, ysp, ysp + sy * 0.4, -10.32, -10.0,
                                 ACCENT, bevel=0.03,
                                 name="apron_edge_%s_%d" % (tag, k)))


def _apron_braces(parts):
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for k, yc in enumerate((-25.0, -8.5, 8.5, 25.0)):
            parts.append(bar((side * 18.8, yc, -6.5), (side * 27.2, yc, -10.0),
                             1.0, 0.85, HULL, bevel=0.06,
                             name="apron_strut_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 26.3, 28.5)
            parts.append(oct_box(x0, x1, yc - 1.6, yc + 1.6, -10.3, -9.25,
                                 PANEL, bevel=0.05,
                                 name="apron_shoe_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 27.0, 28.0)
            parts.append(oct_box(x0, x1, yc - 0.8, yc + 0.8, -9.3, -8.85,
                                 ACCENT, bevel=0.04,
                                 name="apron_pin_%s_%d" % (tag, k)))
        # outer face ribs
        for k, yc in enumerate((-49.0, -37.0, -25.0, -13.0, 13.0, 25.0,
                                37.0, 49.0)):
            x0, x1 = sx(side, 33.72, 34.26)
            parts.append(oct_box(x0, x1, yc - 1.1, yc + 1.1, -16.95, -10.08,
                                 HULL, bevel=0.06,
                                 name="apron_rib_s_%s_%d" % (tag, k)))
    for sy in (-1, 1):
        tag = "f" if sy > 0 else "b"
        for k, xc in enumerate((-17.0, -11.0, 11.0, 17.0)):
            y0, y1 = (55.15, 55.72) if sy > 0 else (-55.72, -55.15)
            parts.append(oct_box(xc - 1.1, xc + 1.1, y0, y1, -16.95, -10.12,
                                 HULL, bevel=0.06,
                                 name="apron_rib_" + tag + "_%d" % k))
        for k, xc in enumerate((-6.5, 0.0, 6.5)):
            parts.append(bar((xc, sy * 31.4, -6.25), (xc, sy * 36.55, -8.05),
                             0.8, 0.65, HULL, bevel=0.05,
                             name="apron_wing_strut_%s_%d" % (tag, k)))
            ya, yb = (36.0, 37.1) if sy > 0 else (-37.1, -36.0)
            parts.append(oct_box(xc - 1.1, xc + 1.1, ya, yb, -8.52, -7.9,
                                 PANEL, bevel=0.05,
                                 name="apron_wing_pad_%s_%d" % (tag, k)))
            ya, yb = (36.4, 36.9) if sy > 0 else (-36.9, -36.4)
            parts.append(oct_box(xc - 0.55, xc + 0.55, ya, yb, -7.95, -7.55,
                                 ACCENT, bevel=0.04,
                                 name="apron_wing_tab_%s_%d" % (tag, k)))


def _apron_pipes(parts):
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        runs = ((29.6, -9.42, 0.55, LIGHT),
                (30.75, -9.52, 0.42, PANEL),
                (31.65, -9.58, 0.34, LIGHT))
        for k, (px, pz, r, mat) in enumerate(runs):
            parts.append(_p("apron_pipe_%s_%d" % (tag, k),
                            kit.bell(side * px, pz, -38.5, 38.5, r, r, 8),
                            mat, 0.0))
        for k, yc in enumerate((-36.0, -24.0, -12.0, 12.0, 24.0, 36.0)):
            x0, x1 = sx(side, 28.95, 32.25)
            parts.append(oct_box(x0, x1, yc - 0.58, yc + 0.58, -10.3, -9.86,
                                 HULL, bevel=0.04,
                                 name="apron_pipe_clamp_%s_%d" % (tag, k)))
        for k, sy in enumerate((-1, 1)):
            yc = sy * 40.0
            x0, x1 = sx(side, 28.8, 32.6)
            parts.append(oct_box(x0, x1, yc - 1.7, yc + 1.7, -10.3, -8.9,
                                 PANEL, bevel=0.06,
                                 name="apron_jbox_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 29.3, 32.1)
            parts.append(oct_box(x0, x1, yc - 1.2, yc + 1.2, -8.95, -8.52,
                                 LIGHT, bevel=0.04,
                                 name="apron_jbox_top_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 28.6, 28.95)
            parts.append(oct_box(x0, x1, yc - 0.7, yc + 0.7, -9.85, -9.25,
                                 ACCENT, bevel=0.03,
                                 name="apron_jbox_tab_%s_%d" % (tag, k)))
            # vertical downpipe on ring outer face
            cx = side * 34.42
            parts.append(_p("apron_downpipe_%s_%d" % (tag, k),
                            kit.disc(cx, yc, -16.9, -9.6, 0.5, 8),
                            PANEL if k == 0 else LIGHT, 0.0))
            x0, x1 = sx(side, 33.95, 34.98)
            for j, z in enumerate((-14.3, -11.5)):
                parts.append(oct_box(x0, x1, yc - 0.68, yc + 0.68,
                                     z, z + 0.8, HULL, bevel=0.04,
                                     name="apron_downband_%s_%d_%d" % (tag, k, j)))
            # deck horizontal conduit outward
            x0, x1 = sx(side, 34.75, 47.0)
            parts.append(oct_box(x0, x1, yc - 0.72, yc + 0.72, -16.55, -15.35,
                                 LIGHT if k == 0 else PANEL, bevel=0.06,
                                 name="apron_deckpipe_%s_%d" % (tag, k)))
            for j, px in enumerate((37.5, 42.0, 46.2)):
                x0, x1 = sx(side, px - 0.7, px + 0.7)
                parts.append(oct_box(x0, x1, yc - 1.1, yc + 1.1, -16.92, -15.9,
                                     HULL, bevel=0.05,
                                     name="apron_deckclamp_%s_%d_%d" % (tag, k, j)))
    for sy in (-1, 1):
        tag = "f" if sy > 0 else "b"
        y1 = sy * 49.5
        y2 = sy * 50.7
        parts.append(pipe_x(y1, -9.52, -19.0, 19.0, 0.5, LIGHT,
                            "apron_fpipe_%s_a" % tag))
        parts.append(pipe_x(y2, -9.62, -19.0, 19.0, 0.4, PANEL,
                            "apron_fpipe_%s_b" % tag))
        cy0, cy1 = (49.0, 51.2) if sy > 0 else (-51.2, -49.0)
        for k, xc in enumerate((-15.0, -5.0, 5.0, 15.0)):
            parts.append(oct_box(xc - 0.55, xc + 0.55, cy0, cy1,
                                 -10.32, -9.86, HULL, bevel=0.04,
                                 name="apron_fpipe_clamp_%s_%d" % (tag, k)))
        for k, xc in enumerate((-17.8, 17.8)):
            parts.append(oct_box(xc - 1.5, xc + 1.5, sy * 49.5 - 2.8,
                                 sy * 49.5 + 2.8, -10.32, -8.95,
                                 PANEL, bevel=0.06,
                                 name="apron_fbox_%s_%d" % (tag, k)))
            parts.append(oct_box(xc - 1.0, xc + 1.0, sy * 49.5 - 2.3,
                                 sy * 49.5 + 2.3, -9.0, -8.56,
                                 ACCENT, bevel=0.04,
                                 name="apron_fboxtab_%s_%d" % (tag, k)))

def _apron_ramps(parts):
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x_in = side * 34.0
        x_out = side * 47.5
        parts.append(ramp((x_in, 0.0, -10.2), (x_out, 0.0, -16.50),
                          8.0, 0.7, HULL, bevel=0.08,
                          name="apron_ramp_side_" + tag))
        for k, dy in enumerate((-7.15, 7.15)):
            parts.append(ramp((side * 34.1, dy, -10.13),
                              (side * 47.35, dy, -16.43),
                              0.28, 0.06, ACCENT, bevel=0.0,
                              name="apron_ramp_se_%s_%d" % (tag, k)))
        for k, x0 in enumerate((38.6, 42.2)):
            xa = side * x0
            xb = side * (x0 + 0.9)
            za = -10.2 - (abs(x0) - 34.0) * (6.3 / 13.5) + 0.06
            zb = -10.2 - (abs(x0) + 0.9 - 34.0) * (6.3 / 13.5) + 0.06
            parts.append(ramp((xa, 0.0, za), (xb, 0.0, zb),
                              6.7, 0.05, LIGHT, bevel=0.0,
                              name="apron_ramp_sb_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 41.4, 44.6)
        parts.append(oct_box(x0, x1, -6.4, 6.4, -16.9, -15.55, PANEL,
                             bevel=0.08, name="apron_ramp_pier_" + tag))
    for sy in (-1, 1):
        tag = "f" if sy > 0 else "b"
        y_in = sy * 55.4
        y_out = sy * 71.5
        parts.append(ramp((0.0, y_in, -10.24), (0.0, y_out, -16.50),
                          8.0, 0.7, HULL, bevel=0.08,
                          name="apron_ramp_fb_" + tag))
        for k, dx in enumerate((-7.15, 7.15)):
            parts.append(ramp((dx, sy * 55.5, -10.17),
                              (dx, sy * 71.35, -16.43),
                              0.28, 0.06, ACCENT, bevel=0.0,
                              name="apron_ramp_fe_%s_%d" % (tag, k)))
        for k, y0 in enumerate((59.0, 63.4)):
            ya = sy * y0
            yb = sy * (y0 + 0.9)
            za = -10.24 - (abs(y0) - 55.4) * (6.26 / 16.1) + 0.06
            zb = -10.24 - (abs(y0) + 0.9 - 55.4) * (6.26 / 16.1) + 0.06
            parts.append(ramp((0.0, ya, za), (0.0, yb, zb),
                              6.7, 0.05, ACCENT, bevel=0.0,
                              name="apron_ramp_fb_bar_%s_%d" % (tag, k)))
        ya, yb = (sy * 62.0, sy * 65.0) if sy > 0 else (sy * 65.0, sy * 62.0)
        parts.append(oct_box(-6.3, 6.3, ya, yb, -16.9, -14.7, PANEL,
                             bevel=0.08, name="apron_ramp_fb_pier_" + tag))


def _apron_frame(parts):
    # four corner towers on the ring corners
    for sx_ in (-1, 1):
        for sy_ in (-1, 1):
            cx = sx_ * 31.0
            cy = sy_ * 46.0
            tag = "%s%s" % ("p" if sx_ > 0 else "s", "f" if sy_ > 0 else "b")
            parts.append(oct_box(cx - 1.9, cx + 1.9, cy - 1.9, cy + 1.9,
                                 -10.34, -2.6, HULL, bevel=0.10,
                                 name="apron_twr_base_" + tag))
            parts.append(oct_box(cx - 1.25, cx + 1.25, cy - 1.25, cy + 1.25,
                                 -2.75, 24.8, HULL, bevel=0.09,
                                 name="apron_twr_col_" + tag))
            for k, (za, zb) in enumerate(((-1.5, -0.4), (4.8, 5.9),
                                          (11.1, 12.2), (17.4, 18.5))):
                parts.append(oct_box(cx - 1.48, cx + 1.48, cy - 1.48, cy + 1.48,
                                     za, zb, LIGHT, bevel=0.05,
                                     name="apron_twr_band_%s_%d" % (tag, k)))
            parts.append(bar((cx - 1.75, cy, -1.5), (cx + 1.75, cy, 7.5),
                             0.3, 0.28, HULL, bevel=0.03,
                             name="apron_twr_br_a_" + tag))
            parts.append(bar((cx + 1.75, cy, 8.5), (cx - 1.75, cy, 17.5),
                             0.3, 0.28, HULL, bevel=0.03,
                             name="apron_twr_br_b_" + tag))
            parts.append(oct_box(cx - 2.05, cx + 2.05, cy - 2.05, cy + 2.05,
                                 24.55, 25.9, PANEL, bevel=0.08,
                                 name="apron_twr_cap_" + tag))
    # top portal trusses along X at y = +/-46
    for sy in (-1, 1):
        tag = "f" if sy > 0 else "b"
        yc = sy * 46.0
        parts.append(oct_box(-32.4, 32.4, yc - 1.3, yc + 1.3, 23.2, 25.8,
                             HULL, bevel=0.10,
                             name="apron_truss_x_" + tag))
        parts.append(oct_box(-31.8, 31.8, yc - 0.8, yc + 0.8, 21.6, 22.35,
                             LIGHT, bevel=0.06,
                             name="apron_truss_x_low_" + tag))
        for k in range(4):
            xa = -28.0 + k * 14.0
            xb = xa + 14.0
            if k % 2 == 0:
                p0, p1 = (xa, yc, 21.9), (xb, yc, 25.3)
            else:
                p0, p1 = (xb, yc, 21.9), (xa, yc, 25.3)
            yk = yc + (0.14 if k % 2 else 0.0)
            parts.append(bar((p0[0], yk, p0[2]), (p1[0], yk, p1[2]),
                             0.34, 0.3, LIGHT, bevel=0.03,
                             name="apron_truss_x_web_%s_%d" % (tag, k)))
    # top portal trusses along Y at x = +/-31
    for sx_ in (-1, 1):
        tag = "p" if sx_ > 0 else "s"
        xc = sx_ * 31.0
        x0, x1 = sx(sx_, 29.8, 32.2)
        parts.append(oct_box(x0, x1, -46.9, 46.9, 23.3, 25.75, HULL,
                             bevel=0.10, name="apron_truss_y_" + tag))
        x0, x1 = sx(sx_, 30.0, 32.0)
        parts.append(oct_box(x0, x1, -46.5, 46.5, 21.75, 22.45, LIGHT,
                             bevel=0.06, name="apron_truss_y_low_" + tag))
        for k in range(4):
            ya = -38.0 + k * 19.0
            yb = ya + 19.0
            if k % 2 == 0:
                p0, p1 = (xc, ya, 21.95), (xc, yb, 25.25)
            else:
                p0, p1 = (xc, yb, 21.95), (xc, ya, 25.25)
            xk = xc + (0.14 if k % 2 else 0.0)
            parts.append(bar((xk, p0[1], p0[2]), (xk, p1[1], p1[2]),
                             0.34, 0.3, LIGHT, bevel=0.03,
                             name="apron_truss_y_web_%s_%d" % (tag, k)))


def _apron_hanging(parts):
    # floodlight clusters under the top frame
    for sy in (-1, 1):
        tag = "f" if sy > 0 else "b"
        yc = sy * 46.0
        for k, cx in enumerate((-12.0, 12.0)):
            parts.append(oct_box(cx - 2.4, cx + 2.4, yc - 2.1, yc + 2.1,
                                 19.8, 21.35, PANEL, bevel=0.06,
                                 name="apron_lamp_%s_%d" % (tag, k)))
            parts.append(oct_box(cx - 2.0, cx + 2.0, yc - 1.75, yc + 1.75,
                                 19.5, 19.85, LIGHT, bevel=0.04,
                                 name="apron_lamp_lens_%s_%d" % (tag, k)))
            parts.append(oct_box(cx - 0.55, cx + 0.55, yc - 0.6, yc + 0.6,
                                 21.3, 21.9, HULL, bevel=0.04,
                                 name="apron_lamp_brk_%s_%d" % (tag, k)))
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        cx = side * 31.0
        for k, cy in enumerate((0.0,)):
            x0, x1 = sx(side, 29.0, 33.0)
            parts.append(oct_box(x0, x1, cy - 2.4, cy + 2.4, 19.8, 21.35,
                                 PANEL, bevel=0.06,
                                 name="apron_lamp_s_" + tag))
            x0, x1 = sx(side, 29.4, 32.6)
            parts.append(oct_box(x0, x1, cy - 2.0, cy + 2.0, 19.5, 19.85,
                                 LIGHT, bevel=0.04,
                                 name="apron_lamp_s_lens_" + tag))
            x0, x1 = sx(side, 30.45, 31.55)
            parts.append(oct_box(x0, x1, cy - 0.6, cy + 0.6, 21.3, 21.9,
                                 HULL, bevel=0.04,
                                 name="apron_lamp_s_brk_" + tag))
    # winch + hook on the front truss
    parts.append(oct_box(-2.2, 2.2, 45.0, 47.0, 18.4, 21.4, PANEL,
                         bevel=0.08, name="apron_winch_body"))
    parts.append(_p("apron_winch_drum",
                    kit.bell(0.0, 19.0, 44.85, 47.15, 1.1, 1.1, 8),
                    LIGHT, 0.0))
    for side in (-1, 1):
        xa = side * 0.32 - 0.12
        xb = side * 0.32 + 0.12
        parts.append(oct_box(xa, xb, 45.88, 46.12, 12.6, 18.6, HULL,
                             bevel=0.0, name="apron_winch_cable_%d" % side))
    parts.append(oct_box(-1.3, 1.3, 45.1, 46.9, 11.4, 12.7, PANEL,
                         bevel=0.06, name="apron_winch_hook"))
    for side in (-1, 1):
        xa = side * 0.72 - 0.28
        xb = side * 0.72 + 0.28
        parts.append(oct_box(xa, xb, 45.5, 46.5, 11.0, 11.5, ACCENT,
                             bevel=0.04,
                             name="apron_winch_claw_%d" % side))
    # cable drums on the side top beams
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, 30.2, 31.8)
        parts.append(oct_box(x0, x1, 24.0, 30.0, 18.2, 21.5, HULL,
                             bevel=0.07, name="apron_drum_frame_" + tag))
        parts.append(_p("apron_drum_" + tag,
                        kit.bell(side * 31.0, 19.0, 24.6, 29.4, 1.5, 1.5, 8),
                        PANEL, 0.0))
        # hanging hoses down to the table wings
        for k, yc in enumerate((-18.0, 18.0)):
            parts.append(bar((side * 30.6, yc, 21.95),
                             (side * 19.05, yc, -4.6),
                             0.24, 0.24, PANEL, bevel=0.02,
                             name="apron_hose_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 19.0, 19.7)
            parts.append(oct_box(x0, x1, yc - 0.9, yc + 0.9, -5.75, -4.4,
                                 HULL, bevel=0.04,
                                 name="apron_hose_clamp_%s_%d" % (tag, k)))


def _apron_props(parts):
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        # utility tank on the ring top
        tx = side * 26.9
        parts.append(_p("apron_tank_" + tag,
                        kit.bell(tx, -8.95, 29.8, 34.2, 1.15, 1.15, 8),
                        LIGHT, 0.04))
        for k, yc in enumerate((31.0, 33.2)):
            parts.append(_p("apron_tank_band_%s_%d" % (tag, k),
                            kit.bell(tx, -8.95, yc - 0.22, yc + 0.22,
                                     1.32, 1.32, 8), HULL, 0.03))
        for k, yc in enumerate((30.4, 32.6)):
            x0, x1 = sx(side, 25.7, 28.1)
            parts.append(oct_box(x0, x1, yc, yc + 1.0, -10.3, -9.0,
                                 PANEL, bevel=0.05,
                                 name="apron_tank_saddle_%s_%d" % (tag, k)))
        # power cabinet on the ring top
        x0, x1 = sx(side, 25.8, 28.3)
        parts.append(oct_box(x0, x1, -36.2, -32.6, -10.3, -7.0, PANEL,
                             bevel=0.07, name="apron_cab_" + tag))
        x0, x1 = sx(side, 25.9, 28.2)
        parts.append(oct_box(x0, x1, -36.1, -32.7, -7.12, -6.4, HULL,
                             bevel=0.06, name="apron_cab_top_" + tag))
        x0, x1 = sx(side, 25.45, 25.85)
        parts.append(oct_box(x0, x1, -35.4, -33.4, -9.1, -7.6, LIGHT,
                             bevel=0.04, name="apron_cab_pane_" + tag))
        x0, x1 = sx(side, 25.34, 25.5)
        parts.append(oct_box(x0, x1, -35.3, -34.6, -8.6, -8.0, ACCENT,
                             bevel=0.03, name="apron_cab_tab_" + tag))
        # flatbed trolley on deck beside the side ramp
        x0, x1 = sx(side, 48.0, 54.5)
        parts.append(oct_box(x0, x1, 12.0, 17.5, -16.86, -15.0, PANEL,
                             bevel=0.08, name="apron_trolley_" + tag))
        x0, x1 = sx(side, 48.4, 54.1)
        parts.append(oct_box(x0, x1, 12.4, 17.1, -15.05, -14.55, HULL,
                             bevel=0.06, name="apron_trolley_deck_" + tag))
        for k, yc in enumerate((12.45, 16.55)):
            x0, x1 = sx(side, 48.05, 54.45)
            parts.append(oct_box(x0, x1, yc - 0.25, yc + 0.25, -15.1, -14.4,
                                 ACCENT, bevel=0.03,
                                 name="apron_trolley_tab_%s_%d" % (tag, k)))
    # spare part boxes on the front ring top
    for k, xc in enumerate((-16.5, 16.5)):
        parts.append(oct_box(xc - 1.8, xc + 1.8, 42.5, 46.5, -10.34, -7.9,
                             HULL, bevel=0.07,
                             name="apron_box_%d" % k))
        parts.append(oct_box(xc - 1.6, xc + 1.6, 42.7, 46.3, -7.95, -7.3,
                             PANEL, bevel=0.06,
                             name="apron_box_lid_%d" % k))
        parts.append(oct_box(xc - 1.88, xc + 1.88, 44.1, 44.9, -9.2, -8.5,
                             ACCENT, bevel=0.04,
                             name="apron_box_band_%d" % k))
    # flatbed trolley on the front ring top
    parts.append(oct_box(-10.0, -4.0, 40.5, 46.0, -10.28, -9.1, PANEL,
                         bevel=0.06, name="apron_trolley_f_body"))
    parts.append(oct_box(-9.6, -4.4, 40.9, 45.6, -9.15, -8.75, HULL,
                         bevel=0.05, name="apron_trolley_f_deck"))
    for k, yc in enumerate((40.9, 45.0)):
        parts.append(oct_box(-9.9, -4.1, yc - 0.3, yc + 0.3, -9.2, -8.5,
                             ACCENT, bevel=0.03,
                             name="apron_trolley_f_tab_%d" % k))
    # trench covers flanking the ramps
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, 10.5, 14.5)
        parts.append(oct_box(x0, x1, 57.5, 70.0, -16.90, -16.68, PANEL,
                             bevel=0.04, name="apron_trench_f_" + tag))
        x0, x1 = sx(side, 11.2, 13.8)
        parts.append(oct_box(x0, x1, 58.2, 69.3, -16.72, -16.60, LIGHT,
                             bevel=0.03, name="apron_trench_f_in_" + tag))
        for k, (ya, yb) in enumerate(((10.4, 13.4), (-13.4, -10.4))):
            x0, x1 = sx(side, 35.5, 47.0)
            parts.append(oct_box(x0, x1, ya, yb, -16.90, -16.52, PANEL,
                                 bevel=0.04,
                                 name="apron_trench_s_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 36.4, 46.1)
            parts.append(oct_box(x0, x1, ya + 0.8, yb - 0.8, -16.54, -16.42,
                                 LIGHT, bevel=0.03,
                                 name="apron_trench_s_in_%s_%d" % (tag, k)))


def _apron_markings(parts):
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, 34.3, 49.0)
        for k, (ya, yb) in enumerate(((9.4, 10.0), (-10.0, -9.4))):
            parts.append(oct_box(x0, x1, ya, yb, -16.90, -16.50, ACCENT,
                                 bevel=0.0,
                                 name="apron_land_line_%s_%d" % (tag, k)))
        for k, (xa, xb) in enumerate(((34.2, 42.0),)):
            x0, x1 = sx(side, xa, xb)
            y0, y1 = (56.2, 57.0)
            parts.append(oct_box(x0, x1, y0, y1, -16.90, -16.58, ACCENT,
                                 bevel=0.0,
                                 name="apron_corner_mark_a_%s" % tag))
            x0, x1 = sx(side, 34.15, 34.85)
            ya, yb = (55.9, 63.0)
            parts.append(oct_box(x0, x1, ya, yb, -16.89, -16.60, ACCENT,
                                 bevel=0.0,
                                 name="apron_corner_mark_b_%s" % tag))
            x0, x1 = sx(side, 34.2, 42.0)
            y0, y1 = (-57.0, -56.2)
            parts.append(oct_box(x0, x1, y0, y1, -16.96, -16.50, ACCENT,
                                 bevel=0.0,
                                 name="apron_corner_mark_c_%s" % tag))
            x0, x1 = sx(side, 34.15, 34.85)
            ya, yb = (-63.0, -55.9)
            parts.append(oct_box(x0, x1, ya, yb, -16.91, -16.62, ACCENT,
                                 bevel=0.0,
                                 name="apron_corner_mark_d_%s" % tag))
        for k in range(3):
            xc = side * (15.5 + k * 2.6)
            yc = 59.2 + k * 2.4
            zc = -16.74 + 0.02 * k
            parts.append(bar((xc, yc, zc), (xc + side * 3.6, yc + 3.4, zc),
                             0.42, 0.13, ACCENT, bevel=0.0,
                             name="apron_hazard_%s_%d" % (tag, k)))
    # chevrons pointing at the front ramp landing
    for k, yc in enumerate((75.0, 79.0)):
        parts.append(bar((-6.0, yc + 2.0, -16.71), (0.0, yc - 1.2, -16.71),
                         0.36, 0.13, ACCENT, bevel=0.0,
                         name="apron_chev_a_%d" % k))
        parts.append(bar((6.0, yc + 2.0, -16.73), (0.0, yc - 1.2, -16.73),
                         0.36, 0.13, ACCENT, bevel=0.0,
                         name="apron_chev_b_%d" % k))
    # chevrons on the ring top before the front ramp
    for k, yc in enumerate((52.2, 53.8)):
        za = -10.04 - 0.03 * (2 * k)
        zb = -10.04 - 0.03 * (2 * k + 1)
        parts.append(bar((-4.4, yc - 0.8, za), (0.0, yc + 1.0, za),
                         0.28, 0.055, ACCENT, bevel=0.0,
                         name="apron_rchev_a_%d" % k))
        parts.append(bar((4.4, yc - 0.8, zb), (0.0, yc + 1.0, zb),
                         0.28, 0.055, ACCENT, bevel=0.0,
                         name="apron_rchev_b_%d" % k))


def apron_module():
    parts = []
    _apron_ring(parts)
    _apron_braces(parts)
    _apron_pipes(parts)
    _apron_ramps(parts)
    _apron_frame(parts)
    _apron_hanging(parts)
    _apron_props(parts)
    _apron_markings(parts)
    return parts


# ------------------------------------------------------------------ berth --

def berth_module():
    parts = []
    # central pedestal inside the clear column: top stays at z <= -7.02
    parts.append(oct_box(-9.4, 9.4, -15.6, 15.6, -16.86, -7.6, PANEL,
                         bevel=0.07, name="ped_base"))
    parts.append(oct_box(-8.9, 8.9, -15.1, 15.1, -7.7, -7.34, HULL,
                         bevel=0.06, name="ped_step"))
    parts.append(oct_box(-8.4, 8.4, -14.6, 14.6, -7.44, -7.08, HULL,
                         bevel=0.05, name="ped_deck"))
    parts.append(oct_box(-3.2, 3.2, -13.6, 13.6, -7.16, -7.04, PANEL,
                         bevel=0.03, name="ped_channel"))
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, 4.0, 5.0)
        parts.append(oct_box(x0, x1, -13.2, 13.2, -7.12, -7.06, LIGHT,
                             bevel=0.02, name="ped_rail_" + tag))
        x0, x1 = sx(side, 8.7, 9.35)
        parts.append(oct_box(x0, x1, -15.0, 15.0, -7.65, -7.2, LIGHT,
                             bevel=0.03, name="ped_edge_" + tag))
        for k, (cx, cy) in enumerate(((7.2, 13.6), (7.2, -13.6))):
            x0, x1 = sx(side, cx - 1.4, cx + 1.4)
            parts.append(oct_box(x0, x1, cy - 0.35, cy + 0.35, -7.3, -7.06,
                                 ACCENT, bevel=0.015,
                                 name="ped_corner_%s_%d" % (tag, k)))
            x0, x1 = sx(side, cx - 0.35, cx + 0.35)
            ya = cy - side * 1.4
            parts.append(oct_box(x0, x1, ya, cy, -7.29, -7.03,
                                 ACCENT, bevel=0.015,
                                 name="ped_corner_b_%s_%d" % (tag, k)))
    for i, yc in enumerate((-11.0, -5.5, 0.0, 5.5, 11.0)):
        parts.append(oct_box(-0.28, 0.28, yc - 1.6, yc + 1.6, -7.1, -7.02,
                             ACCENT, bevel=0.0, name="ped_dash_%d" % i))

    # raised berth table wings (top z = -5.4) outside the clear column
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, 10.8, 20.0)
        parts.append(oct_box(x0, x1, -30.0, 30.0, -16.86, -9.6, PANEL,
                             bevel=0.07, name="table_base_" + tag))
        x0, x1 = sx(side, 10.6, 19.4)
        parts.append(oct_box(x0, x1, -29.4, 29.4, -9.7, -5.62, HULL,
                             bevel=0.07, name="table_body_" + tag))
        for k, (ya, yb) in enumerate(((-28.6, -14.9), (-13.7, -0.3),
                                      (1.1, 13.5), (14.9, 28.6))):
            x0, x1 = sx(side, 11.2, 18.8)
            parts.append(oct_box(x0, x1, ya, yb, -5.7, -5.4,
                                 LIGHT if k % 2 == 0 else PANEL,
                                 bevel=0.04,
                                 name="table_top_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 10.42, 10.74)
        parts.append(oct_box(x0, x1, -29.2, 29.2, -5.5, -5.28, ACCENT,
                             bevel=0.02, name="table_edge_" + tag))
        x0, x1 = sx(side, 18.95, 19.35)
        parts.append(oct_box(x0, x1, -29.2, 29.2, -5.56, -5.26, LIGHT,
                             bevel=0.02, name="table_outer_edge_" + tag))
        for k, yc in enumerate((-24.0, -12.0, 0.0, 12.0, 24.0)):
            x0, x1 = sx(side, 19.15, 20.12)
            parts.append(oct_box(x0, x1, yc - 0.62, yc + 0.62,
                                 -16.4, -5.5, PANEL, bevel=0.05,
                                 name="table_buttress_%s_%d" % (tag, k)))


    # fore and aft platform wings (top z = -5.8) outside |y| <= 16
    for side in (-1, 1):
        tag = "f" if side > 0 else "a"
        y0, y1 = (16.4, 32.2) if side > 0 else (-32.2, -16.4)
        parts.append(oct_box(-10.2, 10.2, y0, y1, -16.86, -9.4, PANEL,
                             bevel=0.07, name="wing_base_" + tag))
        parts.append(oct_box(-9.8, 9.8, y0 + 0.2, y1 - 0.6, -9.5, -6.02,
                             HULL, bevel=0.06, name="wing_body_" + tag))
        parts.append(oct_box(-9.2, 9.2, y0 + 0.6, y1 - 1.0, -6.1, -5.8,
                             PANEL, bevel=0.04, name="wing_top_" + tag))
        for k, x in enumerate((-8.3, 8.3)):
            parts.append(oct_box(x - 0.36, x + 0.36, y0 + 0.8, y1 - 1.2,
                                 -6.16, -5.72, LIGHT, bevel=0.025,
                                 name="wing_edge_%s_%d" % (tag, k)))
        for k in range(3):
            yc = y0 + 3.4 + k * 4.6 if side > 0 else y1 - 3.4 - k * 4.6
            parts.append(oct_box(-0.3, 0.3, yc - 1.4, yc + 1.4,
                                 -5.86, -5.74, ACCENT, bevel=0.0,
                                 name="wing_dash_%s_%d" % (tag, k)))
        yf = y0 if side > 0 else y1
        for k, x in enumerate((-6.4, -2.1, 2.1, 6.4)):
            parts.append(oct_box(x - 0.9, x + 0.9, yf - 0.05, yf + 0.35,
                                 -7.2, -6.2, ACCENT, bevel=0.02,
                                 name="wing_warn_%s_%d" % (tag, k)))

    # symmetric mooring / clamp arms on both table wings
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for i, yc in enumerate((-22.0, -8.0, 8.0, 22.0)):
            x0, x1 = sx(side, 13.4, 17.6)
            parts.append(oct_box(x0, x1, yc - 1.9, yc + 1.9, -5.5, 2.6,
                                 HULL, bevel=0.07,
                                 name="arm_tower_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 13.0, 18.0)
            parts.append(oct_box(x0, x1, yc - 2.1, yc + 2.1, 2.55, 3.2,
                                 PANEL, bevel=0.06,
                                 name="arm_cap_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 13.0, 14.8)
            parts.append(oct_box(x0, x1, yc - 1.2, yc + 1.2, 3.1, 4.5,
                                 HULL, bevel=0.06,
                                 name="arm_pivot_%s_%d" % (tag, i)))
            parts.append(bar((side * 14.3, yc, 3.5), (side * 11.2, yc, 1.9),
                             1.05, 0.8, HULL, bevel=0.04,
                             name="arm_boom_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 10.55, 11.8)
            parts.append(oct_box(x0, x1, yc - 1.3, yc + 1.3, 0.9, 2.5,
                                 PANEL, bevel=0.06,
                                 name="arm_head_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 10.45, 11.25)
            parts.append(oct_box(x0, x1, yc - 0.9, yc + 0.9, 0.35, 1.55,
                                 ACCENT, bevel=0.05,
                                 name="arm_jaw_%s_%d" % (tag, i)))
            parts.append(bar((side * 14.4, yc, -5.3), (side * 11.6, yc, 1.25),
                             0.36, 0.32, LIGHT, bevel=0.025,
                             name="arm_strut_%s_%d" % (tag, i)))

    # umbilical masts with inward booms
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for i, yc in enumerate((-14.8, 14.8)):
            x0, x1 = sx(side, 15.0, 18.2)
            parts.append(oct_box(x0, x1, yc - 1.2, yc + 1.2, -5.5, 5.8,
                                 PANEL, bevel=0.06,
                                 name="umb_pylon_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 13.6, 16.6)
            parts.append(oct_box(x0, x1, yc - 0.95, yc + 0.95, 5.55, 6.55,
                                 HULL, bevel=0.05,
                                 name="umb_head_%s_%d" % (tag, i)))
            parts.append(bar((side * 15.6, yc, 5.7), (side * 11.3, yc, 4.4),
                             0.5, 0.42, LIGHT, bevel=0.03,
                             name="umb_boom_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 10.6, 11.45)
            parts.append(oct_box(x0, x1, yc - 0.68, yc + 0.68, 3.85, 4.85,
                                 ACCENT, bevel=0.04,
                                 name="umb_plug_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 14.6, 18.6)
            parts.append(oct_box(x0, x1, yc - 1.35, yc + 1.35, -5.55, -4.9,
                                 HULL, bevel=0.04,
                                 name="umb_foot_%s_%d" % (tag, i)))
    return parts


# ------------------------------------------------------------------ walls --

def _rib(parts, side):
    tag = "p" if side > 0 else "s"
    for i, yc in enumerate(RIBS):
        x0, x1 = sx(side, 133.8, 141.2)
        parts.append(oct_box(x0, x1, yc - 2.6, yc + 2.6, -16.9, 66.3,
                             HULL, bevel=0.14,
                             name="rib_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 132.4, 134.0)
        parts.append(oct_box(x0, x1, yc - 1.1, yc + 1.1, -12.0, 63.5,
                             LIGHT, bevel=0.06,
                             name="rib_strip_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 130.2, 141.13)
        parts.append(oct_box(x0, x1, yc - 5.0, yc + 5.0, -16.94, -9.8,
                             PANEL, bevel=0.10,
                             name="rib_plinth_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 129.6, 130.5)
        parts.append(oct_box(x0, x1, yc - 2.6, yc + 2.6, -14.6, -11.4,
                             ACCENT, bevel=0.05,
                             name="rib_base_tab_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 131.6, 141.17)
        parts.append(oct_box(x0, x1, yc - 4.6, yc + 4.6, 57.0, 66.25,
                             HULL, bevel=0.10,
                             name="rib_bracket_%s_%d" % (tag, i)))
        parts.append(bar((side * 135.5, yc + 2.6, 40.0),
                         (side * 139.5, yc + 13.5, 55.5),
                         1.0, 0.8, HULL, bevel=0.05,
                         name="rib_brace_a_%s_%d" % (tag, i)))
        parts.append(bar((side * 135.5, yc - 2.6, 40.0),
                         (side * 139.5, yc - 13.5, 55.5),
                         1.0, 0.8, HULL, bevel=0.05,
                         name="rib_brace_b_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 132.1, 132.7)
        parts.append(oct_box(x0, x1, yc - 1.7, yc + 1.7, 28.0, 33.5,
                             ACCENT, bevel=0.05,
                             name="rib_mark_%s_%d" % (tag, i)))


def _bay_walls(parts, side):
    tag = "p" if side > 0 else "s"
    for idx, c in enumerate(BAYS):
        mat_a = HULL if idx % 2 == 0 else PANEL
        mat_b = PANEL if idx % 2 == 0 else HULL
        x0, x1 = sx(side, 140.2, 141.14)
        parts.append(oct_box(x0, x1, c - 16.5, c + 16.5, -14.5, -10.5,
                             mat_a, bevel=0.08,
                             name="bay_low_%s_%d" % (tag, idx)))
        x0, x1 = sx(side, 139.9, 141.16)
        parts.append(oct_box(x0, x1, c - 16.5, c + 16.5, 20.0, 33.0,
                             mat_b, bevel=0.08,
                             name="bay_mid_%s_%d" % (tag, idx)))
        x0, x1 = sx(side, 139.8, 141.18)
        parts.append(oct_box(x0, x1, c - 16.5, c + 16.5, 38.5, 55.0,
                             mat_a, bevel=0.08,
                             name="bay_up_%s_%d" % (tag, idx)))
        if idx in (1, 4, 7, 9):
            x0, x1 = sx(side, 139.4, 139.95)
            parts.append(oct_box(x0, x1, c - 2.0, c + 2.0, 20.5, 32.5,
                                 ACCENT, bevel=0.05,
                                 name="bay_stripe_%s_%d" % (tag, idx)))
        if idx in (0, 3, 6, 10):
            x0, x1 = sx(side, 139.45, 139.95)
            parts.append(oct_box(x0, x1, c - 11.0, c + 11.0, 39.5, 41.9,
                                 ACCENT, bevel=0.05,
                                 name="bay_warn_%s_%d" % (tag, idx)))
        if idx in (0, 2, 5, 8, 10):
            x0, x1 = sx(side, 139.5, 139.92)
            parts.append(oct_box(x0, x1, c - 0.9, c + 0.9, 42.5, 53.5,
                                 LIGHT, bevel=0.04,
                                 name="bay_light_%s_%d" % (tag, idx)))
        if idx in (2, 6, 9):
            x0, x1 = sx(side, 139.3, 139.98)
            parts.append(oct_box(x0, x1, c - 9.0, c + 3.0, 42.0, 48.5,
                                 PANEL, bevel=0.05,
                                 name="bay_vent_%s_%d" % (tag, idx)))
            for k in range(2):
                z = 43.0 + k * 2.2
                x0, x1 = sx(side, 139.05, 139.4)
                parts.append(oct_box(x0, x1, c - 8.0, c + 2.0, z, z + 1.0,
                                     LIGHT, bevel=0.0,
                                     name="bay_slat_%s_%d_%d" % (tag, idx, k)))


def _catwalks(parts, side):
    tag = "p" if side > 0 else "s"
    levels = ((CAT_A, 124.0), (CAT_B, 126.0), (CAT_C, 128.0))
    for li, (top, x_in) in enumerate(levels):
        tagl = "%s_%d" % (tag, li)
        x0, x1 = sx(side, x_in, 140.6)
        parts.append(oct_box(x0, x1, -235.0, 235.0, top - 0.7, top, LIGHT,
                             bevel=0.08, name="cat_deck_" + tagl))
        x0, x1 = sx(side, x_in - 0.45, x_in + 0.5)
        parts.append(oct_box(x0, x1, -234.8, 234.8, top - 0.85, top + 0.1,
                             HULL, bevel=0.06, name="cat_fascia_" + tagl))
        x0, x1 = sx(side, x_in - 0.3, x_in + 0.16)
        parts.append(oct_box(x0, x1, -235.0, 235.0, top + 4.2, top + 4.9,
                             LIGHT, bevel=0.05, name="cat_rail_" + tagl))
        x0, x1 = sx(side, x_in - 0.17, x_in + 0.23)
        parts.append(oct_box(x0, x1, -235.0, 235.0, top + 2.05, top + 2.5,
                             LIGHT, bevel=0.04, name="cat_midrail_" + tagl))
        for i, yc in enumerate(RIBS):
            x0, x1 = sx(side, x_in - 0.2, x_in + 0.28)
            parts.append(oct_box(x0, x1, yc - 0.35, yc + 0.35,
                                 top - 0.08, top + 4.55, LIGHT, bevel=0.04,
                                 name="cat_post_%s_%d" % (tagl, i)))
        for i, yc in enumerate(RIBS[0::2]):
            parts.append(bar((side * 140.8, yc, top - 4.4),
                             (side * (x_in + 0.8), yc, top - 0.9),
                             0.75, 0.65, HULL, bevel=0.05,
                             name="cat_bracket_%s_%d" % (tagl, i)))


def _stairs(parts, side):
    tag = "p" if side > 0 else "s"
    flights = ((-190.0, -146.0, -16.8, CAT_A, 125.5),
               (-60.0, -16.0, CAT_A, CAT_B, 127.5),
               (120.0, 164.0, CAT_B, CAT_C, 129.2))
    for fi, (ya, yb, za, zb, x_in) in enumerate(flights):
        tagf = "%s_%d" % (tag, fi)
        for k, (dx, dy) in enumerate(((0.2, -1.6), (0.8, 1.6))):
            parts.append(bar((side * (x_in + dx), ya + dy, za + 0.3),
                             (side * (x_in + dx), yb + dy, zb + 0.3),
                             0.6, 0.85, LIGHT, bevel=0.05,
                             name="stair_string_%s_%d" % (tagf, k)))
        for k in range(7):
            t = (k + 0.5) / 7.0
            y = ya + t * (yb - ya)
            z = za + t * (zb - za)
            x0, x1 = sx(side, x_in + 1.0, 140.2)
            parts.append(oct_box(x0, x1, y - 1.35, y + 1.35, z - 0.45, z + 0.45,
                                 HULL, bevel=0.05,
                                 name="stair_step_%s_%d" % (tagf, k)))
        parts.append(bar((side * (x_in + 0.2), ya, za + 4.6),
                         (side * (x_in + 0.2), yb, zb + 4.6),
                         0.28, 0.45, LIGHT, bevel=0.04,
                         name="stair_hand_" + tagf))


def _wall_services(parts, side):
    tag = "p" if side > 0 else "s"
    runs = ((138.8, 45.0, 1.4, LIGHT, -237.4, 237.0),
            (138.6, 48.4, 1.1, PANEL, -236.8, 237.4),
            (136.6, 45.4, 1.2, LIGHT, -237.1, 236.92),
            (135.8, 48.0, 0.9, PANEL, -236.62, 237.15))
    for k, (px, pz, r, mat, ya, yb) in enumerate(runs):
        parts.append(_p("wall_pipe_%s_%d" % (tag, k),
                        kit.bell(side * px, pz, ya, yb, r, r, 8),
                        mat, 0.0))
    for i, yc in enumerate(RIBS):
        x0, x1 = sx(side, 134.4, 141.07)
        parts.append(oct_box(x0, x1, yc - 1.2, yc + 1.2, 43.0, 50.5,
                             HULL, bevel=0.08,
                             name="pipe_clamp_%s_%d" % (tag, i)))
    x0, x1 = sx(side, 136.5, 141.05)
    parts.append(oct_box(x0, x1, -235.0, 235.0, 57.5, 63.5, PANEL,
                         bevel=0.10, name="wall_duct_" + tag))
    for k, yc in enumerate((-200.0, -130.0, -60.0, 10.0, 80.0, 150.0, 210.0)):
        x0, x1 = sx(side, 135.8, 141.03)
        parts.append(oct_box(x0, x1, yc - 1.1, yc + 1.1, 56.9, 64.1,
                             HULL, bevel=0.08,
                             name="wall_duct_collar_%s_%d" % (tag, k)))


def _alcoves(parts, side):
    tag = "p" if side > 0 else "s"
    for ai, yc in enumerate((-160.0, 0.0, 160.0)):
        taga = "%s_%d" % (tag, ai)
        x0, x1 = sx(side, 136.0, 141.17)
        parts.append(oct_box(x0, x1, yc - 9.5, yc + 9.5, -16.85, 30.0,
                             PANEL, bevel=0.08, name="alc_back_" + taga))
        for k, y in enumerate((yc - 12.0, yc + 9.0)):
            x0, x1 = sx(side, 128.5, 141.15)
            parts.append(oct_box(x0, x1, y, y + 3.0, -16.9, 33.5, HULL,
                                 bevel=0.12,
                                 name="alc_col_%s_%d" % (taga, k)))
        x0, x1 = sx(side, 127.5, 141.12)
        parts.append(oct_box(x0, x1, yc - 12.5, yc + 12.5, 29.9, 36.0,
                             HULL, bevel=0.10, name="alc_header_" + taga))
        for k, y in enumerate((yc - 11.4, yc + 9.2)):
            x0, x1 = sx(side, 128.1, 128.65)
            parts.append(oct_box(x0, x1, y, y + 2.2, -9.0, 28.0, LIGHT,
                                 bevel=0.05,
                                 name="alc_strip_%s_%d" % (taga, k)))
        x0, x1 = sx(side, 127.15, 127.8)
        parts.append(oct_box(x0, x1, yc - 9.0, yc + 9.0, 32.2, 34.2,
                             ACCENT, bevel=0.05,
                             name="alc_warn_" + taga))
        for k, za in enumerate((9.0, 21.0)):
            parts.append(bar((side * 137.0, yc, za), (side * 115.2, yc, za),
                             2.1, 1.1, HULL, bevel=0.08,
                             name="alc_arm_%s_%d" % (taga, k)))
            x0, x1 = sx(side, 112.6, 116.4)
            parts.append(oct_box(x0, x1, yc - 2.6, yc + 2.6, za - 3.0, za + 3.0,
                                 PANEL, bevel=0.08,
                                 name="alc_pad_%s_%d" % (taga, k)))
            x0, x1 = sx(side, 111.3, 112.9)
            parts.append(oct_box(x0, x1, yc - 1.7, yc + 1.7, za - 1.9, za + 1.9,
                                 ACCENT, bevel=0.06,
                                 name="alc_tip_%s_%d" % (taga, k)))


def _galleries(parts, side):
    tag = "p" if side > 0 else "s"
    specs = ((CAT_A, 126.2, -110.0), (CAT_B, 127.6, 80.0), (CAT_C, 129.4, 200.0))
    for gi, (top, x_in, yc) in enumerate(specs):
        tagg = "%s_%d" % (tag, gi)
        x0, x1 = sx(side, x_in, 140.45)
        parts.append(oct_box(x0, x1, yc - 9.0, yc + 9.0, top - 0.05, top + 7.2,
                             HULL, bevel=0.10, name="gal_body_" + tagg))
        x0, x1 = sx(side, x_in - 0.35, x_in + 0.1)
        parts.append(oct_box(x0, x1, yc - 7.4, yc + 7.4, top + 1.4, top + 5.7,
                             PANEL, bevel=0.07, name="gal_frame_" + tagg))
        x0, x1 = sx(side, x_in - 0.55, x_in - 0.3)
        parts.append(oct_box(x0, x1, yc - 6.6, yc + 6.6, top + 1.9, top + 5.2,
                             LIGHT, bevel=0.05, name="gal_glass_" + tagg))
        x0, x1 = sx(side, x_in - 0.3, 140.45)
        parts.append(oct_box(x0, x1, yc - 9.4, yc + 9.4, top + 7.15, top + 8.2,
                             PANEL, bevel=0.07, name="gal_roof_" + tagg))
        x0, x1 = sx(side, x_in - 0.45, x_in + 0.05)
        parts.append(oct_box(x0, x1, yc - 7.6, yc + 7.6, top + 0.5, top + 1.15,
                             ACCENT, bevel=0.05, name="gal_tab_" + tagg))


def wall_module(side):
    parts = []
    tag = "p" if side > 0 else "s"
    x0, x1 = sx(side, 139.4, 141.04)
    parts.append(oct_box(x0, x1, -236.0, 236.0, -9.5, -5.5, LIGHT,
                         bevel=0.09, name="wall_belt_lo_" + tag))
    x0, x1 = sx(side, 138.9, 141.08)
    parts.append(oct_box(x0, x1, -236.0, 236.0, 13.0, 19.0, HULL,
                         bevel=0.11, name="wall_belt_mid_" + tag))
    x0, x1 = sx(side, 139.6, 141.06)
    parts.append(oct_box(x0, x1, -236.0, 236.0, 34.0, 37.5, LIGHT,
                         bevel=0.08, name="wall_belt_up_" + tag))
    x0, x1 = sx(side, 138.8, 141.1)
    parts.append(oct_box(x0, x1, -236.0, 236.0, 56.0, 62.0, HULL,
                         bevel=0.10, name="wall_belt_top_" + tag))
    _rib(parts, side)
    _bay_walls(parts, side)
    _catwalks(parts, side)
    _stairs(parts, side)
    _wall_services(parts, side)
    _alcoves(parts, side)
    _galleries(parts, side)
    return parts


# ------------------------------------------------------------------ bridges --

def bridge_module():
    parts = []
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for bi, yc in enumerate((-140.0, 130.0)):
            tagb = "%s_%d" % (tag, bi)
            x0, x1 = sx(side, 38.0, 124.4)
            parts.append(oct_box(x0, x1, yc - 5.0, yc + 5.0, 3.28, 3.96,
                                 LIGHT, bevel=0.07, name="br_deck_" + tagb))
            for k, dy in enumerate((-5.35, 4.95)):
                x0, x1 = sx(side, 37.7, 124.6)
                parts.append(oct_box(x0, x1, yc + dy, yc + dy + 0.4, 3.2, 4.02,
                                     HULL, bevel=0.06,
                                     name="br_fascia_%s_%d" % (tagb, k)))
            for k, dy in enumerate((-5.42, 5.04)):
                x0, x1 = sx(side, 38.2, 124.2)
                parts.append(oct_box(x0, x1, yc + dy, yc + dy + 0.38, 7.2, 7.9,
                                     LIGHT, bevel=0.05,
                                     name="br_rail_%s_%d" % (tagb, k)))
                parts.append(oct_box(x0, x1, yc + dy + 0.04, yc + dy + 0.34,
                                     5.2, 5.65, LIGHT, bevel=0.04,
                                     name="br_midrail_%s_%d" % (tagb, k)))
            for k, px in enumerate((50.0, 112.0)):
                for j, dy in enumerate((-5.21, 5.21)):
                    x0, x1 = sx(side, px - 0.35, px + 0.35)
                    parts.append(oct_box(x0, x1, yc + dy - 0.12, yc + dy + 0.12,
                                         3.9, 7.55, LIGHT, bevel=0.04,
                                         name="br_post_%s_%d_%d" % (tagb, k, j)))
            for k, px in enumerate((48.0, 100.0)):
                x0, x1 = sx(side, px - 1.8, px + 1.8)
                parts.append(oct_box(x0, x1, yc - 1.8, yc + 1.8, -16.85, 3.35,
                                     HULL, bevel=0.10,
                                     name="br_pylon_%s_%d" % (tagb, k)))
    return parts


# ---------------------------------------------------------------- ceiling --

def _crane(parts, yc, tag, tx, hz):
    parts.append(oct_box(-30.0, 30.0, yc - 3.4, yc + 3.4, 30.0, 38.5,
                         HULL, bevel=0.14, name="crane_girder_" + tag))
    parts.append(oct_box(-28.8, 28.8, yc - 2.8, yc + 2.8, 28.6, 30.5,
                         LIGHT, bevel=0.08,
                         name="crane_girder_flange_" + tag))
    for k, (xa, xb) in enumerate(((-18.0, -5.0), (5.0, 18.0))):
        parts.append(oct_box(xa, xb, yc - 3.5, yc - 3.2, 31.5, 37.0,
                             PANEL, bevel=0.06,
                             name="crane_panel_%s_%d" % (tag, k)))
    for side in (-1, 1):
        s = "p" if side > 0 else "s"
        x0, x1 = sx(side, 17.5, 25.0)
        parts.append(oct_box(x0, x1, yc - 5.2, yc + 5.2, 27.5, 38.0,
                             PANEL, bevel=0.10,
                             name="crane_truck_%s_%s" % (tag, s)))
        x0, x1 = sx(side, 24.94, 26.8)
        parts.append(oct_box(x0, x1, yc - 2.6, yc + 2.6, 29.5, 35.5,
                             ACCENT, bevel=0.07,
                             name="crane_truck_cap_%s_%s" % (tag, s)))
        x0, x1 = sx(side, 19.4, 20.9)
        parts.append(oct_box(x0, x1, yc - 4.5, yc + 4.5, 33.2, 35.0,
                             HULL, bevel=0.06,
                             name="crane_wheel_%s_%s" % (tag, s)))
    parts.append(oct_box(tx - 4.5, tx + 4.5, yc - 4.2, yc + 4.2, 25.5, 31.0,
                         PANEL, bevel=0.10, name="crane_trolley_" + tag))
    parts.append(oct_box(tx - 3.0, tx + 3.0, yc - 4.35, yc - 4.0, 26.5, 29.5,
                         ACCENT, bevel=0.06,
                         name="crane_trolley_tab_" + tag))
    parts.append(oct_box(tx - 2.4, tx + 2.4, yc - 1.7, yc + 1.7, 23.8, 26.0,
                         LIGHT, bevel=0.07, name="crane_drum_" + tag))
    for side in (-1, 1):
        xa = tx + side * 1.0 - 0.11
        xb = tx + side * 1.0 + 0.11
        parts.append(oct_box(xa, xb, yc - 0.28, yc + 0.28, hz + 2.5, 24.6,
                             HULL, bevel=0.0,
                             name="crane_cable_%s_%d" % (tag, side)))
    parts.append(oct_box(tx - 3.0, tx + 3.0, yc - 2.3, yc + 2.3,
                         hz + 0.8, hz + 2.6, PANEL, bevel=0.10,
                         name="crane_hook_" + tag))
    parts.append(oct_box(tx - 3.3, tx + 3.3, yc - 2.5, yc + 2.5,
                         hz + 1.5, hz + 2.15, LIGHT, bevel=0.07,
                         name="crane_hook_band_" + tag))
    for side in (-1, 1):
        xa = tx + side * 1.9 - 0.8
        xb = tx + side * 1.9 + 0.8
        parts.append(oct_box(xa, xb, yc - 1.2, yc + 1.2, hz, hz + 1.25,
                             ACCENT, bevel=0.08,
                             name="crane_claw_%s_%d" % (tag, side)))


def _light_tower(parts, side, yc, tag):
    cx = side * 120.0
    x0, x1 = sx(side, 116.0, 123.48)
    parts.append(oct_box(x0, x1, yc - 4.0, yc + 4.0, -16.85, 24.0,
                         HULL, bevel=0.10, name="twr_base_" + tag))
    x0, x1 = sx(side, 117.4, 122.6)
    parts.append(oct_box(x0, x1, yc - 2.6, yc + 2.6, 23.8, 40.0,
                         HULL, bevel=0.08, name="twr_shaft_" + tag))
    x0, x1 = sx(side, 113.0, 121.0)
    parts.append(oct_box(x0, x1, yc - 3.0, yc + 3.0, 39.5, 44.5,
                         PANEL, bevel=0.08, name="twr_head_" + tag))
    x0, x1 = sx(side, 111.8, 113.2)
    parts.append(oct_box(x0, x1, yc - 2.4, yc + 2.4, 40.2, 43.8,
                         LIGHT, bevel=0.05, name="twr_lens_" + tag))
    x0, x1 = sx(side, 112.7, 121.3)
    parts.append(oct_box(x0, x1, yc - 3.4, yc + 3.4, 44.55, 45.5,
                         ACCENT, bevel=0.05, name="twr_cap_" + tag))


def ceiling_module():
    parts = []
    for i, yc in enumerate(RIBS):
        parts.append(oct_box(-141.02, 141.02, yc - 2.2, yc + 2.2, 55.5, 66.15,
                             HULL, bevel=0.14, name="truss_%d" % i))
        parts.append(oct_box(-133.0, 133.0, yc - 0.92, yc + 0.92, 53.6, 55.7,
                             LIGHT, bevel=0.07, name="truss_flange_%d" % i))
        for side in (-1, 1):
            x0, x1 = sx(side, 92.0, 131.5)
            parts.append(oct_box(x0, x1, yc - 1.0, yc + 1.0, 52.4, 54.2,
                                 HULL, bevel=0.07,
                                 name="truss_tie_%d_%d" % (i, side)))

    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for k, gx in enumerate((40.0, 92.0)):
            x0, x1 = sx(side, gx - 2.0, gx + 2.0)
            parts.append(oct_box(x0, x1, -235.6, 235.6, 46.5, 61.5, HULL,
                                 bevel=0.10,
                                 name="ceil_girder_%s_%d" % (tag, k)))
            x0, x1 = sx(side, gx - 3.2, gx + 3.2)
            parts.append(oct_box(x0, x1, -235.3, 235.3, 45.2, 47.0, LIGHT,
                                 bevel=0.07,
                                 name="ceil_girder_flange_%s_%d" % (tag, k)))
        for k, yc in enumerate(RIBS):
            x0, x1 = sx(side, 38.8, 41.2)
            parts.append(oct_box(x0, x1, yc - 0.9, yc + 0.9, 61.2, 66.16,
                                 HULL, bevel=0.06,
                                 name="ceil_hanger_n_%s_%d" % (tag, k)))
        for k, yc in enumerate(RIBS[0::2]):
            x0, x1 = sx(side, 90.8, 93.2)
            parts.append(oct_box(x0, x1, yc - 0.9, yc + 0.9, 61.2, 66.17,
                                 HULL, bevel=0.06,
                                 name="ceil_hanger_f_%s_%d" % (tag, k)))
        # crane rails
        x0, x1 = sx(side, 19.0, 21.0)
        parts.append(oct_box(x0, x1, -227.0, 226.8, 36.0, 40.2, PANEL,
                             bevel=0.08, name="crane_rail_web_" + tag))
        x0, x1 = sx(side, 18.2, 21.8)
        parts.append(oct_box(x0, x1, -226.6, 226.5, 34.8, 36.6, LIGHT,
                             bevel=0.06, name="crane_rail_flange_" + tag))
        for k, yc in enumerate(RIBS):
            x0, x1 = sx(side, 19.5, 20.5)
            parts.append(oct_box(x0, x1, yc - 0.6, yc + 0.6, 39.8, 66.14,
                                 HULL, bevel=0.05,
                                 name="crane_rail_hanger_%s_%d" % (tag, k)))
        # vent duct
        x0, x1 = sx(side, 56.0, 64.0)
        parts.append(oct_box(x0, x1, -234.0, 234.0, 58.5, 64.2, PANEL,
                             bevel=0.10, name="ceil_duct_" + tag))
        for k, yc in enumerate((-200.0, -130.0, -60.0, 10.0, 80.0, 150.0,
                                205.0)):
            x0, x1 = sx(side, 54.8, 65.2)
            parts.append(oct_box(x0, x1, yc - 1.2, yc + 1.2, 57.4, 65.4,
                                 HULL, bevel=0.08,
                                 name="duct_collar_%s_%d" % (tag, k)))
        # pipe bundles
        pipes = ((72.5, 57.2, 1.4, LIGHT, -237.2, 236.95),
                 (75.0, 59.4, 1.1, PANEL, -236.85, 237.25),
                 (77.5, 58.3, 1.0, LIGHT, -237.05, 236.68),
                 (80.0, 60.5, 0.8, PANEL, -236.92, 237.1))
        for k, (px, pz, r, mat, ya, yb) in enumerate(pipes):
            parts.append(_p("ceil_pipe_%s_%d" % (tag, k),
                            kit.bell(side * px, pz, ya, yb, r, r, 8),
                            mat, 0.0))
        for k, yc in enumerate(RIBS):
            x0, x1 = sx(side, 70.4, 81.8)
            parts.append(oct_box(x0, x1, yc - 1.0, yc + 1.0, 55.0, 62.8,
                                 HULL, bevel=0.08,
                                 name="ceil_pipe_clamp_%s_%d" % (tag, k)))
        # floodlight rows
        for i, yc in enumerate(BAYS):
            x0, x1 = sx(side, 10.5, 15.5)
            parts.append(oct_box(x0, x1, yc - 4.8, yc + 4.8, 63.5, 66.12,
                                 PANEL, bevel=0.08,
                                 name="flood_in_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 11.4, 14.6)
            parts.append(oct_box(x0, x1, yc - 4.2, yc + 4.2, 62.8, 63.7,
                                 LIGHT, bevel=0.05,
                                 name="flood_in_lens_%s_%d" % (tag, i)))
        for i, yc in enumerate((-200.0, -120.0, -40.0, 40.0, 120.0, 200.0)):
            x0, x1 = sx(side, 48.0, 52.0)
            parts.append(oct_box(x0, x1, yc - 4.8, yc + 4.8, 63.5, 66.12,
                                 PANEL, bevel=0.08,
                                 name="flood_mid_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 48.8, 51.2)
            parts.append(oct_box(x0, x1, yc - 4.2, yc + 4.2, 62.8, 63.7,
                                 LIGHT, bevel=0.05,
                                 name="flood_mid_lens_%s_%d" % (tag, i)))

    _crane(parts, CRANE_Y[0], "a", -8.0, 17.0)
    _crane(parts, CRANE_Y[1], "b", 9.0, 15.0)
    _crane(parts, CRANE_Y[2], "c", -5.0, 19.0)
    _crane(parts, CRANE_Y[3], "d", 7.0, 15.0)
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for k, yc in enumerate((-190.0, -60.0, 60.0)):
            _light_tower(parts, side, yc, "%s_%d" % (tag, k))
    return parts


# ------------------------------------------------------------------ front --

def front_module():
    parts = []
    parts.append(oct_box(-141.04, -36.2, 236.6, 240.0, -20.0, 66.2,
                         PANEL, bevel=0.12, name="bulk_left"))
    parts.append(oct_box(36.2, 141.04, 236.6, 240.0, -20.0, 66.2,
                         PANEL, bevel=0.12, name="bulk_right"))
    parts.append(oct_box(-36.3, 36.3, 236.75, 239.95, 30.35, 66.1,
                         PANEL, bevel=0.12, name="bulk_top"))
    for side in (-1, 1):
        tag = "l" if side < 0 else "r"
        x0, x1 = sx(side, 35.4, 43.5)
        parts.append(oct_box(x0, x1, 232.6, 239.95, -16.95, 31.0, HULL,
                             bevel=0.15, name="frame_jamb_" + tag))
        x0, x1 = sx(side, 37.0, 39.5)
        parts.append(oct_box(x0, x1, 232.35, 232.8, -14.0, 29.5, LIGHT,
                             bevel=0.08, name="frame_strip_" + tag))
        for k, z in enumerate((-13.0, 6.0, 23.0)):
            x0, x1 = sx(side, 36.7, 39.8)
            parts.append(oct_box(x0, x1, 232.18, 232.72, z, z + 3.2,
                                 ACCENT, bevel=0.06,
                                 name="frame_tab_%s_%d" % (tag, k)))
    parts.append(oct_box(-43.8, 43.8, 232.2, 239.7, 30.2, 42.0, HULL,
                         bevel=0.15, name="frame_header"))
    parts.append(oct_box(-28.0, 28.0, 231.95, 232.4, 34.5, 37.0, LIGHT,
                         bevel=0.08, name="frame_header_strip"))
    for k in range(6):
        xa = -27.0 + k * 9.5
        parts.append(oct_box(xa, xa + 6.0, 231.82, 232.35, 31.8, 33.6,
                             ACCENT, bevel=0.06,
                             name="frame_header_tab_%d" % k))
    parts.append(oct_box(-34.0, 34.0, 231.88, 232.35, 39.0, 41.0, ACCENT,
                         bevel=0.06, name="frame_header_band"))

    parts.append(oct_box(-140.0, 140.0, 227.5, 235.2, 29.8, 34.8, HULL,
                         bevel=0.12, name="door_track"))
    parts.append(oct_box(-136.0, 136.0, 227.08, 227.7, 31.2, 33.4, LIGHT,
                         bevel=0.06, name="door_track_strip"))
    for k, x in enumerate((-100.0, 0.0, 100.0)):
        parts.append(oct_box(x - 3.5, x + 3.5, 226.4, 227.6, 30.4, 34.6,
                             PANEL, bevel=0.08,
                             name="door_track_block_%d" % k))

    for side in (-1, 1):
        tag = "l" if side < 0 else "r"
        x0, x1 = sx(side, 45.5, 131.0)
        parts.append(oct_box(x0, x1, 229.2, 237.0, -16.5, 28.8, HULL,
                             bevel=0.14, name="leaf_body_" + tag))
        for k, x in enumerate((54.0, 70.0, 86.0, 102.0, 118.0)):
            x0, x1 = sx(side, x - 2.2, x + 2.2)
            parts.append(oct_box(x0, x1, 228.6, 229.4, -15.8, 27.6, PANEL,
                                 bevel=0.10,
                                 name="leaf_rib_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 46.2, 48.6)
        parts.append(oct_box(x0, x1, 228.8, 229.5, -14.5, 25.5, LIGHT,
                             bevel=0.07, name="leaf_edge_" + tag))
        x0, x1 = sx(side, 51.0, 125.0)
        parts.append(oct_box(x0, x1, 228.8, 229.35, 6.0, 26.5, PANEL,
                             bevel=0.09, name="leaf_panel_" + tag))
        x0, x1 = sx(side, 58.0, 116.0)
        parts.append(oct_box(x0, x1, 228.62, 228.92, 12.0, 22.0, LIGHT,
                             bevel=0.05, name="leaf_panel_in_" + tag))
        for row, z0 in enumerate((-14.5, -7.5)):
            for k in range(4):
                xa = 49.0 + k * 19.5
                if side < 0:
                    xa = -(xa + 10.0)
                yb = 228.93 + 0.04 * row
                parts.append(bar((xa, yb, z0),
                                 (xa + side * 10.0, yb, z0 + 10.0),
                                 0.40, 1.7, ACCENT, bevel=0.0,
                                 name="leaf_diag_%s_%d_%d" % (tag, row, k)))
        x0, x1 = sx(side, 47.0, 130.0)
        parts.append(oct_box(x0, x1, 228.85, 229.42, -16.0, -15.1, ACCENT,
                             bevel=0.05, name="leaf_base_stripe_" + tag))
        x0, x1 = sx(side, 133.0, 140.5)
        parts.append(oct_box(x0, x1, 236.25, 236.72, -10.0, 24.0, PANEL,
                             bevel=0.08, name="bulk_side_panel_" + tag))
        x0, x1 = sx(side, 136.0, 138.0)
        parts.append(oct_box(x0, x1, 236.0, 236.35, -8.0, 22.0, LIGHT,
                             bevel=0.06, name="bulk_side_strip_" + tag))
        for k, z in enumerate((-13.0, 6.0, 23.0)):
            x0, x1 = sx(side, 133.6, 139.6)
            parts.append(oct_box(x0, x1, 236.05, 236.75, z, z + 4.0, ACCENT,
                                 bevel=0.05,
                                 name="bulk_side_tab_%s_%d" % (tag, k)))

    parts.append(oct_box(-30.0, 30.0, 236.1, 236.65, 44.5, 54.0, HULL,
                         bevel=0.10, name="bulk_backing"))
    parts.append(oct_box(-22.0, 22.0, 235.72, 236.2, 46.0, 51.5, LIGHT,
                         bevel=0.08, name="bulk_sign"))
    parts.append(oct_box(-27.0, 27.0, 235.8, 236.2, 52.2, 54.2, ACCENT,
                         bevel=0.06, name="bulk_sign_bar"))
    for k in range(4):
        xa = -24.0 + k * 13.0
        parts.append(oct_box(xa, xa + 7.0, 235.64, 236.15, 42.6, 44.2,
                             ACCENT, bevel=0.0,
                             name="bulk_dash_%d" % k))
    for k, (z, hw, mat, yc) in enumerate(((43.3, 0.75, LIGHT, 236.2),
                                          (44.9, 0.65, PANEL, 236.02))):
        parts.append(oct_box(-46.0, 46.0, yc - hw, yc + hw,
                             z - hw, z + hw, mat, bevel=0.0,
                             name="bulk_conduit_%d" % k))
    for k, x in enumerate((-30.0, 0.0, 30.0)):
        parts.append(oct_box(x - 1.4, x + 1.4, 235.85, 236.85, 42.2, 46.6,
                             HULL, bevel=0.08,
                             name="bulk_conduit_clamp_%d" % k))

    parts.append(oct_box(-35.8, 35.8, 239.75, 240.0, -17.5, -16.72, PANEL,
                         bevel=0.06, name="door_apron"))
    parts.append(oct_box(-32.0, 32.0, 235.9, 236.85, -16.9, -16.55, ACCENT,
                         bevel=0.04, name="door_sill"))
    for side in (-1, 1):
        tag = "l" if side < 0 else "r"
        x0, x1 = sx(side, 40.0, 48.0)
        parts.append(oct_box(x0, x1, 236.0, 239.9, -17.9, -2.0, HULL,
                             bevel=0.12, name="door_pylon_" + tag))
        x0, x1 = sx(side, 38.7, 40.5)
        parts.append(oct_box(x0, x1, 237.0, 239.0, -15.0, -4.0, LIGHT,
                             bevel=0.06, name="door_pylon_strip_" + tag))
        x0, x1 = sx(side, 41.0, 47.0)
        parts.append(oct_box(x0, x1, 236.0, 239.8, -2.2, -0.5, ACCENT,
                             bevel=0.06, name="door_pylon_cap_" + tag))
    return parts


# ------------------------------------------------------------------- rear --

def rear_module():
    parts = []
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for k, x in enumerate((100.0, 40.0)):
            x0, x1 = sx(side, x - 3.0, x + 3.0)
            parts.append(oct_box(x0, x1, -236.55, -231.5, -16.9, 66.15, HULL,
                                 bevel=0.14,
                                 name="rear_rib_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 45.0, 110.0)
        parts.append(oct_box(x0, x1, -236.6, -232.5, -14.0, 2.0, HULL,
                             bevel=0.12, name="rear_locker_" + tag))
        x0, x1 = sx(side, 48.0, 107.0)
        parts.append(oct_box(x0, x1, -232.65, -231.8, -12.4, 0.4, PANEL,
                             bevel=0.08, name="rear_locker_door_" + tag))
        x0, x1 = sx(side, 72.0, 84.0)
        parts.append(oct_box(x0, x1, -231.9, -231.4, -8.0, -5.0, ACCENT,
                             bevel=0.06, name="rear_locker_tab_" + tag))
    parts.append(oct_box(-136.0, 136.0, -236.7, -235.6, 13.0, 19.0, HULL,
                         bevel=0.10, name="rear_belt_mid"))
    parts.append(oct_box(-136.0, 136.0, -236.65, -235.9, 34.0, 37.5, LIGHT,
                         bevel=0.08, name="rear_belt_up"))
    parts.append(oct_box(-136.0, 136.0, -236.7, -235.55, 56.0, 62.0, HULL,
                         bevel=0.10, name="rear_belt_top"))
    parts.append(oct_box(-24.0, 24.0, -236.6, -231.8, -13.0, 12.0, HULL,
                         bevel=0.15, name="rear_hatch"))
    parts.append(oct_box(-20.0, 20.0, -231.9, -231.1, -11.0, 9.5, PANEL,
                         bevel=0.10, name="rear_hatch_door"))
    parts.append(oct_box(-0.8, 0.8, -231.35, -230.85, -10.8, 9.2, HULL,
                         bevel=0.06, name="rear_hatch_seam"))
    parts.append(oct_box(-16.0, 16.0, -231.2, -230.95, -2.0, 2.0, ACCENT,
                         bevel=0.04, name="rear_hatch_stripe"))
    parts.append(oct_box(-16.0, 16.0, -231.2, -230.95, 5.0, 7.0, LIGHT,
                         bevel=0.04, name="rear_hatch_light"))
    for k, (z, hw, mat, yc) in enumerate(((46.0, 0.9, LIGHT, -235.9),
                                          (48.5, 0.75, PANEL, -236.0),
                                          (51.0, 0.6, LIGHT, -235.85))):
        parts.append(oct_box(-134.0, 134.0, yc - hw, yc + hw, z - hw, z + hw,
                             mat, bevel=0.0, name="rear_pipe_%d" % k))
    for k, x in enumerate((-100.0, -50.0, 0.0, 50.0, 100.0)):
        parts.append(oct_box(x - 2.0, x + 2.0, -236.4, -234.8, 44.8, 52.2,
                             HULL, bevel=0.08,
                             name="rear_pipe_clamp_%d" % k))
    parts.append(oct_box(-132.0, 132.0, -235.7, -232.4, 57.0, 63.0, PANEL,
                         bevel=0.10, name="rear_duct"))
    for k, x in enumerate((-100.0, -35.0, 35.0, 100.0)):
        parts.append(oct_box(x - 1.6, x + 1.6, -236.1, -232.1, 55.6, 64.2,
                             HULL, bevel=0.08,
                             name="rear_duct_collar_%d" % k))
    parts.append(oct_box(-134.0, 134.0, -236.1, -235.2, -16.3, -14.8, ACCENT,
                         bevel=0.05, name="rear_warn_strip"))
    return parts


# ------------------------------------------------------------------- yard --

def _container_big(parts, cx, yc, zb, mat, tag, inset=0.0):
    w = 2.1 - inset
    ln = 4.6 - inset
    parts.append(oct_box(cx - w, cx + w, yc - ln, yc + ln, zb, zb + 4.0,
                         mat, bevel=0.08, name="cbox_body_" + tag))
    parts.append(oct_box(cx - w * 0.74, cx + w * 0.74, yc - ln - 0.14,
                         yc - ln + 0.16, zb + 0.6, zb + 3.3, PANEL,
                         bevel=0.05, name="cbox_door_" + tag))
    parts.append(oct_box(cx - w - 0.12, cx + w + 0.12, yc - ln - 0.1,
                         yc + ln + 0.1, zb + 2.7, zb + 3.15, ACCENT,
                         bevel=0.04, name="cbox_band_" + tag))


def yard_module():
    parts = []
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        stacks = ((93.0, -220.0, 2, PANEL), (100.5, -108.0, 3, HULL),
                  (93.0, -88.0, 2, LIGHT), (100.5, -48.0, 2, PANEL),
                  (93.0, 36.0, 3, HULL), (100.5, 84.0, 2, PANEL),
                  (100.5, 208.0, 2, HULL))
        for k, (xc, yc, height, mat) in enumerate(stacks):
            cx = side * xc
            for lv in range(height):
                zb = -16.85 + lv * 3.98
                m = mat if lv == 0 else (PANEL if mat != PANEL else HULL)
                _container_big(parts, cx, yc, zb - (0.02 if lv else 0.0), m,
                               "%s_%d_%d" % (tag, k, lv), inset=0.06 * lv)
        # giant horizontal utility tanks
        for k, yc in enumerate((-200.0, 20.0, 190.0)):
            tx = side * 64.0
            parts.append(_p("tank_%s_%d" % (tag, k),
                            kit.bell(tx, -13.0, yc - 7.5, yc + 7.5, 3.8, 3.8, 8),
                            LIGHT if k % 2 == 0 else PANEL, 0.06))
            for j, dy in enumerate((-5.2, 5.2)):
                parts.append(_p("tank_band_%s_%d_%d" % (tag, k, j),
                                kit.bell(tx, -13.0, yc + dy - 0.5,
                                         yc + dy + 0.5, 4.1, 4.1, 8),
                                HULL, 0.05))
            for j, dy in enumerate((-3.6, 3.6)):
                x0, x1 = sx(side, 60.0, 68.0)
                parts.append(oct_box(x0, x1, yc + dy - 1.8, yc + dy + 1.8,
                                     -16.92, -14.6, PANEL, bevel=0.07,
                                     name="tank_saddle_%s_%d_%d" % (tag, k, j)))
        # large machinery modules
        for k, yc in enumerate((-100.0, -30.0, 110.0, 220.0)):
            x0, x1 = sx(side, 112.5, 127.5)
            parts.append(oct_box(x0, x1, yc - 12.5, yc + 12.5, -16.85, -3.5,
                                 HULL, bevel=0.12,
                                 name="mod_body_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 113.5, 126.5)
            parts.append(oct_box(x0, x1, yc - 12.0, yc + 12.0, -3.6, -2.6,
                                 PANEL, bevel=0.08,
                                 name="mod_top_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 111.8, 112.7)
            parts.append(oct_box(x0, x1, yc - 8.0, yc + 8.0, -12.0, -7.0,
                                 LIGHT, bevel=0.06,
                                 name="mod_pane_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 111.6, 112.6)
            parts.append(oct_box(x0, x1, yc - 5.0, yc + 5.0, -5.5, -4.2,
                                 ACCENT, bevel=0.05,
                                 name="mod_tab_%s_%d" % (tag, k)))
        # drydock cradles
        for k, yc in enumerate((-105.0, 105.0)):
            x0, x1 = sx(side, 48.0, 56.0)
            parts.append(oct_box(x0, x1, yc - 5.0, yc + 5.0, -16.85, -14.2,
                                 PANEL, bevel=0.08,
                                 name="cradle_base_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 50.0, 54.0)
            parts.append(oct_box(x0, x1, yc - 2.2, yc + 2.2, -14.4, 8.0,
                                 HULL, bevel=0.08,
                                 name="cradle_post_%s_%d" % (tag, k)))
            parts.append(bar((side * 58.0, yc, 6.0), (side * 41.0, yc, 6.0),
                             2.3, 1.1, HULL, bevel=0.06,
                             name="cradle_arm_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 40.0, 43.0)
            parts.append(oct_box(x0, x1, yc - 2.2, yc + 2.2, 4.3, 7.8,
                                 ACCENT, bevel=0.06,
                                 name="cradle_pad_%s_%d" % (tag, k)))
        # cable reels on the inner yard
        for k, yc in enumerate((-80.0, 80.0)):
            rx = side * 49.0
            parts.append(_p("reel_%s_%d" % (tag, k),
                            kit.bell(rx, -11.85, yc - 1.2, yc + 1.2,
                                     4.6, 4.6, 8), PANEL, 0.08))
            parts.append(_p("reel_core_%s_%d" % (tag, k),
                            kit.bell(rx, -11.85, yc - 1.5, yc + 1.5,
                                     2.4, 2.4, 8), LIGHT, 0.06))
            for j, dy in enumerate((-1.65, 1.65)):
                parts.append(_p("reel_flange_%s_%d_%d" % (tag, k, j),
                                kit.bell(rx, -11.85, yc + dy - 0.22,
                                         yc + dy + 0.22, 5.0, 5.0, 8),
                                HULL, 0.06))
    return parts
