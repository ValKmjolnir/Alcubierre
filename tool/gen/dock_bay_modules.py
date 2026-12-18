"""Geometry modules for the station interior mega dock hall (assets/models/dock_bay.glb).

Authored in Blender's frame: X right, Y along the bay (ship bow = +Y), Z up.
The berth platform module is unchanged (ship hover point at the origin, clear
column |x|<=10, |y|<=16, |z|<=7); the surrounding interior hall is
400 x 600 x 274 (X +/-200, Y +/-300, Z -84..+190), deck top z = -16.8,
ceiling underside z = +180, roof slab to +186.8, roof ridges to +190.  A
closed thick shell wraps the interior; only the far giant hangar door at +Y
and the octagonal oculus opening above the berth are real openings to the sky.

Sci-fi set pieces added to the tall hall: an oculus skylight with concentric
ring truss / radial ribs / ring catwalk, four tiers of hanging light rings
over the berth, wall holo-screen arrays, energy conduit towers with halo
emitters, and upper catwalk / gallery tiers.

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

X_IN = 196.0
X_OUT = 200.0
Y_REAR = -300.0
Y_REAR_IN = -296.5
Y_FRONT = 296.5
Y_FRONT_OUT = 300.0
Z_BASE = -84.0
Z_FLOOR = -16.8
Z_CEIL = 180.0
Z_ROOF = 186.8
Z_TOP = 190.0
DOOR_HALF = 44.0
DOOR_TOP = 50.0
OCULUS_AF = 48.9
OCULUS_HOLE_AF = 50.0
OCULUS_RIM_AF = 60.0
OCULUS_TRUSS_IN = 61.5
OCULUS_TRUSS_OUT = 69.0
OCULUS_WALK_IN = 69.8
OCULUS_WALK_OUT = 76.0
OCT_COS = math.cos(math.pi / 8.0)

RIBS = tuple(-280.0 + 40.0 * k for k in range(15))
BAYS = tuple(-260.0 + 40.0 * k for k in range(14))
BAY_HALF = 16.5

CRANE_Y = (64.0, 130.0, 208.0, -140.0)
CAT_A = 4.0
CAT_B = 40.0
CAT_C = 78.0
CAT_D = 116.0
CAT_E = 152.0
CATWALK_LEVELS = ((CAT_A, 170.0), (CAT_B, 172.0), (CAT_C, 170.0),
                  (CAT_D, 168.0), (CAT_E, 170.0))
HANG_RINGS = ((70.0, 18.0), (84.0, 26.0), (100.0, 34.0), (116.0, 42.0))
SCREEN_MID_Y = (-140.0, -60.0, 20.0, 100.0, 180.0, 260.0)
SCREEN_UP_Y = (-260.0, -180.0, -100.0, 140.0, 220.0)
TOWER_Y = (-220.0, -60.0, 60.0, 200.0)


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


def af_r(across_flats):
    """Circumradius of a flat-aligned octagon with the given across-flats size."""
    return across_flats / OCT_COS


def ring_z(cx, cy, z0, z1, r_out, r_in, segments=8, rot=math.pi / 8.0):
    """Closed prismatic ring around the Z axis (outer wall, inner wall, caps)."""
    verts = []
    for z, r in ((z0, r_out), (z0, r_in), (z1, r_in), (z1, r_out)):
        for i in range(segments):
            a = rot + 2.0 * math.pi * i / segments
            verts.append((cx + r * math.cos(a), cy + r * math.sin(a), z))
    faces = []
    for loop in range(4):
        a = loop * segments
        b = ((loop + 1) % 4) * segments
        for i in range(segments):
            j = (i + 1) % segments
            faces.append((a + i, a + j, b + j, b + i))
    return verts, faces


def oct_ring_part(name, cx, cy, z0, z1, af_out, af_in, material, bevel=0.0):
    return _p(name, ring_z(cx, cy, z0, z1, af_r(af_out), af_r(af_in)),
              material, bevel)


def prism_z(poly, z0, z1, material, bevel=0.04, name="prism"):
    """Closed prism extruded along Z from a 2D polygon."""
    n = len(poly)
    verts = [(x, y, z0) for x, y in poly] + [(x, y, z1) for x, y in poly]
    faces = []
    for i in range(n):
        j = (i + 1) % n
        faces.append((i, j, n + j, n + i))
    faces.append(tuple(range(n - 1, -1, -1)))
    faces.append(tuple(range(n, 2 * n)))
    return _p(name, (verts, faces), material, bevel)


def plate_with_oct_hole(x0, x1, y0, y1, z0, z1, hole_af, material,
                        bevel=0.06, name="plate"):
    """Rectangular slab with a real octagonal hole through it."""
    r_in = af_r(hole_af)
    inner_t, inner_b, outer_t, outer_b = [], [], [], []
    for k in range(8):
        a = math.pi / 8.0 + k * math.pi / 4.0
        ca, sa = math.cos(a), math.sin(a)
        inner_t.append((r_in * ca, r_in * sa, z1))
        inner_b.append((r_in * ca, r_in * sa, z0))
        tx = (x1 / ca) if ca > 0 else (x0 / ca)
        ty = (y1 / sa) if sa > 0 else (y0 / sa)
        t = min(tx, ty)
        outer_t.append((t * ca, t * sa, z1))
        outer_b.append((t * ca, t * sa, z0))
    verts = inner_t + inner_b + outer_t + outer_b
    faces = []
    for k in range(8):
        j = (k + 1) % 8
        faces.append((k, j, 16 + j, 16 + k))
        faces.append((8 + k, 8 + j, 24 + j, 24 + k))
        faces.append((8 + k, 8 + j, j, k))
        faces.append((24 + k, 24 + j, 16 + j, 16 + k))
    return _p(name, (verts, faces), material, bevel)


def oculus_half_width(y):
    """Half-width (X) of the octagonal oculus hole at the given Y."""
    y = abs(y)
    if y >= OCULUS_HOLE_AF:
        return 0.0
    if y <= OCULUS_HOLE_AF * (math.sqrt(2.0) - 1.0):
        return OCULUS_HOLE_AF
    return OCULUS_HOLE_AF * math.sqrt(2.0) - y


# ------------------------------------------------------------------ shell --

def shell_module():
    parts = []
    parts.append(oct_box(-199.8, 199.8, -299.8, 299.8, Z_BASE, Z_FLOOR,
                         PANEL, bevel=0.12, name="floor_slab"))
    parts.append(plate_with_oct_hole(-199.8, 199.8, -299.8, 299.8,
                                     Z_CEIL, Z_ROOF, OCULUS_HOLE_AF, PANEL,
                                     bevel=0.08, name="roof_slab"))
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, X_IN, X_OUT)
        parts.append(oct_box(x0, x1, -299.6, 299.6, Z_BASE + 0.8,
                             Z_ROOF - 0.4, PANEL,
                             bevel=0.10, name="wall_shell_" + tag))
        x0, x1 = sx(side, 190.5, 199.96)
        parts.append(oct_box(x0, x1, -299.94, -295.5, Z_BASE + 0.5, 189.5,
                             HULL, bevel=0.16,
                             name="corner_col_rear_" + tag))
        parts.append(oct_box(x0, x1, 295.5, 299.94, Z_BASE + 0.5, 189.5,
                             HULL, bevel=0.16,
                             name="corner_col_front_" + tag))
        x0, x1 = sx(side, 78.0, 132.0)
        parts.append(oct_box(x0, x1, -295.0, 295.0, Z_ROOF - 0.1,
                             Z_TOP - 0.2, HULL, bevel=0.12,
                             name="roof_ridge_a_" + tag))
        x0, x1 = sx(side, 162.0, 186.0)
        parts.append(oct_box(x0, x1, -295.0, 295.0, Z_ROOF - 0.06,
                             Z_TOP - 0.5, PANEL, bevel=0.10,
                             name="roof_ridge_b_" + tag))
        for k, yc in enumerate((-220.0, 0.0, 220.0)):
            x0, x1 = sx(side, 136.0, 154.0)
            parts.append(oct_box(x0, x1, yc - 8.0, yc + 8.0, Z_ROOF - 0.1,
                                 Z_TOP - 0.6, HULL, bevel=0.08,
                                 name="roof_stack_%s_%d" % (tag, k)))
            x0, x1 = sx(side, 134.0, 156.0)
            parts.append(oct_box(x0, x1, yc - 10.0, yc + 10.0, Z_TOP - 0.66,
                                 Z_TOP - 0.06, PANEL, bevel=0.06,
                                 name="roof_stack_cap_%s_%d" % (tag, k)))
    for k, yc in enumerate((-230.0, -150.0, -75.0, 75.0, 150.0, 230.0)):
        parts.append(oct_box(-190.0, 190.0, yc - 2.5, yc + 2.5, Z_ROOF - 0.04,
                             Z_TOP - 0.3, HULL if k % 2 == 0 else PANEL,
                             bevel=0.08, name="roof_cross_%d" % k))
    parts.append(oct_box(-199.5, 199.5, Y_REAR, Y_REAR_IN, Z_BASE + 0.4, 189.2,
                         PANEL, bevel=0.10, name="rear_wall"))
    return parts


# --------------------------------------------------------------- deck outer --

def deck_outer_module():
    parts = []
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        # inner yard plates
        for i, yc in enumerate(tuple(-270.0 + 45.0 * k for k in range(13))):
            x0, x1 = sx(side, 36.0, 70.0)
            parts.append(oct_box(x0, x1, yc - 21.5, yc + 21.5, -16.88, -16.70,
                                 HULL if i % 2 == 0 else PANEL, bevel=0.05,
                                 name="odeck_plate_a_%s_%d" % (tag, i)))
        # mid band plates
        for i, yc in enumerate((-264.0, -198.0, -132.0, -66.0, 0.0, 66.0,
                                132.0, 198.0, 264.0)):
            x0, x1 = sx(side, 74.0, 110.0)
            parts.append(oct_box(x0, x1, yc - 31.5, yc + 31.5, -16.90, -16.72,
                                 PANEL if i % 2 == 0 else HULL, bevel=0.05,
                                 name="odeck_plate_b_%s_%d" % (tag, i)))
        # wall-side apron plates (two bands out to the new walls)
        for i, yc in enumerate(tuple(-270.0 + 60.0 * k for k in range(10))):
            x0, x1 = sx(side, 115.0, 151.6)
            parts.append(oct_box(x0, x1, yc - 29.5, yc + 29.5, -16.88, -16.70,
                                 HULL if i % 2 == 0 else PANEL, bevel=0.05,
                                 name="odeck_plate_c_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 156.4, 194.2)
            parts.append(oct_box(x0, x1, yc - 29.5, yc + 29.5, -16.84, -16.66,
                                 PANEL if i % 2 == 0 else HULL, bevel=0.05,
                                 name="odeck_plate_d_%s_%d" % (tag, i)))
        # lane guides and curb
        x0, x1 = sx(side, 34.95, 35.85)
        parts.append(oct_box(x0, x1, -294.0, 294.0, -16.92, -16.54, LIGHT,
                             bevel=0.04, name="odeck_curb_" + tag))
        x0, x1 = sx(side, 39.9, 41.1)
        parts.append(oct_box(x0, x1, -293.0, 293.0, -16.94, -16.56, ACCENT,
                             bevel=0.0, name="odeck_guide_a_" + tag))
        x0, x1 = sx(side, 72.3, 73.5)
        parts.append(oct_box(x0, x1, -293.0, 293.0, -16.94, -16.54, LIGHT,
                             bevel=0.03, name="odeck_guide_b_" + tag))
        x0, x1 = sx(side, 112.3, 113.5)
        parts.append(oct_box(x0, x1, -292.0, 292.0, -16.92, -16.56, ACCENT,
                             bevel=0.0, name="odeck_guide_c_" + tag))
        x0, x1 = sx(side, 153.2, 154.4)
        parts.append(oct_box(x0, x1, -292.0, 292.0, -16.94, -16.56, LIGHT,
                             bevel=0.03, name="odeck_guide_d_" + tag))
        # giant floor transport rail
        x0, x1 = sx(side, 84.2, 87.8)
        parts.append(oct_box(x0, x1, -294.0, 286.0, -16.93, -16.20, LIGHT,
                             bevel=0.08, name="odeck_rail_" + tag))
        for k, yc in enumerate(RIBS):
            x0, x1 = sx(side, 83.2, 88.8)
            parts.append(oct_box(x0, x1, yc - 1.5, yc + 1.5, -16.96, -16.02,
                                 HULL, bevel=0.07,
                                 name="odeck_rail_tie_%s_%d" % (tag, k)))
        # cross stop bars on the lanes
        for k, yc in enumerate((-268.0, -148.0, -28.0, 92.0, 212.0)):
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
        for k in range(9):
            yc = 86.0 + k * 24.0
            yy = yc if side > 0 else -yc
            parts.append(oct_box(-1.6, 1.6, yy - 6.5, yy + 6.5, -16.88, -16.66,
                                 ACCENT, bevel=0.0,
                                 name="odeck_dash_%d_%d" % (side, k)))
        x0, x1 = -2.7, -2.1
        ya, yb = (72.0, 292.0) if side > 0 else (-292.0, -72.0)
        parts.append(oct_box(x0, x1, ya, yb, -16.92, -16.64, LIGHT,
                             bevel=0.02, name="odeck_lane_l_%d" % side))
        parts.append(oct_box(2.1, 2.7, ya, yb, -16.92, -16.64, LIGHT,
                             bevel=0.02, name="odeck_lane_r_%d" % side))
    # huge threshold warning blocks ahead of the giant door
    for k, yc in enumerate((270.0, 274.0, 278.0, 282.0, 286.0)):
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
        x0, x1 = sx(side, 188.8, 196.2)
        parts.append(oct_box(x0, x1, yc - 2.6, yc + 2.6, -16.9, 180.3,
                             HULL, bevel=0.14,
                             name="rib_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 187.4, 189.0)
        parts.append(oct_box(x0, x1, yc - 1.1, yc + 1.1, -12.0, 177.0,
                             LIGHT, bevel=0.06,
                             name="rib_strip_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 185.2, 196.13)
        parts.append(oct_box(x0, x1, yc - 5.0, yc + 5.0, -16.94, -9.8,
                             PANEL, bevel=0.10,
                             name="rib_plinth_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 184.6, 185.5)
        parts.append(oct_box(x0, x1, yc - 2.6, yc + 2.6, -14.6, -11.4,
                             ACCENT, bevel=0.05,
                             name="rib_base_tab_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 186.2, 196.17)
        parts.append(oct_box(x0, x1, yc - 4.6, yc + 4.6, 164.0, 180.25,
                             HULL, bevel=0.10,
                             name="rib_bracket_%s_%d" % (tag, i)))
        for tier, (za, zb) in enumerate(((64.0, 77.0), (147.0, 155.2))):
            parts.append(bar((side * 190.5, yc + 2.6, za),
                             (side * 194.5, yc + 12.5, zb),
                             1.0, 0.8, HULL, bevel=0.05,
                             name="rib_brace_a_%s_%d_%d" % (tag, i, tier)))
            parts.append(bar((side * 190.5, yc - 2.6, za),
                             (side * 194.5, yc - 12.5, zb),
                             1.0, 0.8, HULL, bevel=0.05,
                             name="rib_brace_b_%s_%d_%d" % (tag, i, tier)))
        for mi, zm in enumerate((28.0, 92.0, 148.0)):
            x0, x1 = sx(side, 187.1, 187.7)
            parts.append(oct_box(x0, x1, yc - 1.7, yc + 1.7, zm, zm + 5.5,
                                 ACCENT, bevel=0.05,
                                 name="rib_mark_%s_%d_%d" % (tag, i, mi)))


def _bay_walls(parts, side):
    tag = "p" if side > 0 else "s"
    tiers = (
        ("low", -14.5, -10.5, 195.2, 196.14, 0.08),
        ("mid", 20.0, 33.0, 194.9, 196.16, 0.08),
        ("up", 38.5, 55.0, 194.8, 196.18, 0.08),
        ("t4", 61.0, 71.0, 195.0, 196.16, 0.08),
        ("t5", 85.0, 108.0, 194.8, 196.18, 0.08),
        ("t6", 123.0, 145.0, 194.9, 196.16, 0.08),
        ("t7", 159.0, 175.0, 195.0, 196.16, 0.08),
    )
    for idx, c in enumerate(BAYS):
        for ti, (tname, z0, z1, xa, xb, bev) in enumerate(tiers):
            mat = HULL if (idx + ti) % 2 == 0 else PANEL
            x0, x1 = sx(side, xa, xb)
            parts.append(oct_box(x0, x1, c - 16.5, c + 16.5, z0, z1,
                                 mat, bevel=bev,
                                 name="bay_%s_%s_%d" % (tname, tag, idx)))
        if idx in (1, 4, 7, 9, 12):
            x0, x1 = sx(side, 194.4, 194.95)
            parts.append(oct_box(x0, x1, c - 2.0, c + 2.0, 20.5, 32.5,
                                 ACCENT, bevel=0.05,
                                 name="bay_stripe_%s_%d" % (tag, idx)))
        if idx in (0, 3, 6, 10, 13):
            x0, x1 = sx(side, 194.45, 194.95)
            parts.append(oct_box(x0, x1, c - 10.6, c + 10.6, 39.5, 41.9,
                                 ACCENT, bevel=0.05,
                                 name="bay_warn_%s_%d" % (tag, idx)))
        if idx in (0, 2, 5, 8, 10):
            x0, x1 = sx(side, 194.5, 194.92)
            parts.append(oct_box(x0, x1, c - 0.9, c + 0.9, 42.5, 53.5,
                                 LIGHT, bevel=0.04,
                                 name="bay_light_%s_%d" % (tag, idx)))
        if idx in (2, 6, 9):
            x0, x1 = sx(side, 194.3, 194.98)
            parts.append(oct_box(x0, x1, c - 9.0, c + 3.0, 42.0, 48.5,
                                 PANEL, bevel=0.05,
                                 name="bay_vent_%s_%d" % (tag, idx)))
            for k in range(2):
                z = 43.0 + k * 2.2
                x0, x1 = sx(side, 194.05, 194.4)
                parts.append(oct_box(x0, x1, c - 8.0, c + 2.0, z, z + 1.0,
                                     LIGHT, bevel=0.0,
                                     name="bay_slat_%s_%d_%d" % (tag, idx, k)))
        # upper wall tiers: light strips, accent bands and vents
        if c not in SCREEN_MID_Y:
            if idx in (0, 2, 5, 8, 10, 13):
                x0, x1 = sx(side, 194.55, 194.95)
                parts.append(oct_box(x0, x1, c - 10.0, c + 10.0, 92.0, 102.0,
                                     LIGHT, bevel=0.04,
                                     name="bay_hi_light_%s_%d" % (tag, idx)))
            elif idx in (3, 7, 11):
                x0, x1 = sx(side, 194.4, 194.98)
                parts.append(oct_box(x0, x1, c - 9.5, c + 2.5, 88.0, 102.0,
                                     PANEL, bevel=0.06,
                                     name="bay_hi_vent_%s_%d" % (tag, idx)))
                for k in range(3):
                    z = 90.0 + k * 3.6
                    x0, x1 = sx(side, 194.15, 194.45)
                    parts.append(oct_box(x0, x1, c - 8.5, c + 1.5, z, z + 1.4,
                                         LIGHT, bevel=0.0,
                                         name="bay_hi_slat_%s_%d_%d" % (tag, idx, k)))
        if c in SCREEN_MID_Y:
            x0, x1 = sx(side, 194.6, 194.95)
            parts.append(oct_box(x0, x1, c - 9.0, c + 9.0, 64.0, 70.0,
                                 ACCENT, bevel=0.05,
                                 name="bay_t4_band_%s_%d" % (tag, idx)))
        elif idx in (1, 4, 6, 9, 12):
            x0, x1 = sx(side, 194.55, 194.95)
            parts.append(oct_box(x0, x1, c - 11.0, c + 11.0, 64.0, 67.5,
                                 LIGHT, bevel=0.04,
                                 name="bay_t4_light_%s_%d" % (tag, idx)))
        if c not in SCREEN_UP_Y:
            if idx in (1, 5, 7, 9, 13):
                x0, x1 = sx(side, 194.5, 194.92)
                parts.append(oct_box(x0, x1, c - 0.9, c + 0.9, 126.0, 142.0,
                                     LIGHT, bevel=0.04,
                                     name="bay_t6_light_%s_%d" % (tag, idx)))
            elif idx in (2, 6, 8):
                x0, x1 = sx(side, 194.35, 194.98)
                parts.append(oct_box(x0, x1, c - 8.0, c + 3.0, 128.0, 140.0,
                                     PANEL, bevel=0.06,
                                     name="bay_t6_vent_%s_%d" % (tag, idx)))
                for k in range(2):
                    z = 131.0 + k * 3.4
                    x0, x1 = sx(side, 194.1, 194.42)
                    parts.append(oct_box(x0, x1, c - 7.0, c + 2.0, z, z + 1.5,
                                         LIGHT, bevel=0.0,
                                         name="bay_t6_slat_%s_%d_%d" % (tag, idx, k)))
        if idx in (0, 3, 5, 8, 11):
            x0, x1 = sx(side, 194.55, 194.95)
            parts.append(oct_box(x0, x1, c - 10.0, c + 10.0, 166.0, 170.5,
                                 LIGHT, bevel=0.04,
                                 name="bay_t7_light_%s_%d" % (tag, idx)))
        elif idx in (2, 6, 10, 13):
            x0, x1 = sx(side, 194.45, 194.95)
            parts.append(oct_box(x0, x1, c - 8.0, c + 8.0, 163.0, 166.0,
                                 ACCENT, bevel=0.05,
                                 name="bay_t7_band_%s_%d" % (tag, idx)))


def _catwalks(parts, side):
    tag = "p" if side > 0 else "s"
    for li, (top, x_in) in enumerate(CATWALK_LEVELS):
        tagl = "%s_%d" % (tag, li)
        x0, x1 = sx(side, x_in, 195.6)
        parts.append(oct_box(x0, x1, -295.0, 295.0, top - 0.7, top, LIGHT,
                             bevel=0.08, name="cat_deck_" + tagl))
        x0, x1 = sx(side, x_in - 0.45, x_in + 0.5)
        parts.append(oct_box(x0, x1, -294.8, 294.8, top - 0.85, top + 0.1,
                             HULL, bevel=0.06, name="cat_fascia_" + tagl))
        x0, x1 = sx(side, x_in - 0.3, x_in + 0.16)
        parts.append(oct_box(x0, x1, -295.0, 295.0, top + 4.2, top + 4.9,
                             LIGHT, bevel=0.05, name="cat_rail_" + tagl))
        x0, x1 = sx(side, x_in - 0.17, x_in + 0.23)
        parts.append(oct_box(x0, x1, -295.0, 295.0, top + 2.05, top + 2.5,
                             LIGHT, bevel=0.04, name="cat_midrail_" + tagl))
        for i, yc in enumerate(RIBS):
            x0, x1 = sx(side, x_in - 0.2, x_in + 0.28)
            parts.append(oct_box(x0, x1, yc - 0.35, yc + 0.35,
                                 top - 0.08, top + 4.55, LIGHT, bevel=0.04,
                                 name="cat_post_%s_%d" % (tagl, i)))
        for i, yc in enumerate(RIBS[0::2]):
            parts.append(bar((side * 195.8, yc, top - 4.4),
                             (side * (x_in + 0.8), yc, top - 0.9),
                             0.75, 0.65, HULL, bevel=0.05,
                             name="cat_bracket_%s_%d" % (tagl, i)))


def _stairs(parts, side):
    tag = "p" if side > 0 else "s"
    flights = ((-190.0, -146.0, -16.8, CAT_A, 171.2, 7),
               (-78.0, -6.0, CAT_A, CAT_B, 173.2, 11),
               (116.0, 188.0, CAT_B, CAT_C, 170.85, 11),
               (-246.0, -174.0, CAT_C, CAT_D, 169.45, 11),
               (24.0, 96.0, CAT_D, CAT_E, 171.2, 11))
    for fi, (ya, yb, za, zb, x_in, nstep) in enumerate(flights):
        tagf = "%s_%d" % (tag, fi)
        for k, (dx, dy) in enumerate(((0.2, -1.6), (0.8, 1.6))):
            parts.append(bar((side * (x_in + dx), ya + dy, za + 0.3),
                             (side * (x_in + dx), yb + dy, zb + 0.3),
                             0.6, 0.85, LIGHT, bevel=0.05,
                             name="stair_string_%s_%d" % (tagf, k)))
        for k in range(nstep):
            t = (k + 0.5) / float(nstep)
            y = ya + t * (yb - ya)
            z = za + t * (zb - za)
            x0, x1 = sx(side, x_in + 1.0, 195.35)
            parts.append(oct_box(x0, x1, y - 1.35, y + 1.35, z - 0.45, z + 0.45,
                                 HULL, bevel=0.05,
                                 name="stair_step_%s_%d" % (tagf, k)))
        parts.append(bar((side * (x_in + 0.2), ya, za + 4.6),
                         (side * (x_in + 0.2), yb, zb + 4.6),
                         0.28, 0.45, LIGHT, bevel=0.04,
                         name="stair_hand_" + tagf))


def _wall_services(parts, side):
    tag = "p" if side > 0 else "s"
    runs = ((193.6, 45.0, 1.4, LIGHT, -298.4, 298.0),
            (193.4, 48.4, 1.1, PANEL, -297.8, 298.4),
            (191.4, 45.4, 1.2, LIGHT, -298.1, 297.92),
            (190.6, 48.0, 0.9, PANEL, -297.62, 298.15))
    for k, (px, pz, r, mat, ya, yb) in enumerate(runs):
        parts.append(_p("wall_pipe_%s_%d" % (tag, k),
                        kit.bell(side * px, pz, ya, yb, r, r, 8),
                        mat, 0.0))
    for i, yc in enumerate(BAYS):
        x0, x1 = sx(side, 189.2, 195.2)
        parts.append(oct_box(x0, x1, yc - 1.2, yc + 1.2, 42.6, 50.2,
                             HULL, bevel=0.08,
                             name="pipe_clamp_%s_%d" % (tag, i)))
    x0, x1 = sx(side, 191.5, 196.05)
    parts.append(oct_box(x0, x1, -295.2, 295.2, 55.4, 60.6, PANEL,
                         bevel=0.10, name="wall_duct_" + tag))
    for k, yc in enumerate((-260.0, -190.0, -120.0, -50.0, 20.0, 90.0,
                            160.0, 230.0)):
        x0, x1 = sx(side, 190.8, 196.03)
        parts.append(oct_box(x0, x1, yc - 1.1, yc + 1.1, 54.4, 61.6,
                             HULL, bevel=0.08,
                             name="wall_duct_collar_%s_%d" % (tag, k)))
    up_runs = ((193.4, 158.2, 1.2, LIGHT, -298.2, 298.1),
               (193.4, 161.2, 1.0, PANEL, -297.9, 298.3),
               (190.8, 158.6, 1.1, LIGHT, -298.0, 297.8),
               (190.4, 161.4, 0.8, PANEL, -297.6, 298.2))
    for k, (px, pz, r, mat, ya, yb) in enumerate(up_runs):
        parts.append(_p("wall_pipe_hi_%s_%d" % (tag, k),
                        kit.bell(side * px, pz, ya, yb, r, r, 8),
                        mat, 0.0))
    for i, yc in enumerate(BAYS):
        x0, x1 = sx(side, 189.4, 195.3)
        parts.append(oct_box(x0, x1, yc - 1.2, yc + 1.2, 156.6, 162.8,
                             HULL, bevel=0.08,
                             name="pipe_clamp_hi_%s_%d" % (tag, i)))


def _alcoves(parts, side):
    tag = "p" if side > 0 else "s"
    for ai, yc in enumerate((-160.0, 0.0, 160.0)):
        taga = "%s_%d" % (tag, ai)
        x0, x1 = sx(side, 191.0, 196.17)
        parts.append(oct_box(x0, x1, yc - 9.5, yc + 9.5, -16.85, 42.0,
                             PANEL, bevel=0.08, name="alc_back_" + taga))
        for k, y in enumerate((yc - 12.0, yc + 9.0)):
            x0, x1 = sx(side, 183.5, 196.15)
            parts.append(oct_box(x0, x1, y, y + 3.0, -16.9, 45.5, HULL,
                                 bevel=0.12,
                                 name="alc_col_%s_%d" % (taga, k)))
        x0, x1 = sx(side, 182.5, 196.12)
        parts.append(oct_box(x0, x1, yc - 12.5, yc + 12.5, 42.4, 49.5,
                             HULL, bevel=0.10, name="alc_header_" + taga))
        for k, y in enumerate((yc - 11.4, yc + 9.2)):
            x0, x1 = sx(side, 183.1, 183.65)
            parts.append(oct_box(x0, x1, y, y + 2.2, -9.0, 37.8, LIGHT,
                                 bevel=0.05,
                                 name="alc_strip_%s_%d" % (taga, k)))
        x0, x1 = sx(side, 182.15, 182.8)
        parts.append(oct_box(x0, x1, yc - 9.0, yc + 9.0, 44.8, 46.8,
                             ACCENT, bevel=0.05,
                             name="alc_warn_" + taga))
        for k, za in enumerate((11.0, 30.0)):
            parts.append(bar((side * 192.0, yc, za), (side * 168.1, yc, za),
                             2.1, 1.1, HULL, bevel=0.08,
                             name="alc_arm_%s_%d" % (taga, k)))
            x0, x1 = sx(side, 165.5, 169.3)
            parts.append(oct_box(x0, x1, yc - 2.6, yc + 2.6, za - 3.0, za + 3.0,
                                 PANEL, bevel=0.08,
                                 name="alc_pad_%s_%d" % (taga, k)))
            x0, x1 = sx(side, 164.2, 165.8)
            parts.append(oct_box(x0, x1, yc - 1.7, yc + 1.7, za - 1.9, za + 1.9,
                                 ACCENT, bevel=0.06,
                                 name="alc_tip_%s_%d" % (taga, k)))


def _galleries(parts, side):
    tag = "p" if side > 0 else "s"
    specs = ((CAT_A, 170.0, -110.0), (CAT_B, 172.0, 80.0),
             (CAT_C, 170.0, 220.0), (CAT_E, 170.0, -180.0))
    for gi, (top, x_in, yc) in enumerate(specs):
        tagg = "%s_%d" % (tag, gi)
        x0, x1 = sx(side, x_in - 2.2, 195.45)
        parts.append(oct_box(x0, x1, yc - 9.0, yc + 9.0, top - 0.05, top + 7.2,
                             HULL, bevel=0.10, name="gal_body_" + tagg))
        x0, x1 = sx(side, x_in - 2.55, x_in - 2.1)
        parts.append(oct_box(x0, x1, yc - 7.4, yc + 7.4, top + 1.4, top + 5.7,
                             PANEL, bevel=0.07, name="gal_frame_" + tagg))
        x0, x1 = sx(side, x_in - 2.75, x_in - 2.5)
        parts.append(oct_box(x0, x1, yc - 6.6, yc + 6.6, top + 1.9, top + 5.2,
                             LIGHT, bevel=0.05, name="gal_glass_" + tagg))
        x0, x1 = sx(side, x_in - 2.5, 195.52)
        parts.append(oct_box(x0, x1, yc - 9.4, yc + 9.4, top + 7.15, top + 8.2,
                             PANEL, bevel=0.07, name="gal_roof_" + tagg))
        x0, x1 = sx(side, x_in - 2.65, x_in - 2.15)
        parts.append(oct_box(x0, x1, yc - 7.6, yc + 7.6, top + 0.5, top + 1.15,
                             ACCENT, bevel=0.05, name="gal_tab_" + tagg))


def _wall_screen(parts, side, yc, z0, z1, hw, tag):
    x0, x1 = sx(side, 194.3, 196.06)
    parts.append(oct_box(x0, x1, yc - hw - 1.2, yc + hw + 1.2, z0 - 1.2,
                         z1 + 1.2, PANEL, bevel=0.08,
                         name="scr_house_" + tag))
    x0, x1 = sx(side, 193.85, 194.4)
    parts.append(oct_box(x0, x1, yc - hw, yc + hw, z0, z1, LIGHT,
                         bevel=0.05, name="scr_face_" + tag))
    for k in (1, 2):
        yy = yc - hw + k * (2.0 * hw / 3.0)
        x0, x1 = sx(side, 193.66, 194.0)
        parts.append(oct_box(x0, x1, yy - 0.45, yy + 0.45, z0 + 0.4,
                             z1 - 0.4, PANEL, bevel=0.03,
                             name="scr_mull_v_%s_%d" % (tag, k)))
    zm = (z0 + z1) * 0.5
    x0, x1 = sx(side, 193.7, 194.04)
    parts.append(oct_box(x0, x1, yc - hw + 0.4, yc + hw - 0.4, zm - 0.45,
                         zm + 0.45, PANEL, bevel=0.03,
                         name="scr_mull_h_" + tag))
    for k, (dy, dz) in enumerate(((-1, -1), (-1, 1), (1, -1), (1, 1))):
        ya = yc + (hw + 0.15) if dy > 0 else yc - (hw + 1.05)
        zb = (z1 + 0.15) if dz > 0 else (z0 - 1.05)
        x0, x1 = sx(side, 193.74, 194.5)
        parts.append(oct_box(x0, x1, ya, ya + 0.9, zb, zb + 0.9, ACCENT,
                             bevel=0.04,
                             name="scr_tab_%s_%d" % (tag, k)))


def _wall_screens(parts, side):
    tag = "p" if side > 0 else "s"
    for i, yc in enumerate(SCREEN_MID_Y):
        _wall_screen(parts, side, yc, 82.0, 112.0, 13.0,
                     "%s_mid_%d" % (tag, i))
    for i, yc in enumerate(SCREEN_UP_Y):
        _wall_screen(parts, side, yc, 122.0, 146.0, 13.0,
                     "%s_up_%d" % (tag, i))


def _wall_towers(parts, side):
    tag = "p" if side > 0 else "s"
    cx = side * 163.5
    for ti, yc in enumerate(TOWER_Y):
        tagt = "%s_%d" % (tag, ti)
        x0, x1 = sx(side, 158.0, 169.0)
        parts.append(oct_box(x0, x1, yc - 5.5, yc + 5.5, -16.86, -8.6,
                             PANEL, bevel=0.10, name="twr_base_" + tagt))
        x0, x1 = sx(side, 158.6, 168.4)
        parts.append(oct_box(x0, x1, yc - 4.9, yc + 4.9, -8.7, -7.8,
                             HULL, bevel=0.08, name="twr_base_cap_" + tagt))
        parts.append(_p("twr_shaft_" + tagt,
                        kit.disc(cx, yc, -8.0, 152.0, 3.2, 8), HULL, 0.06))
        for bi, zb in enumerate((12.0, 32.0, 52.0, 72.0, 94.0, 122.0, 138.0)):
            parts.append(_p("twr_band_%s_%d" % (tagt, bi),
                            kit.disc(cx, yc, zb, zb + 2.6, 3.55, 8),
                            LIGHT if bi % 2 == 0 else PANEL, 0.04))
        x0, x1 = sx(side, 159.9, 160.45)
        parts.append(oct_box(x0, x1, yc - 1.7, yc + 1.7, -4.0, 146.0,
                             LIGHT, bevel=0.05, name="twr_spine_" + tagt))
        x0, x1 = sx(side, 159.6, 159.95)
        parts.append(oct_box(x0, x1, yc - 2.4, yc + 2.4, 22.0, 26.5,
                             ACCENT, bevel=0.04, name="twr_tab_a_" + tagt))
        x0, x1 = sx(side, 159.6, 159.95)
        parts.append(oct_box(x0, x1, yc - 2.4, yc + 2.4, 104.0, 108.5,
                             ACCENT, bevel=0.04, name="twr_tab_b_" + tagt))
        parts.append(oct_box(cx - 3.8, cx + 3.8, yc - 3.8, yc + 3.8,
                             151.4, 155.4, PANEL, bevel=0.08,
                             name="twr_cap_" + tagt))
        parts.append(_p("twr_mast_" + tagt,
                        kit.disc(cx, yc, 155.0, 180.5, 1.1, 8), HULL, 0.03))
        parts.append(oct_ring_part("twr_halo_" + tagt, cx, yc, 104.0, 109.0,
                                   11.0, 7.0, HULL, bevel=0.06))
        parts.append(oct_ring_part("twr_halo_glow_" + tagt, cx, yc, 105.2,
                                   107.8, 11.5, 10.6, LIGHT, bevel=0.0))
        parts.append(oct_ring_part("twr_halo_in_" + tagt, cx, yc, 105.4,
                                   107.6, 7.1, 6.4, LIGHT, bevel=0.0))
        for k in range(4):
            a = math.pi * 0.5 * k
            p0 = (cx + 3.0 * math.cos(a), yc + 3.0 * math.sin(a), 106.5)
            p1 = (cx + 7.8 * math.cos(a), yc + 7.8 * math.sin(a), 106.5)
            parts.append(bar(p0, p1, 0.5, 0.45, HULL, bevel=0.03,
                             name="twr_spoke_%s_%d" % (tagt, k)))
        for li, (top, x_in) in enumerate(CATWALK_LEVELS):
            xa = side * 165.8
            xb = side * (x_in + 0.4)
            zc = top - 0.55
            parts.append(bar((xa, yc, zc), (xb, yc, zc),
                             0.55, 0.5, HULL, bevel=0.04,
                             name="twr_tie_%s_%d" % (tagt, li)))


def wall_module(side):
    parts = []
    tag = "p" if side > 0 else "s"
    x0, x1 = sx(side, 194.4, 196.04)
    parts.append(oct_box(x0, x1, -296.0, 296.0, -9.5, -5.5, LIGHT,
                         bevel=0.09, name="wall_belt_lo_" + tag))
    x0, x1 = sx(side, 193.9, 196.08)
    parts.append(oct_box(x0, x1, -296.0, 296.0, 13.0, 19.0, HULL,
                         bevel=0.11, name="wall_belt_mid_" + tag))
    x0, x1 = sx(side, 194.6, 196.06)
    parts.append(oct_box(x0, x1, -296.0, 296.0, 34.0, 37.5, LIGHT,
                         bevel=0.08, name="wall_belt_up_" + tag))
    x0, x1 = sx(side, 193.8, 196.1)
    parts.append(oct_box(x0, x1, -296.0, 296.0, 56.2, 62.2, HULL,
                         bevel=0.10, name="wall_belt_top_" + tag))
    x0, x1 = sx(side, 194.0, 196.09)
    parts.append(oct_box(x0, x1, -296.0, 296.0, 151.0, 155.5, HULL,
                         bevel=0.10, name="wall_belt_high_" + tag))
    x0, x1 = sx(side, 194.5, 196.07)
    parts.append(oct_box(x0, x1, -296.0, 296.0, 176.0, 179.4, LIGHT,
                         bevel=0.08, name="wall_belt_crown_" + tag))
    _rib(parts, side)
    _bay_walls(parts, side)
    _catwalks(parts, side)
    _stairs(parts, side)
    _wall_services(parts, side)
    _alcoves(parts, side)
    _galleries(parts, side)
    _wall_screens(parts, side)
    _wall_towers(parts, side)
    return parts


# ------------------------------------------------------------------ bridges --

def bridge_module():
    parts = []
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for bi, yc in enumerate((-140.0, 130.0)):
            tagb = "%s_%d" % (tag, bi)
            x0, x1 = sx(side, 38.0, 170.8)
            parts.append(oct_box(x0, x1, yc - 5.0, yc + 5.0, 3.28, 3.96,
                                 LIGHT, bevel=0.07, name="br_deck_" + tagb))
            for k, dy in enumerate((-5.35, 4.95)):
                x0, x1 = sx(side, 37.7, 171.0)
                parts.append(oct_box(x0, x1, yc + dy, yc + dy + 0.4, 3.2, 4.02,
                                     HULL, bevel=0.06,
                                     name="br_fascia_%s_%d" % (tagb, k)))
            for k, dy in enumerate((-5.42, 5.04)):
                x0, x1 = sx(side, 38.2, 170.6)
                parts.append(oct_box(x0, x1, yc + dy, yc + dy + 0.38, 7.2, 7.9,
                                     LIGHT, bevel=0.05,
                                     name="br_rail_%s_%d" % (tagb, k)))
                parts.append(oct_box(x0, x1, yc + dy + 0.04, yc + dy + 0.34,
                                     5.2, 5.65, LIGHT, bevel=0.04,
                                     name="br_midrail_%s_%d" % (tagb, k)))
            for k, px in enumerate((50.0, 112.0, 160.0)):
                for j, dy in enumerate((-5.21, 5.21)):
                    x0, x1 = sx(side, px - 0.35, px + 0.35)
                    parts.append(oct_box(x0, x1, yc + dy - 0.12, yc + dy + 0.12,
                                         3.9, 7.55, LIGHT, bevel=0.04,
                                         name="br_post_%s_%d_%d" % (tagb, k, j)))
            for k, px in enumerate((48.0, 100.0, 150.0)):
                x0, x1 = sx(side, px - 1.8, px + 1.8)
                parts.append(oct_box(x0, x1, yc - 1.8, yc + 1.8, -16.85, 3.35,
                                     HULL, bevel=0.10,
                                     name="br_pylon_%s_%d" % (tagb, k)))
    return parts


# ---------------------------------------------------------------- ceiling --

def _crane(parts, yc, tag, tx, hz):
    parts.append(oct_box(-30.0, 30.0, yc - 3.4, yc + 3.4, 118.0, 126.5,
                         HULL, bevel=0.14, name="crane_girder_" + tag))
    parts.append(oct_box(-28.8, 28.8, yc - 2.8, yc + 2.8, 116.6, 118.5,
                         LIGHT, bevel=0.08,
                         name="crane_girder_flange_" + tag))
    for k, (xa, xb) in enumerate(((-18.0, -5.0), (5.0, 18.0))):
        parts.append(oct_box(xa, xb, yc - 3.5, yc - 3.2, 119.5, 125.0,
                             PANEL, bevel=0.06,
                             name="crane_panel_%s_%d" % (tag, k)))
    for side in (-1, 1):
        s = "p" if side > 0 else "s"
        x0, x1 = sx(side, 17.5, 25.0)
        parts.append(oct_box(x0, x1, yc - 5.2, yc + 5.2, 115.5, 126.0,
                             PANEL, bevel=0.10,
                             name="crane_truck_%s_%s" % (tag, s)))
        x0, x1 = sx(side, 24.94, 26.8)
        parts.append(oct_box(x0, x1, yc - 2.6, yc + 2.6, 117.5, 123.5,
                             ACCENT, bevel=0.07,
                             name="crane_truck_cap_%s_%s" % (tag, s)))
        x0, x1 = sx(side, 19.4, 20.9)
        parts.append(oct_box(x0, x1, yc - 4.5, yc + 4.5, 121.2, 123.0,
                             HULL, bevel=0.06,
                             name="crane_wheel_%s_%s" % (tag, s)))
    parts.append(oct_box(tx - 4.5, tx + 4.5, yc - 4.2, yc + 4.2, 113.5, 119.0,
                         PANEL, bevel=0.10, name="crane_trolley_" + tag))
    parts.append(oct_box(tx - 3.0, tx + 3.0, yc - 4.35, yc - 4.0, 114.5, 117.5,
                         ACCENT, bevel=0.06,
                         name="crane_trolley_tab_" + tag))
    parts.append(oct_box(tx - 2.4, tx + 2.4, yc - 1.7, yc + 1.7, 111.8, 114.0,
                         LIGHT, bevel=0.07, name="crane_drum_" + tag))
    for side in (-1, 1):
        xa = tx + side * 1.0 - 0.11
        xb = tx + side * 1.0 + 0.11
        parts.append(oct_box(xa, xb, yc - 0.28, yc + 0.28, hz + 2.5, 112.6,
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
    parts.append(oct_box(x0, x1, yc - 4.0, yc + 4.0, -16.85, 30.0,
                         HULL, bevel=0.10, name="twr_base_" + tag))
    x0, x1 = sx(side, 117.4, 122.6)
    parts.append(oct_box(x0, x1, yc - 2.6, yc + 2.6, 29.8, 52.0,
                         HULL, bevel=0.08, name="twr_shaft_" + tag))
    x0, x1 = sx(side, 113.0, 121.0)
    parts.append(oct_box(x0, x1, yc - 3.0, yc + 3.0, 51.5, 57.0,
                         PANEL, bevel=0.08, name="twr_head_" + tag))
    x0, x1 = sx(side, 111.8, 113.2)
    parts.append(oct_box(x0, x1, yc - 2.4, yc + 2.4, 52.2, 56.3,
                         LIGHT, bevel=0.05, name="twr_lens_" + tag))
    x0, x1 = sx(side, 112.7, 121.3)
    parts.append(oct_box(x0, x1, yc - 3.4, yc + 3.4, 57.05, 58.3,
                         ACCENT, bevel=0.05, name="twr_cap_" + tag))


def _hang_ring(parts, tag, z, af):
    parts.append(oct_ring_part("hring_frame_" + tag, 0.0, 0.0, z - 1.8,
                               z + 1.8, af + 1.5, af - 1.5, HULL, bevel=0.07))
    parts.append(oct_ring_part("hring_glow_" + tag, 0.0, 0.0, z - 0.9,
                               z + 0.9, af - 0.9, af - 2.3, LIGHT, bevel=0.0))
    for k in range(4):
        a = k * math.pi * 0.5
        rad = af + 1.5
        cx, cy = rad * math.cos(a), rad * math.sin(a)
        parts.append(oct_box(cx - 1.1, cx + 1.1, cy - 1.1, cy + 1.1,
                             z - 2.1, z + 2.1, ACCENT, bevel=0.05,
                             name="hring_node_%s_%d" % (tag, k)))
    for k in range(4):
        a = math.pi * 0.25 + k * math.pi * 0.5
        rad = af + 0.9
        cx, cy = rad * math.cos(a), rad * math.sin(a)
        parts.append(oct_box(cx - 0.95, cx + 0.95, cy - 0.95, cy + 0.95,
                             z - 4.3, z - 1.4, PANEL, bevel=0.05,
                             name="hring_pod_%s_%d" % (tag, k)))
        parts.append(oct_box(cx - 0.64, cx + 0.64, cy - 0.64, cy + 0.64,
                             z - 4.62, z - 4.12, LIGHT, bevel=0.03,
                             name="hring_lens_%s_%d" % (tag, k)))


def _hanging_rings(parts):
    for ti, (z, af) in enumerate(HANG_RINGS):
        _hang_ring(parts, "t%d" % ti, z, af)
    # vertical hanger cables between successive tiers (4 cardinal flats each)
    for ti in range(len(HANG_RINGS) - 1):
        z0, af0 = HANG_RINGS[ti]
        z1, af1 = HANG_RINGS[ti + 1]
        for k in range(4):
            a = k * math.pi * 0.5
            ca, sa = math.cos(a), math.sin(a)
            p0 = ((af0 + 1.0) * ca, (af0 + 1.0) * sa, z0 + 1.5)
            p1 = ((af1 - 0.7) * ca, (af1 - 0.7) * sa, z1 - 1.0)
            parts.append(bar(p0, p1, 0.26, 0.26, PANEL, bevel=0.02,
                             name="hr_cable_%d_%d" % (ti, k)))
    z_top, af_top = HANG_RINGS[-1]
    for k in range(4):
        a = k * math.pi * 0.5
        ca, sa = math.cos(a), math.sin(a)
        p0 = ((af_top + 1.0) * ca, (af_top + 1.0) * sa, z_top + 1.5)
        p1 = (64.0 * ca, 64.0 * sa, 165.8)
        parts.append(bar(p0, p1, 0.30, 0.30, PANEL, bevel=0.02,
                         name="hr_cable_top_%d" % k))


def _oculus_ceiling(parts):
    parts.append(oct_ring_part("oculus_collar", 0.0, 0.0, 177.0, Z_TOP,
                               OCULUS_RIM_AF, OCULUS_AF, PANEL, bevel=0.08))
    parts.append(oct_ring_part("oculus_rim_low", 0.0, 0.0, 176.2, 179.2,
                               OCULUS_RIM_AF + 4.5, OCULUS_AF + 2.5,
                               HULL, bevel=0.06))
    parts.append(oct_ring_part("oculus_lip_lo", 0.0, 0.0, 177.6, 178.9,
                               OCULUS_AF + 0.4, OCULUS_AF - 0.7,
                               LIGHT, bevel=0.0))
    parts.append(oct_ring_part("oculus_lip_hi", 0.0, 0.0, 185.6, 186.9,
                               OCULUS_AF + 0.4, OCULUS_AF - 0.7,
                               LIGHT, bevel=0.0))
    parts.append(oct_ring_part("oculus_truss_ring", 0.0, 0.0, 165.0, 176.6,
                               OCULUS_TRUSS_OUT, OCULUS_TRUSS_IN,
                               HULL, bevel=0.10))
    parts.append(oct_ring_part("oculus_truss_trim", 0.0, 0.0, 166.4, 175.2,
                               OCULUS_TRUSS_OUT + 2.4, OCULUS_TRUSS_OUT - 0.8,
                               PANEL, bevel=0.06))
    parts.append(oct_ring_part("oculus_truss_light", 0.0, 0.0, 163.4, 165.4,
                               66.2, 63.0, LIGHT, bevel=0.0))
    parts.append(oct_ring_part("oculus_walk_deck", 0.0, 0.0, 158.8, 160.2,
                               OCULUS_WALK_OUT, OCULUS_WALK_IN,
                               HULL, bevel=0.05))
    parts.append(oct_ring_part("oculus_walk_inner", 0.0, 0.0, 158.4, 160.6,
                               OCULUS_WALK_IN + 0.6, OCULUS_WALK_IN - 0.4,
                               PANEL, bevel=0.04))
    parts.append(oct_ring_part("oculus_walk_light", 0.0, 0.0, 158.95, 160.05,
                               OCULUS_WALK_IN - 0.2, OCULUS_WALK_IN - 1.0,
                               LIGHT, bevel=0.0))
    parts.append(oct_ring_part("oculus_walk_rail", 0.0, 0.0, 163.6, 164.8,
                               OCULUS_WALK_OUT - 0.3, OCULUS_WALK_OUT - 1.0,
                               LIGHT, bevel=0.04))
    parts.append(oct_ring_part("oculus_walk_midrail", 0.0, 0.0, 161.6, 162.2,
                               OCULUS_WALK_OUT - 0.5, OCULUS_WALK_OUT - 0.9,
                               LIGHT, bevel=0.03))
    for k in range(8):
        a = k * math.pi * 0.25
        ca, sa = math.cos(a), math.sin(a)
        # posts on the walk outer edge
        px, py = (OCULUS_WALK_OUT - 0.75) * ca, (OCULUS_WALK_OUT - 0.75) * sa
        parts.append(oct_box(px - 0.4, px + 0.4, py - 0.4, py + 0.4,
                             159.6, 164.3, LIGHT, bevel=0.04,
                             name="oculus_walk_post_%d" % k))
        # brackets from the truss ring down to the walk deck
        parts.append(bar((66.0 * ca, 66.0 * sa, 166.5),
                         (73.0 * ca, 73.0 * sa, 160.0),
                         0.65, 0.6, HULL, bevel=0.04,
                         name="oculus_walk_brk_%d" % k))
        # floodlight pods on the truss ring inner face
        lr = OCULUS_TRUSS_IN - 1.0
        lx, ly = lr * ca, lr * sa
        parts.append(oct_box(lx - 1.2, lx + 1.2, ly - 1.2, ly + 1.2,
                             166.0, 169.0, PANEL, bevel=0.05,
                             name="oculus_lamp_%d" % k))
        parts.append(oct_box(lx - 0.8, lx + 0.8, ly - 0.8, ly + 0.8,
                             165.3, 166.08, LIGHT, bevel=0.03,
                             name="oculus_lamp_lens_%d" % k))
    # 8 radial ribs from the truss ring out to the ceiling
    for k in range(8):
        a = k * math.pi * 0.25
        ca, sa = math.cos(a), math.sin(a)
        if abs(ca) > 0.99:
            r_end = 190.0
        elif abs(sa) > 0.99:
            r_end = 294.0
        else:
            r_end = 180.0
        parts.append(bar((66.0 * ca, 66.0 * sa, 167.5),
                         (r_end * ca, r_end * sa, 167.5),
                         1.6, 1.4, HULL, bevel=0.06,
                         name="oculus_rib_%d" % k))
        r = 100.0
        hi = 0
        while r < r_end - 8.0:
            parts.append(bar((r * ca, r * sa, 168.4),
                             (r * ca, r * sa, 180.4),
                             0.55, 0.55, HULL, bevel=0.03,
                             name="oculus_rib_hang_%d_%d" % (k, hi)))
            r += 42.0
            hi += 1


def ceiling_module():
    parts = []
    # transverse mega trusses; split around the octagonal oculus opening
    for i, yc in enumerate(RIBS):
        hx = oculus_half_width(yc)
        if hx > 0.0:
            cut = hx + 5.0
            for side in (-1, 1):
                x0, x1 = sx(side, cut, 196.15)
                parts.append(oct_box(x0, x1, yc - 2.8, yc + 2.8, 163.0, 180.2,
                                     HULL, bevel=0.14,
                                     name="truss_%d_%d" % (i, side)))
                x0, x1 = sx(side, cut + 1.5, 188.0)
                parts.append(oct_box(x0, x1, yc - 1.4, yc + 1.4, 160.8, 163.2,
                                     LIGHT, bevel=0.07,
                                     name="truss_flange_%d_%d" % (i, side)))
                x0, x1 = sx(side, 104.0, 186.0)
                parts.append(oct_box(x0, x1, yc - 1.2, yc + 1.2, 158.0, 160.6,
                                     HULL, bevel=0.07,
                                     name="truss_tie_%d_%d" % (i, side)))
        else:
            parts.append(oct_box(-196.15, 196.15, yc - 2.8, yc + 2.8, 163.0,
                                 180.2, HULL, bevel=0.14,
                                 name="truss_%d" % i))
            parts.append(oct_box(-188.0, 188.0, yc - 1.4, yc + 1.4, 160.8,
                                 163.2, LIGHT, bevel=0.07,
                                 name="truss_flange_%d" % i))
            for side in (-1, 1):
                x0, x1 = sx(side, 104.0, 186.0)
                parts.append(oct_box(x0, x1, yc - 1.2, yc + 1.2, 158.0, 160.6,
                                     HULL, bevel=0.07,
                                     name="truss_tie_%d_%d" % (i, side)))

    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for k, gx in enumerate((56.0, 112.0, 158.0)):
            x0, x1 = sx(side, gx - 2.2, gx + 2.2)
            parts.append(oct_box(x0, x1, -295.6, 295.6, 148.0, 164.5, HULL,
                                 bevel=0.10,
                                 name="ceil_girder_%s_%d" % (tag, k)))
            x0, x1 = sx(side, gx - 3.25, gx + 3.25)
            parts.append(oct_box(x0, x1, -295.4, 295.4, 146.6, 149.2, LIGHT,
                                 bevel=0.07,
                                 name="ceil_girder_flange_%s_%d" % (tag, k)))
            for kk, yc in enumerate(RIBS):
                x0, x1 = sx(side, gx - 1.1, gx + 1.1)
                parts.append(oct_box(x0, x1, yc - 0.9, yc + 0.9, 164.2, 180.16,
                                     HULL, bevel=0.06,
                                     name="ceil_hanger_%s_%d_%d" % (tag, k, kk)))
        # crane rails (center bridge cranes)
        x0, x1 = sx(side, 19.0, 21.0)
        parts.append(oct_box(x0, x1, -292.0, 291.8, 124.0, 128.2, PANEL,
                             bevel=0.08, name="crane_rail_web_" + tag))
        x0, x1 = sx(side, 18.2, 21.8)
        parts.append(oct_box(x0, x1, -291.6, 291.5, 122.8, 124.6, LIGHT,
                             bevel=0.06, name="crane_rail_flange_" + tag))
        for k, yc in enumerate(RIBS):
            if abs(yc) < 50.0:
                continue
            x0, x1 = sx(side, 19.5, 20.5)
            parts.append(oct_box(x0, x1, yc - 0.6, yc + 0.6, 127.8, 180.1,
                                 HULL, bevel=0.05,
                                 name="crane_rail_hanger_%s_%d" % (tag, k)))
        # vent duct
        x0, x1 = sx(side, 86.0, 96.0)
        parts.append(oct_box(x0, x1, -295.0, 295.0, 171.0, 178.0, PANEL,
                             bevel=0.10, name="ceil_duct_" + tag))
        for k, yc in enumerate((-270.0, -210.0, -150.0, -90.0, -30.0, 30.0,
                                90.0, 150.0, 210.0, 270.0)):
            x0, x1 = sx(side, 84.8, 97.2)
            parts.append(oct_box(x0, x1, yc - 1.2, yc + 1.2, 170.4, 178.4,
                                 HULL, bevel=0.08,
                                 name="duct_collar_%s_%d" % (tag, k)))
        # pipe bundles
        pipes = ((112.5, 172.0, 1.4, LIGHT, -297.2, 296.95),
                 (115.0, 174.2, 1.1, PANEL, -296.85, 297.25),
                 (117.5, 173.1, 1.0, LIGHT, -297.05, 296.68),
                 (120.0, 175.3, 0.8, PANEL, -296.92, 297.1))
        for k, (px, pz, r, mat, ya, yb) in enumerate(pipes):
            parts.append(_p("ceil_pipe_%s_%d" % (tag, k),
                            kit.bell(side * px, pz, ya, yb, r, r, 8),
                            mat, 0.0))
        for k, yc in enumerate(BAYS):
            x0, x1 = sx(side, 110.4, 121.8)
            parts.append(oct_box(x0, x1, yc - 1.0, yc + 1.0, 170.0, 176.4,
                                 HULL, bevel=0.08,
                                 name="ceil_pipe_clamp_%s_%d" % (tag, k)))
        # floodlight rows
        for i, yc in enumerate(BAYS):
            if abs(yc) < 50.0:
                continue
            x0, x1 = sx(side, 10.5, 15.5)
            parts.append(oct_box(x0, x1, yc - 4.8, yc + 4.8, 177.4, 180.12,
                                 PANEL, bevel=0.08,
                                 name="flood_in_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 11.4, 14.6)
            parts.append(oct_box(x0, x1, yc - 4.2, yc + 4.2, 176.7, 177.5,
                                 LIGHT, bevel=0.05,
                                 name="flood_in_lens_%s_%d" % (tag, i)))
        for i, yc in enumerate((-220.0, -140.0, -60.0, 20.0, 100.0, 180.0,
                                260.0)):
            x0, x1 = sx(side, 58.0, 62.0)
            parts.append(oct_box(x0, x1, yc - 4.8, yc + 4.8, 177.4, 180.12,
                                 PANEL, bevel=0.08,
                                 name="flood_mid_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 58.8, 61.2)
            parts.append(oct_box(x0, x1, yc - 4.2, yc + 4.2, 176.7, 177.5,
                                 LIGHT, bevel=0.05,
                                 name="flood_mid_lens_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 128.0, 132.0)
            parts.append(oct_box(x0, x1, yc - 4.8, yc + 4.8, 177.4, 180.12,
                                 PANEL, bevel=0.08,
                                 name="flood_out_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 128.8, 131.2)
            parts.append(oct_box(x0, x1, yc - 4.2, yc + 4.2, 176.7, 177.5,
                                 LIGHT, bevel=0.05,
                                 name="flood_out_lens_%s_%d" % (tag, i)))

    _crane(parts, CRANE_Y[0], "a", -8.0, 102.0)
    _crane(parts, CRANE_Y[1], "b", 9.0, 98.0)
    _crane(parts, CRANE_Y[2], "c", -5.0, 104.0)
    _crane(parts, CRANE_Y[3], "d", 7.0, 96.0)
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for k, yc in enumerate((-190.0, -60.0, 60.0)):
            _light_tower(parts, side, yc, "%s_%d" % (tag, k))
    _oculus_ceiling(parts)
    _hanging_rings(parts)
    return parts


# ------------------------------------------------------------------ front --

def front_module():
    parts = []
    parts.append(oct_box(-196.04, -(DOOR_HALF + 0.2), Y_FRONT + 0.1,
                         Y_FRONT_OUT, -20.0, 180.2, PANEL, bevel=0.14,
                         name="bulk_left"))
    parts.append(oct_box(DOOR_HALF + 0.2, 196.04, Y_FRONT + 0.1,
                         Y_FRONT_OUT, -20.0, 180.2, PANEL, bevel=0.14,
                         name="bulk_right"))
    parts.append(oct_box(-(DOOR_HALF + 0.3), DOOR_HALF + 0.3, Y_FRONT + 0.25,
                         Y_FRONT_OUT - 0.05, DOOR_TOP + 0.35, 180.1,
                         PANEL, bevel=0.12, name="bulk_top"))
    for side in (-1, 1):
        tag = "l" if side < 0 else "r"
        x0, x1 = sx(side, DOOR_HALF - 0.6, DOOR_HALF + 9.5)
        parts.append(oct_box(x0, x1, Y_FRONT - 4.0, Y_FRONT_OUT - 0.05,
                             -16.95, DOOR_TOP + 1.0, HULL, bevel=0.15,
                             name="frame_jamb_" + tag))
        x0, x1 = sx(side, DOOR_HALF + 1.0, DOOR_HALF + 3.6)
        parts.append(oct_box(x0, x1, Y_FRONT - 4.2, Y_FRONT - 3.75, -14.0,
                             DOOR_TOP - 0.5, LIGHT, bevel=0.08,
                             name="frame_strip_" + tag))
        for k, z in enumerate((-13.0, 16.0, 43.0)):
            x0, x1 = sx(side, DOOR_HALF + 0.7, DOOR_HALF + 3.9)
            parts.append(oct_box(x0, x1, Y_FRONT - 4.4, Y_FRONT - 3.8, z,
                                 z + 3.2, ACCENT, bevel=0.06,
                                 name="frame_tab_%s_%d" % (tag, k)))
    parts.append(oct_box(-(DOOR_HALF + 9.8), DOOR_HALF + 9.8, Y_FRONT - 4.3,
                         Y_FRONT_OUT - 0.3, DOOR_TOP + 0.2, DOOR_TOP + 12.0,
                         HULL, bevel=0.15, name="frame_header"))
    parts.append(oct_box(-32.0, 32.0, Y_FRONT - 4.55, Y_FRONT - 4.1,
                         DOOR_TOP + 4.5, DOOR_TOP + 7.0, LIGHT,
                         bevel=0.08, name="frame_header_strip"))
    for k in range(6):
        xa = -37.0 + k * 13.4
        parts.append(oct_box(xa, xa + 7.0, Y_FRONT - 4.68, Y_FRONT - 4.2,
                             DOOR_TOP + 1.8, DOOR_TOP + 3.6, ACCENT,
                             bevel=0.06, name="frame_header_tab_%d" % k))
    parts.append(oct_box(-46.0, 46.0, Y_FRONT - 4.62, Y_FRONT - 4.2,
                         DOOR_TOP + 9.0, DOOR_TOP + 11.0, ACCENT,
                         bevel=0.06, name="frame_header_band"))

    parts.append(oct_box(-194.0, 194.0, Y_FRONT - 9.0, Y_FRONT - 1.3, 49.8,
                         54.8, HULL, bevel=0.12, name="door_track"))
    parts.append(oct_box(-188.0, 188.0, Y_FRONT - 9.42, Y_FRONT - 8.8, 51.2,
                         53.4, LIGHT, bevel=0.06, name="door_track_strip"))
    for k, x in enumerate((-150.0, 0.0, 150.0)):
        parts.append(oct_box(x - 4.2, x + 4.2, Y_FRONT - 10.1, Y_FRONT - 8.9,
                             50.4, 54.6, PANEL, bevel=0.08,
                             name="door_track_block_%d" % k))

    for side in (-1, 1):
        tag = "l" if side < 0 else "r"
        x0, x1 = sx(side, DOOR_HALF + 11.5, 175.0)
        parts.append(oct_box(x0, x1, Y_FRONT - 7.8, Y_FRONT + 0.5, -16.5,
                             DOOR_TOP - 1.2, HULL, bevel=0.14,
                             name="leaf_body_" + tag))
        for k, x in enumerate((66.0, 88.0, 110.0, 132.0, 154.0)):
            x0, x1 = sx(side, x - 2.2, x + 2.2)
            parts.append(oct_box(x0, x1, Y_FRONT - 8.4, Y_FRONT - 7.6,
                                 -15.8, DOOR_TOP - 2.4, PANEL, bevel=0.10,
                                 name="leaf_rib_%s_%d" % (tag, k)))
        x0, x1 = sx(side, DOOR_HALF + 12.2, DOOR_HALF + 14.6)
        parts.append(oct_box(x0, x1, Y_FRONT - 8.2, Y_FRONT - 7.5, -14.5,
                             DOOR_TOP - 4.5, LIGHT, bevel=0.07,
                             name="leaf_edge_" + tag))
        x0, x1 = sx(side, DOOR_HALF + 17.0, 168.0)
        parts.append(oct_box(x0, x1, Y_FRONT - 8.2, Y_FRONT - 7.65,
                             DOOR_TOP - 24.5, DOOR_TOP - 4.5, PANEL,
                             bevel=0.09, name="leaf_panel_" + tag))
        x0, x1 = sx(side, DOOR_HALF + 24.0, 158.0)
        parts.append(oct_box(x0, x1, Y_FRONT - 8.38, Y_FRONT - 8.08, 33.0,
                             43.0, LIGHT, bevel=0.05,
                             name="leaf_panel_in_" + tag))
        for row, z0 in enumerate((-14.5, -2.0, 11.0)):
            for k in range(4):
                xa = DOOR_HALF + 16.0 + k * 25.0
                if side < 0:
                    xa = -(xa + 12.0)
                yb = Y_FRONT - 8.07 + 0.04 * row
                parts.append(bar((xa, yb, z0), (xa + side * 12.0, yb, z0 + 12.0),
                                 0.45, 1.9, ACCENT, bevel=0.0,
                                 name="leaf_diag_%s_%d_%d" % (tag, row, k)))
        x0, x1 = sx(side, DOOR_HALF + 13.0, 174.0)
        parts.append(oct_box(x0, x1, Y_FRONT - 8.15, Y_FRONT - 7.58, -16.0,
                             -15.1, ACCENT, bevel=0.05,
                             name="leaf_base_stripe_" + tag))
        x0, x1 = sx(side, 182.0, 195.5)
        parts.append(oct_box(x0, x1, Y_FRONT - 0.25, Y_FRONT + 0.22, -10.0,
                             120.0, PANEL, bevel=0.08,
                             name="bulk_side_panel_" + tag))
        x0, x1 = sx(side, 185.0, 187.0)
        parts.append(oct_box(x0, x1, Y_FRONT - 0.5, Y_FRONT - 0.15, -8.0,
                             116.0, LIGHT, bevel=0.06,
                             name="bulk_side_strip_" + tag))
        for k, z in enumerate((-13.0, 25.0, 63.0, 101.0)):
            x0, x1 = sx(side, 182.6, 190.0)
            parts.append(oct_box(x0, x1, Y_FRONT - 0.45, Y_FRONT + 0.25, z,
                                 z + 4.0, ACCENT, bevel=0.05,
                                 name="bulk_side_tab_%s_%d" % (tag, k)))

    # upper bulkhead mega ribs, belts and sign
    for k, xc in enumerate((-156.0, -112.0, -68.0, 68.0, 112.0, 156.0)):
        parts.append(oct_box(xc - 3.5, xc + 3.5, Y_FRONT - 3.6,
                             Y_FRONT + 0.15, 64.0, 180.25, HULL,
                             bevel=0.12, name="bulk_rib_%d" % k))
        parts.append(oct_box(xc - 1.4, xc + 1.4, Y_FRONT - 3.95,
                             Y_FRONT - 3.55, 70.0, 174.0, LIGHT,
                             bevel=0.06, name="bulk_rib_strip_%d" % k))
    parts.append(oct_box(-195.8, 195.8, Y_FRONT - 2.4, Y_FRONT + 0.35,
                         132.0, 140.0, HULL, bevel=0.10,
                         name="bulk_belt_hi"))
    parts.append(oct_box(-188.0, 188.0, Y_FRONT - 2.75, Y_FRONT - 2.35,
                         134.5, 137.5, LIGHT, bevel=0.07,
                         name="bulk_belt_hi_strip"))
    parts.append(oct_box(-195.8, 195.8, Y_FRONT - 2.0, Y_FRONT + 0.35,
                         84.0, 90.0, HULL, bevel=0.10,
                         name="bulk_belt_mid"))
    parts.append(oct_box(-195.8, 195.8, Y_FRONT - 1.55, Y_FRONT + 0.35,
                         168.0, 174.0, PANEL, bevel=0.09,
                         name="bulk_belt_top"))

    parts.append(oct_box(-40.0, 40.0, Y_FRONT - 0.4, Y_FRONT + 0.35,
                         66.0, 83.0, HULL, bevel=0.10,
                         name="bulk_backing"))
    parts.append(oct_box(-31.0, 31.0, Y_FRONT - 0.78, Y_FRONT - 0.3,
                         69.0, 78.5, LIGHT, bevel=0.08,
                         name="bulk_sign"))
    parts.append(oct_box(-36.0, 36.0, Y_FRONT - 0.7, Y_FRONT - 0.3,
                         79.6, 82.2, ACCENT, bevel=0.06,
                         name="bulk_sign_bar"))
    for k in range(4):
        xa = -30.0 + k * 15.5
        parts.append(oct_box(xa, xa + 9.0, Y_FRONT - 0.5, Y_FRONT + 0.35,
                             63.2, 64.8, ACCENT, bevel=0.0,
                             name="bulk_dash_%d" % k))
    for k, (z, hw, mat, yc) in enumerate(((94.0, 0.75, LIGHT, Y_FRONT - 0.25),
                                          (96.5, 0.65, PANEL, Y_FRONT - 0.1))):
        parts.append(oct_box(-190.0, 190.0, yc - hw, yc + hw,
                             z - hw, z + hw, mat, bevel=0.0,
                             name="bulk_conduit_%d" % k))
    for k, x in enumerate((-178.0, -132.0, -88.0, 0.0, 88.0, 132.0, 178.0)):
        parts.append(oct_box(x - 1.6, x + 1.6, Y_FRONT - 0.7, Y_FRONT + 0.35,
                             92.2, 98.0, HULL, bevel=0.08,
                             name="bulk_conduit_clamp_%d" % k))
    # giant octagonal vent grille high on the bulkhead
    parts.append(_p("bulk_vent_ring",
                    kit.annulus(0.0, 154.0, Y_FRONT - 1.9, Y_FRONT + 0.4,
                                13.0, 8.6, 8), HULL, 0.06))
    parts.append(_p("bulk_vent_disc",
                    kit.bell(0.0, 154.0, Y_FRONT - 1.3, Y_FRONT - 0.3,
                             8.9, 8.9, 8), LIGHT, 0.0))
    for k, zc in enumerate((150.4, 154.0, 157.6)):
        parts.append(oct_box(-8.4, 8.4, Y_FRONT - 1.55, Y_FRONT - 1.15,
                             zc - 0.55, zc + 0.55, PANEL, bevel=0.04,
                             name="bulk_vent_slat_%d" % k))

    parts.append(oct_box(-(DOOR_HALF - 0.2), DOOR_HALF - 0.2,
                         Y_FRONT_OUT - 0.25, Y_FRONT_OUT, -17.5, -16.72,
                         PANEL, bevel=0.06, name="door_apron"))
    parts.append(oct_box(-(DOOR_HALF - 4.0), DOOR_HALF - 4.0, Y_FRONT - 0.6,
                         Y_FRONT + 0.35, -16.9, -16.55, ACCENT, bevel=0.04,
                         name="door_sill"))
    for side in (-1, 1):
        tag = "l" if side < 0 else "r"
        x0, x1 = sx(side, DOOR_HALF + 4.0, DOOR_HALF + 12.0)
        parts.append(oct_box(x0, x1, Y_FRONT - 0.5, Y_FRONT_OUT - 0.1,
                             -17.9, -2.0, HULL, bevel=0.12,
                             name="door_pylon_" + tag))
        x0, x1 = sx(side, DOOR_HALF + 2.7, DOOR_HALF + 4.5)
        parts.append(oct_box(x0, x1, Y_FRONT + 0.5, Y_FRONT + 2.5, -15.0,
                             -4.0, LIGHT, bevel=0.06,
                             name="door_pylon_strip_" + tag))
        x0, x1 = sx(side, DOOR_HALF + 5.0, DOOR_HALF + 11.0)
        parts.append(oct_box(x0, x1, Y_FRONT - 0.5, Y_FRONT_OUT - 0.2,
                             -2.2, -0.5, ACCENT, bevel=0.06,
                             name="door_pylon_cap_" + tag))
    return parts


# ------------------------------------------------------------------- rear --

def _rear_vent(parts, cz, r_out, r_in, tag):
    parts.append(_p("rear_vent_ring_" + tag,
                    kit.annulus(0.0, cz, -296.9, -295.25, r_out, r_in, 8),
                    HULL, 0.06))
    parts.append(_p("rear_vent_disc_" + tag,
                    kit.bell(0.0, cz, -296.4, -295.6, r_in + 0.4, r_in + 0.4, 8),
                    LIGHT, 0.0))
    for k, dz in enumerate((-r_in * 0.45, 0.0, r_in * 0.45)):
        w = (r_in * r_in - dz * dz) ** 0.5 * 0.82
        parts.append(oct_box(-w, w, -295.92, -295.34, cz + dz - 0.5,
                             cz + dz + 0.5, PANEL, bevel=0.04,
                             name="rear_vent_slat_%s_%d" % (tag, k)))


def rear_module():
    parts = []
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for k, x in enumerate((40.0, 100.0, 155.0)):
            x0, x1 = sx(side, x - 3.5, x + 3.5)
            parts.append(oct_box(x0, x1, -296.55, -290.5, -16.87, 180.25, HULL,
                                 bevel=0.14,
                                 name="rear_rib_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 52.0, 122.0)
        parts.append(oct_box(x0, x1, -296.6, -292.5, -14.0, 2.0, HULL,
                             bevel=0.12, name="rear_locker_" + tag))
        x0, x1 = sx(side, 55.0, 119.0)
        parts.append(oct_box(x0, x1, -292.65, -291.8, -12.4, 0.4, PANEL,
                             bevel=0.08, name="rear_locker_door_" + tag))
        x0, x1 = sx(side, 80.0, 94.0)
        parts.append(oct_box(x0, x1, -291.9, -291.4, -8.0, -5.0, ACCENT,
                             bevel=0.06, name="rear_locker_tab_" + tag))
        x0, x1 = sx(side, 54.0, 124.0)
        parts.append(oct_box(x0, x1, -296.6, -293.0, 72.0, 96.0, PANEL,
                             bevel=0.10, name="rear_upper_cab_" + tag))
        x0, x1 = sx(side, 62.0, 116.0)
        parts.append(oct_box(x0, x1, -293.1, -292.6, 77.0, 91.0, LIGHT,
                             bevel=0.06, name="rear_upper_pane_" + tag))
        for k, xc in enumerate((70.0, 89.0, 108.0)):
            x0, x1 = sx(side, xc - 0.5, xc + 0.5)
            parts.append(oct_box(x0, x1, -292.7, -292.3, 74.0, 94.0, HULL,
                                 bevel=0.04,
                                 name="rear_upper_mull_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 58.0, 120.0)
        parts.append(oct_box(x0, x1, -296.6, -292.9, 104.0, 120.0, HULL,
                             bevel=0.10, name="rear_upper_cab2_" + tag))
        x0, x1 = sx(side, 68.0, 110.0)
        parts.append(oct_box(x0, x1, -293.0, -292.55, 108.0, 116.0, LIGHT,
                             bevel=0.06, name="rear_upper_vent_" + tag))
        for k, zc in enumerate((110.0, 112.5, 115.0)):
            x0, x1 = sx(side, 70.0, 108.0)
            parts.append(oct_box(x0, x1, -292.6, -292.35, zc - 0.35,
                                 zc + 0.35, PANEL, bevel=0.0,
                                 name="rear_upper_slat_%s_%d" % (tag, k)))
    parts.append(oct_box(-190.0, 190.0, -296.7, -295.6, 13.0, 19.0, HULL,
                         bevel=0.10, name="rear_belt_mid"))
    parts.append(oct_box(-190.0, 190.0, -296.65, -295.9, 34.0, 37.5, LIGHT,
                         bevel=0.08, name="rear_belt_up"))
    parts.append(oct_box(-190.0, 190.0, -296.7, -295.55, 56.0, 62.0, HULL,
                         bevel=0.10, name="rear_belt_top"))
    parts.append(oct_box(-190.0, 190.0, -296.65, -295.85, 99.0, 105.0, HULL,
                         bevel=0.10, name="rear_belt_hi_a"))
    parts.append(oct_box(-190.0, 190.0, -296.7, -295.7, 128.0, 134.0, PANEL,
                         bevel=0.10, name="rear_belt_hi_b"))
    parts.append(oct_box(-190.0, 190.0, -296.65, -295.8, 158.0, 164.0, HULL,
                         bevel=0.10, name="rear_belt_hi_c"))
    parts.append(oct_box(-24.0, 24.0, -296.6, -291.8, -13.0, 12.0, HULL,
                         bevel=0.15, name="rear_hatch"))
    parts.append(oct_box(-20.0, 20.0, -291.9, -291.1, -11.0, 9.5, PANEL,
                         bevel=0.10, name="rear_hatch_door"))
    parts.append(oct_box(-0.8, 0.8, -291.35, -290.85, -10.8, 9.2, HULL,
                         bevel=0.06, name="rear_hatch_seam"))
    parts.append(oct_box(-16.0, 16.0, -291.2, -290.95, -2.0, 2.0, ACCENT,
                         bevel=0.04, name="rear_hatch_stripe"))
    parts.append(oct_box(-16.0, 16.0, -291.2, -290.95, 5.0, 7.0, LIGHT,
                         bevel=0.04, name="rear_hatch_light"))
    pipes = ((46.0, 0.9, LIGHT, -295.9),
             (48.5, 0.75, PANEL, -296.0),
             (51.0, 0.6, LIGHT, -295.85),
             (142.0, 0.85, LIGHT, -295.8),
             (145.0, 0.7, PANEL, -295.95),
             (148.0, 0.55, LIGHT, -295.92))
    for k, (z, hw, mat, yc) in enumerate(pipes):
        parts.append(oct_box(-188.0, 188.0, yc - hw, yc + hw, z - hw,
                             z + hw, mat, bevel=0.0,
                             name="rear_pipe_%d" % k))
    for k, x in enumerate((-170.0, -125.0, -70.0, 0.0, 70.0, 125.0, 170.0)):
        parts.append(oct_box(x - 2.4, x + 2.4, -296.4, -294.8, 44.8, 52.2,
                             HULL, bevel=0.08,
                             name="rear_pipe_clamp_%d" % k))
        parts.append(oct_box(x - 2.2, x + 2.2, -296.4, -294.9, 140.6,
                             149.2, HULL, bevel=0.08,
                             name="rear_pipe_clamp_hi_%d" % k))
    parts.append(oct_box(-187.5, 187.5, -295.7, -292.4, 57.0, 63.0, PANEL,
                         bevel=0.10, name="rear_duct"))
    for k, x in enumerate((-150.0, -75.0, 0.0, 75.0, 150.0)):
        parts.append(oct_box(x - 1.8, x + 1.8, -296.1, -292.1, 55.6, 64.2,
                             HULL, bevel=0.08,
                             name="rear_duct_collar_%d" % k))
    parts.append(oct_box(-186.0, 186.0, -295.9, -292.2, 166.0, 174.0, PANEL,
                         bevel=0.10, name="rear_duct_hi"))
    for k, x in enumerate((-150.0, -75.0, 0.0, 75.0, 150.0)):
        parts.append(oct_box(x - 1.8, x + 1.8, -296.2, -291.9, 164.5, 175.4,
                             HULL, bevel=0.08,
                             name="rear_duct_hi_collar_%d" % k))
    _rear_vent(parts, 82.0, 13.0, 8.8, "lo")
    _rear_vent(parts, 115.0, 11.5, 7.6, "hi")
    parts.append(oct_box(-190.0, 190.0, -296.1, -295.2, -16.3, -14.8, ACCENT,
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
