"""Geometry modules for the station interior dock bay (assets/models/dock_bay.glb).

Authored in Blender's frame: X right, Y along the bay (ship bow = +Y), Z up.
The bay is centred on the origin: the deck top sits at z = -9.6, the ceiling
underside at z = +10.4, the interior walls at x = +/-13.9, the open mouth at
y = -24 and the far hangar door bulkhead at y = 22..24.  Every volume follows
the station's angular language: 8-point lofted sections, chamfered plates,
exposed trusses, 8-sided pipes and drums only.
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

X_IN = 13.9
X_OUT = 15.0
Y_MOUTH = -24.0
Y_FRONT = 22.0
Y_BACK = 24.0
Z_FLOOR = -9.6
Z_BASE = -10.5
Z_CEIL = 10.4
Z_ROOF = 10.9
DOOR_HALF = 6.95
DOOR_TOP = 5.55

RIBS = (-21.0, -14.5, -8.0, -1.5, 5.0, 11.5, 18.0)
BAYS = (-17.75, -11.25, -4.75, 1.75, 8.25, 14.75)
BAY_HALF = 2.5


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


def oct_box(x0, x1, y0, y1, z0, z1, material, bevel=0.03, name="box"):
    """Axis-aligned chamfered block with distinct face planes on each axis."""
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
    """Sorted X span for a mirrored pair of coordinates."""
    a *= side
    b *= side
    return (a, b) if a <= b else (b, a)


def bar(p0, p1, half_w, half_t, material, bevel=0.015, name="bar",
        taper=1.0, profile=section_oct):
    s0 = (half_w, half_t, half_t)
    s1 = (half_w * taper, half_t * taper, half_t * taper)
    return _p(name, kit.strut(p0, p1, s0, s1, profile), material, bevel)


def pipe_y(cx, cz, y0, y1, radius, material, bevel=0.0, name="pipe"):
    """Eight-sided conduit along Y."""
    return _p(name, kit.bell(cx, cz, y0, y1, radius, radius, 8),
              material, bevel)


# ------------------------------------------------------------------ floor --

def floor_module():
    parts = []
    parts.append(oct_box(-14.0, 14.0, Y_MOUTH, 21.95, Z_BASE, Z_FLOOR,
                         PANEL, bevel=0.03, name="deck_main"))

    for i, yc in enumerate([-17.5 + 4.0 * k for k in range(9)]):
        parts.append(oct_box(-0.14, 0.14, yc - 0.75, yc + 0.75,
                             -9.64, -9.52, ACCENT, bevel=0.0,
                             name="deck_dash_%d" % i))

    for side in (-1, 1):
        x0, x1 = sx(side, 5.52, 5.90)
        parts.append(oct_box(x0, x1, -20.2, 20.8, -9.64, -9.52,
                             ACCENT, bevel=0.0, name="deck_guide"))
        x0, x1 = sx(side, 8.60, 8.92)
        parts.append(oct_box(x0, x1, -23.4, 21.5, -9.64, -9.44,
                             LIGHT, bevel=0.015, name="deck_curb"))
        for i, yc in enumerate((-11.0, 2.0, 12.5)):
            x0, x1 = sx(side, 9.45, 13.35)
            parts.append(oct_box(x0, x1, yc - 2.3, yc + 2.3, -9.64, -9.51,
                                 HULL if i % 2 == 0 else PANEL,
                                 bevel=0.015,
                                 name="deck_plate_%d" % i))

    for i, (cx, cy) in enumerate(((4.95, -8.9), (-4.95, -8.9),
                                  (4.95, 8.9), (-4.95, 8.9))):
        parts.append(bar((cx - 0.75, cy - 0.35, -9.55),
                         (cx - 0.02, cy + 0.45, -9.55), 0.15, 0.055, ACCENT,
                         bevel=0.0, name="deck_chev_a_%d" % i))
        parts.append(bar((cx + 0.75, cy - 0.35, -9.565),
                         (cx + 0.02, cy + 0.45, -9.565), 0.15, 0.055, ACCENT,
                         bevel=0.0, name="deck_chev_b_%d" % i))

    for i in range(5):
        y = 18.3 + i * 0.7
        parts.append(oct_box(-3.4, 3.4, y, y + 0.32, -9.64, -9.52,
                             ACCENT, bevel=0.0, name="deck_zebra_%d" % i))
    return parts


def berth_module():
    parts = []
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, 3.00, 4.45)
        parts.append(oct_box(x0, x1, -9.3, 9.3, -9.65, -8.55, HULL,
                             bevel=0.04, name="skid_base_" + tag))
        x0, x1 = sx(side, 3.18, 4.25)
        parts.append(oct_box(x0, x1, -8.15, 8.15, -8.7, -5.85, HULL,
                             bevel=0.04, name="skid_rail_" + tag))
        x0, x1 = sx(side, 3.42, 4.02)
        parts.append(oct_box(x0, x1, -7.8, 7.8, -5.96, -5.58, LIGHT,
                             bevel=0.025, name="skid_cap_" + tag))
        for i, yc in enumerate((-6.2, -2.1, 2.1, 6.2)):
            x0, x1 = sx(side, 2.45, 4.75)
            parts.append(oct_box(x0, x1, yc - 0.62, yc + 0.62,
                                 -6.05, -5.05, PANEL, bevel=0.04,
                                 name="clamp_pod_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 2.62, 4.58)
            parts.append(oct_box(x0, x1, yc - 0.44, yc + 0.44,
                                 -5.12, -4.94, LIGHT, bevel=0.02,
                                 name="clamp_cap_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 2.48, 2.98)
            parts.append(oct_box(x0, x1, yc - 0.32, yc + 0.32,
                                 -5.3, -4.66, ACCENT, bevel=0.03,
                                 name="clamp_jaw_%s_%d" % (tag, i)))

    for i, yc in enumerate((-4.15, 4.15)):
        parts.append(oct_box(-3.3, 3.3, yc - 0.3, yc + 0.3,
                             -9.67, -8.95, PANEL, bevel=0.03,
                             name="berth_tie_%d" % i))
    parts.append(oct_box(-0.28, 0.28, -7.4, 7.4, -9.66, -9.42, LIGHT,
                         bevel=0.02, name="berth_conduit"))
    return parts


# ------------------------------------------------------------------ walls --

def _rib(parts, side):
    tag = "p" if side > 0 else "s"
    for i, yc in enumerate(RIBS):
        x0, x1 = sx(side, 12.75, 13.95)
        parts.append(oct_box(x0, x1, yc - 0.55, yc + 0.55, -9.66, 10.42,
                             HULL, bevel=0.045,
                             name="rib_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 12.58, 12.80)
        parts.append(oct_box(x0, x1, yc - 0.22, yc + 0.22, -8.6, 9.5,
                             LIGHT, bevel=0.02,
                             name="rib_strip_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 12.28, 13.92)
        parts.append(oct_box(x0, x1, yc - 0.95, yc + 0.95, -9.68, -8.78,
                             PANEL, bevel=0.03,
                             name="rib_plinth_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 12.16, 12.34)
        parts.append(oct_box(x0, x1, yc - 0.5, yc + 0.5, -9.32, -9.0,
                             ACCENT, bevel=0.012,
                             name="rib_base_tab_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 12.50, 12.76)
        parts.append(oct_box(x0, x1, yc - 0.3, yc + 0.3, 4.9, 5.4,
                             ACCENT, bevel=0.012,
                             name="rib_mark_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 12.35, 13.92)
        parts.append(oct_box(x0, x1, yc - 0.9, yc + 0.9, 9.35, 10.45,
                             HULL, bevel=0.03,
                             name="rib_bracket_%s_%d" % (tag, i)))


def _wall_bands(parts, side):
    tag = "p" if side > 0 else "s"
    x0, x1 = sx(side, 13.9, X_OUT)
    parts.append(oct_box(x0, x1, -23.95, Y_FRONT, -10.45, 10.6,
                         PANEL, bevel=0.02, name="wall_base_" + tag))
    x0, x1 = sx(side, 13.55, 13.93)
    parts.append(oct_box(x0, x1, -23.8, 21.8, 3.35, 4.15, HULL,
                         bevel=0.03, name="wall_belt_hi_" + tag))
    x0, x1 = sx(side, 13.62, 13.93)
    parts.append(oct_box(x0, x1, -23.8, 21.8, -2.75, -2.25, LIGHT,
                         bevel=0.025, name="wall_belt_lo_" + tag))
    x0, x1 = sx(side, 13.60, 13.93)
    parts.append(oct_box(x0, x1, -23.8, 21.8, 9.3, 10.1, HULL,
                         bevel=0.025, name="wall_band_top_" + tag))


def _catwalk(parts, side, idx, c, railing):
    tag = "p" if side > 0 else "s"
    x0, x1 = sx(side, 11.0, 13.94)
    parts.append(oct_box(x0, x1, c - 2.02, c + 2.02, -6.72, -6.35,
                         LIGHT, bevel=0.025,
                         name="cat_deck_%s_%d" % (tag, idx)))
    x0, x1 = sx(side, 10.86, 11.08)
    parts.append(oct_box(x0, x1, c - 2.05, c + 2.05, -6.80, -6.30,
                         HULL, bevel=0.02,
                         name="cat_fascia_%s_%d" % (tag, idx)))
    parts.append(bar((side * 13.8, c, -7.7), (side * 11.1, c, -6.68),
                     0.16, 0.14, HULL, bevel=0.015,
                     name="cat_bracket_%s_%d" % (tag, idx)))
    if railing:
        x0, x1 = sx(side, 11.04, 11.18)
        parts.append(oct_box(x0, x1, c - 1.92, c + 1.92, -4.90, -4.70,
                             LIGHT, bevel=0.015,
                             name="cat_rail_%s_%d" % (tag, idx)))
        for k, yc in enumerate((c - 1.7, c + 1.7)):
            parts.append(oct_box(x0, x1, yc - 0.07, yc + 0.07,
                                 -6.36, -4.88, LIGHT, bevel=0.0,
                                 name="cat_post_%s_%d_%d" % (tag, idx, k)))


def _console(parts, side, idx, c):
    tag = "p" if side > 0 else "s"
    x0, x1 = sx(side, 12.45, 13.5)
    parts.append(oct_box(x0, x1, c - 0.95, c + 0.95, -6.38, -5.38,
                         PANEL, bevel=0.03,
                         name="console_body_%s_%d" % (tag, idx)))
    x0, x1 = sx(side, 12.28, 13.56)
    parts.append(oct_box(x0, x1, c - 1.0, c + 1.0, -5.42, -5.22,
                         LIGHT, bevel=0.025,
                         name="console_top_%s_%d" % (tag, idx)))
    x0, x1 = sx(side, 12.22, 12.42)
    parts.append(oct_box(x0, x1, c - 0.72, c + 0.72, -5.34, -5.17,
                         ACCENT, bevel=0.01,
                         name="console_key_%s_%d" % (tag, idx)))
    parts.append(bar((side * 12.62, c, -5.22), (side * 13.05, c, -4.5),
                     0.7, 0.075, PANEL, bevel=0.02,
                     name="console_frame_%s_%d" % (tag, idx)))
    ox, oz = -side * 0.085, 0.06
    parts.append(bar((side * 12.56 + ox, c, -5.24 + oz),
                     (side * 12.99 + ox, c, -4.52 + oz),
                     0.56, 0.026, LIGHT, bevel=0.0,
                     name="console_screen_%s_%d" % (tag, idx)))
    x0, x1 = sx(side, 13.6, 13.94)
    parts.append(oct_box(x0, x1, c + 1.15, c + 1.95, -6.38, -4.7,
                         HULL, bevel=0.025,
                         name="console_side_%s_%d" % (tag, idx)))


def _cabinet(parts, side, idx, c):
    tag = "p" if side > 0 else "s"
    x0, x1 = sx(side, 13.0, 13.86)
    parts.append(oct_box(x0, x1, c - 0.9, c + 0.9, -6.38, -3.25,
                         PANEL, bevel=0.03,
                         name="cab_body_%s_%d" % (tag, idx)))
    for k, (a, b) in enumerate(((c - 0.78, c - 0.06), (c + 0.06, c + 0.78))):
        x0, x1 = sx(side, 12.90, 13.04)
        parts.append(oct_box(x0, x1, a, b, -6.05, -3.55, HULL,
                             bevel=0.02,
                             name="cab_door_%s_%d_%d" % (tag, idx, k)))
    for k in range(2):
        x0, x1 = sx(side, 12.84, 12.93)
        z = -4.2 - k * 0.42
        parts.append(oct_box(x0, x1, c - 0.62, c + 0.35, z, z + 0.14,
                             LIGHT, bevel=0.0,
                             name="cab_vent_%s_%d_%d" % (tag, idx, k)))
    x0, x1 = sx(side, 12.82, 12.93)
    parts.append(oct_box(x0, x1, c + 0.3, c + 0.65, -5.15, -4.8,
                         ACCENT, bevel=0.012,
                         name="cab_tab_%s_%d" % (tag, idx)))


def _floor_unit(parts, side, idx, c):
    tag = "p" if side > 0 else "s"
    x0, x1 = sx(side, 12.55, 13.86)
    parts.append(oct_box(x0, x1, c - 1.85, c + 1.85, -9.63, -6.88,
                         PANEL, bevel=0.03,
                         name="unit_body_%s_%d" % (tag, idx)))
    x0, x1 = sx(side, 12.42, 12.6)
    parts.append(oct_box(x0, x1, c - 1.9, c + 1.9, -7.0, -6.81,
                         LIGHT, bevel=0.02,
                         name="unit_trim_%s_%d" % (tag, idx)))
    for k in range(2):
        a = c - 1.7 + k * 1.72
        x0, x1 = sx(side, 12.42, 12.58)
        parts.append(oct_box(x0, x1, a, a + 1.56, -9.35, -7.18,
                             HULL if k != 1 else LIGHT,
                             bevel=0.02,
                             name="unit_door_%s_%d_%d" % (tag, idx, k)))
    x0, x1 = sx(side, 12.36, 12.47)
    parts.append(oct_box(x0, x1, c - 0.05, c + 0.25, -9.05, -8.2,
                         ACCENT, bevel=0.01,
                         name="unit_tab_%s_%d" % (tag, idx)))


def _wall_screen(parts, side, idx, c):
    tag = "p" if side > 0 else "s"
    x0, x1 = sx(side, 13.56, 13.92)
    parts.append(oct_box(x0, x1, c - 1.25, c + 1.25, -5.25, -3.65,
                         HULL, bevel=0.03,
                         name="wscreen_frame_%s_%d" % (tag, idx)))
    x0, x1 = sx(side, 13.44, 13.58)
    parts.append(oct_box(x0, x1, c - 1.05, c + 1.05, -5.02, -3.88,
                         LIGHT, bevel=0.015,
                         name="wscreen_pane_%s_%d" % (tag, idx)))
    x0, x1 = sx(side, 13.40, 13.47)
    parts.append(oct_box(x0, x1, c + 0.55, c + 0.95, -4.35, -4.05,
                         ACCENT, bevel=0.01,
                         name="wscreen_tab_%s_%d" % (tag, idx)))


def _ladder(parts, side, idx, yc):
    tag = "p" if side > 0 else "s"
    for k, dy in enumerate((-0.36, 0.36)):
        parts.append(oct_box(side * 10.92, side * 11.04, yc + dy - 0.05,
                             yc + dy + 0.05, -9.62, -6.32,
                             LIGHT, bevel=0.0,
                             name="ladder_rail_%s_%d_%d" % (tag, idx, k)))
    for k in range(4):
        z = -9.0 + k * 0.62
        parts.append(oct_box(side * 10.93, side * 11.05, yc - 0.33,
                             yc + 0.33, z, z + 0.1, LIGHT, bevel=0.0,
                             name="ladder_rung_%s_%d_%d" % (tag, idx, k)))


def _wall_pipes(parts, side):
    tag = "p" if side > 0 else "s"
    runs = ((13.22, 7.30, 0.14, LIGHT), (13.28, 7.72, 0.11, PANEL),
            (13.20, 8.08, 0.12, LIGHT))
    for k, (px, pz, r, mat) in enumerate(runs):
        parts.append(_p("wall_pipe_%s_%d" % (tag, k),
                        kit.bell(side * px, pz, -23.7, 21.98, r, r, 8),
                        mat, 0.0))
    for i, yc in enumerate(RIBS):
        x0, x1 = sx(side, 13.02, 13.5)
        parts.append(oct_box(x0, x1, yc - 0.24, yc + 0.24, 7.05, 8.3,
                             HULL, bevel=0.02,
                             name="pipe_clamp_%s_%d" % (tag, i)))
    for k, idx in enumerate((1, 4)):
        c = BAYS[idx]
        x0, x1 = sx(side, 12.95, 13.55)
        parts.append(oct_box(x0, x1, c - 0.55, c + 0.55, 6.9, 8.4,
                             HULL, bevel=0.03,
                             name="jbox_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 12.82, 13.0)
        parts.append(oct_box(x0, x1, c - 0.34, c + 0.34, 7.35, 7.95,
                             LIGHT, bevel=0.0,
                             name="jbox_pane_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 12.86, 12.99)
        parts.append(oct_box(x0, x1, c - 0.3, c + 0.3, 7.05, 7.2,
                             ACCENT, bevel=0.0,
                             name="jbox_tab_%s_%d" % (tag, k)))


def _bay_upper(parts, side, idx, c):
    tag = "p" if side > 0 else "s"
    x0, x1 = sx(side, 13.66, 13.94)
    parts.append(oct_box(x0, x1, c - 2.08, c + 2.08, 4.35, 6.9,
                         HULL, bevel=0.03,
                         name="bay_upper_%s_%d" % (tag, idx)))
    if (idx + (1 if side > 0 else 0)) % 2 == 0:
        x0, x1 = sx(side, 13.48, 13.68)
        parts.append(oct_box(x0, x1, c - 0.24, c + 0.24, 4.6, 6.6,
                             ACCENT, bevel=0.012,
                             name="bay_stripe_%s_%d" % (tag, idx)))
    if idx % 3 == 0:
        x0, x1 = sx(side, 13.50, 13.7)
        parts.append(oct_box(x0, x1, c - 1.5, c + 1.5, 4.75, 6.45,
                             PANEL, bevel=0.015,
                             name="bay_vent_%s_%d" % (tag, idx)))
        for k in range(2):
            x0, x1 = sx(side, 13.42, 13.53)
            z = 5.0 + k * 0.7
            parts.append(oct_box(x0, x1, c - 1.3, c + 1.3, z, z + 0.2,
                                 LIGHT, bevel=0.0,
                                 name="bay_slat_%s_%d_%d" % (tag, idx, k)))


def wall_module(side):
    parts = []
    _wall_bands(parts, side)
    _rib(parts, side)
    for idx, c in enumerate(BAYS):
        _bay_upper(parts, side, idx, c)
        railing = idx in (0, 3, 5)
        _catwalk(parts, side, idx, c, railing)
        if side > 0:
            if idx in (0, 2, 4):
                _floor_unit(parts, side, idx + 10, c)
            if idx == 1:
                _console(parts, side, idx, c)
                _floor_unit(parts, side, idx + 20, c)
            elif idx == 3:
                _console(parts, side, idx, c)
            elif idx == 5:
                _cabinet(parts, side, idx, c)
                _floor_unit(parts, side, idx + 30, c)
            elif idx in (0, 2, 4):
                _cabinet(parts, side, idx + 40, c)
            if idx == 4:
                _wall_screen(parts, side, idx, c)
        else:
            if idx in (0, 2, 4):
                _floor_unit(parts, side, idx + 50, c)
            if idx == 1:
                _console(parts, side, idx, c)
            elif idx == 3:
                _console(parts, side, idx, c)
            elif idx == 5:
                _cabinet(parts, side, idx, c)
            elif idx in (0, 2, 4):
                _cabinet(parts, side, idx + 60, c)
            if idx in (0, 3):
                _wall_screen(parts, side, idx, c)
    _ladder(parts, side, 2, BAYS[2] - 1.7)
    _wall_pipes(parts, side)
    return parts


# ---------------------------------------------------------------- ceiling --

def ceiling_module():
    parts = []
    parts.append(oct_box(-13.95, 13.95, -23.8, 21.95, Z_CEIL, Z_ROOF,
                         PANEL, bevel=0.03, name="roof_slab"))


    for i, yc in enumerate((-20.0, -13.5, -7.0, -0.5, 6.0, 12.5, 19.0)):
        parts.append(oct_box(-13.97, 13.97, yc - 0.36, yc + 0.36, 9.5, 10.43,
                             HULL, bevel=0.035,
                             name="ceil_rib_%d" % i))

    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, 6.95, 7.85)
        parts.append(oct_box(x0, x1, -23.6, 21.86, 8.55, 9.7, HULL,
                             bevel=0.03, name="ceil_girder_" + tag))
        x0, x1 = sx(side, 6.72, 8.08)
        parts.append(oct_box(x0, x1, -23.5, 21.78, 8.26, 8.6, LIGHT,
                             bevel=0.025, name="ceil_girder_flange_" + tag))
        for i, yc in enumerate((-21.5, -16.0, -10.5, -5.0, 0.5, 6.0, 11.5, 17.0)):
            x0, x1 = sx(side, 7.08, 7.72)
            parts.append(oct_box(x0, x1, yc - 0.24, yc + 0.24, 9.62, 10.46,
                                 HULL, bevel=0.02,
                                 name="ceil_hanger_%s_%d" % (tag, i)))
        x0, x1 = sx(side, 10.65, 11.95)
        parts.append(oct_box(x0, x1, -23.4, 21.8, 8.25, 9.45, PANEL,
                             bevel=0.03, name="ceil_duct_" + tag))
        x0, x1 = sx(side, 10.55, 12.05)
        for k, yc in enumerate((-20.0, -13.5, -7.0, -0.5, 6.0, 12.5, 18.5)):
            parts.append(oct_box(x0, x1, yc - 0.22, yc + 0.22, 8.14, 9.56,
                                 HULL, bevel=0.025,
                                 name="duct_collar_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 8.55, 8.81)
        parts.append(pipe_y(side * 8.68, 8.0, -23.4, 21.98, 0.14, LIGHT,
                            name="ceil_pipe_%s_a" % tag))
        x0, x1 = sx(side, 9.0, 9.24)
        parts.append(pipe_y(side * 9.12, 8.22, -23.4, 21.98, 0.11, PANEL,
                            name="ceil_pipe_%s_b" % tag))
        for k, yc in enumerate((-20.0, -13.5, -7.0, -0.5, 6.0, 12.5, 18.5)):
            x0, x1 = sx(side, 8.45, 9.35)
            parts.append(oct_box(x0, x1, yc - 0.16, yc + 0.16, 7.82, 8.4,
                                 HULL, bevel=0.0,
                                 name="ceil_pipe_clamp_%s_%d" % (tag, k)))

    # ceiling light strips: two inner rows, two outer rows
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        for i, yc in enumerate((-17.5, -10.0, -2.5, 5.0, 12.5)):
            x0, x1 = sx(side, 3.3, 4.5)
            parts.append(oct_box(x0, x1, yc - 2.1, yc + 2.1, 10.02, 10.41,
                                 PANEL, bevel=0.02,
                                 name="clamp_housing_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 3.56, 4.24)
            parts.append(oct_box(x0, x1, yc - 1.92, yc + 1.92, 9.86, 10.04,
                                 LIGHT, bevel=0.015,
                                 name="clamp_lens_%s_%d" % (tag, i)))
        for i, yc in enumerate((-17.0, -1.0, 15.0)):
            x0, x1 = sx(side, 9.0, 10.1)
            parts.append(oct_box(x0, x1, yc - 2.2, yc + 2.2, 10.02, 10.44,
                                 PANEL, bevel=0.02,
                                 name="clamp_housing_o_%s_%d" % (tag, i)))
            x0, x1 = sx(side, 9.25, 9.85)
            parts.append(oct_box(x0, x1, yc - 2.0, yc + 2.0, 9.86, 10.04,
                                 LIGHT, bevel=0.015,
                                 name="clamp_lens_o_%s_%d" % (tag, i)))

    _gantry_rails(parts)
    _gantry(parts, 4.2, True)
    _gantry(parts, -15.0, False)
    return parts


def _gantry_rails(parts):
    for side in (-1, 1):
        s = "p" if side > 0 else "s"
        x0, x1 = sx(side, 5.08, 5.72)
        parts.append(oct_box(x0, x1, -23.0, 21.6, 7.02, 7.7, PANEL,
                             bevel=0.025, name="g_rail_web_" + s))
        x0, x1 = sx(side, 4.86, 5.94)
        parts.append(oct_box(x0, x1, -22.9, 21.5, 6.84, 7.08, LIGHT,
                             bevel=0.02, name="g_rail_flange_" + s))
        for i, yr in enumerate(RIBS):
            x0, x1 = sx(side, 5.2, 5.6)
            parts.append(oct_box(x0, x1, yr - 0.2, yr + 0.2, 7.65, 10.42,
                                 HULL, bevel=0.015,
                                 name="g_rail_hanger_%s_%d" % (s, i)))


def _gantry(parts, yc, with_hook):
    tag = "a" if with_hook else "b"
    parts.append(oct_box(-6.6, 6.6, yc - 0.62, yc + 0.62, 6.98, 8.12,
                         HULL, bevel=0.04, name="g_bridge_" + tag))
    parts.append(oct_box(-6.9, 6.9, yc - 0.48, yc + 0.48, 6.78, 7.06,
                         LIGHT, bevel=0.025, name="g_bridge_flange_" + tag))
    for side in (-1, 1):
        s = "p" if side > 0 else "s"
        x0, x1 = sx(side, 5.15, 6.35)
        parts.append(oct_box(x0, x1, yc - 0.95, yc + 0.95, 6.55, 7.95,
                             PANEL, bevel=0.035,
                             name="g_truck_%s_%s" % (tag, s)))
        x0, x1 = sx(side, 6.3, 6.62)
        parts.append(oct_box(x0, x1, yc - 0.54, yc + 0.54, 6.66, 7.45,
                             ACCENT, bevel=0.02,
                             name="g_truck_cap_%s_%s" % (tag, s)))
    tx = 1.6 if with_hook else -2.4
    parts.append(oct_box(tx - 0.75, tx + 0.75, yc - 0.8, yc + 0.8,
                         6.25, 7.1, PANEL, bevel=0.03,
                         name="g_trolley_" + tag))
    parts.append(oct_box(tx - 0.5, tx + 0.5, yc - 0.86, yc - 0.76,
                         6.45, 6.9, ACCENT, bevel=0.0,
                         name="g_trolley_tab_" + tag))
    if with_hook:
        parts.append(oct_box(tx - 0.06, tx + 0.06, yc - 0.06, yc + 0.06,
                             5.4, 6.3, PANEL, bevel=0.0, name="g_cable"))
        parts.append(oct_box(tx - 0.46, tx + 0.46, yc - 0.42, yc + 0.42,
                             4.92, 5.46, LIGHT, bevel=0.03, name="g_hook"))
        for side in (-1, 1):
            xa = tx + side * 0.38 - 0.13
            xb = tx + side * 0.38 + 0.13
            parts.append(oct_box(xa, xb, yc - 0.26, yc + 0.26, 4.68, 5.02,
                                 ACCENT, bevel=0.02,
                                 name="g_claw_%d" % side))


# ------------------------------------------------------------------ front --

def front_module():
    parts = []
    parts.append(oct_box(-14.9, -6.95, 21.9, 23.6, -9.68, 10.41,
                         HULL, bevel=0.04, name="bulk_left"))
    parts.append(oct_box(6.95, 14.9, 21.9, 23.6, -9.68, 10.41,
                         HULL, bevel=0.04, name="bulk_right"))
    parts.append(oct_box(-7.05, 7.05, 22.01, 23.54, 5.5, 10.38,
                         HULL, bevel=0.04, name="bulk_top"))

    parts.append(oct_box(-8.62, -6.86, 21.32, 22.0, -9.7, 5.7,
                         HULL, bevel=0.05, name="frame_jamb_l"))
    parts.append(oct_box(6.86, 8.62, 21.32, 22.0, -9.7, 5.7,
                         HULL, bevel=0.05, name="frame_jamb_r"))
    parts.append(oct_box(-8.55, 8.55, 21.34, 22.04, 5.46, 7.4,
                         HULL, bevel=0.05, name="frame_header"))

    for side in (-1, 1):
        tag = "l" if side < 0 else "r"
        x0, x1 = sx(side, 7.32, 8.14)
        parts.append(oct_box(x0, x1, 21.16, 21.35, -8.9, 4.9, LIGHT,
                             bevel=0.015, name="frame_strip_" + tag))
        for k, z in enumerate((-9.25, 5.04)):
            parts.append(oct_box(x0, x1, 21.13, 21.35, z, z + 0.32,
                                 ACCENT, bevel=0.01,
                                 name="frame_tab_%s_%d" % (tag, k)))
    parts.append(oct_box(-6.4, 6.4, 21.16, 21.35, 6.15, 6.5, LIGHT,
                         bevel=0.015, name="frame_header_strip"))
    for k in range(5):
        xa = -5.6 + k * 2.4
        parts.append(oct_box(xa, xa + 1.5, 21.12, 21.35, 6.72, 7.1,
                             ACCENT, bevel=0.01,
                             name="frame_header_tab_%d" % k))

    parts.append(oct_box(-13.85, 13.85, 20.48, 21.25, 5.5, 6.08, HULL,
                         bevel=0.04, name="door_track"))
    parts.append(oct_box(-13.4, 13.4, 20.4, 20.52, 5.68, 5.92, LIGHT,
                         bevel=0.015, name="door_track_strip"))
    for side in (-1, 1):
        tag = "l" if side < 0 else "r"
        x0, x1 = sx(side, 7.45, 13.6)
        parts.append(oct_box(x0, x1, 20.62, 21.42, -9.45, 5.42, HULL,
                             bevel=0.045, name="door_leaf_" + tag))
        for k, dx in enumerate((8.8, 11.6)):
            x0, x1 = sx(side, dx - 0.22, dx + 0.22)
            parts.append(oct_box(x0, x1, 20.5, 20.66, -9.1, 5.1, PANEL,
                                 bevel=0.02,
                                 name="door_leaf_rib_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 7.52, 7.8)
        parts.append(oct_box(x0, x1, 20.48, 20.66, -8.4, 4.6, LIGHT,
                             bevel=0.015, name="door_leaf_edge_" + tag))
        for k in range(4):
            a = 8.0 + k * 1.22
            x0, x1 = sx(side, a, a + 0.82)
            parts.append(oct_box(x0, x1, 20.48, 20.65, -8.95, -8.35,
                                 ACCENT, bevel=0.0,
                                 name="door_leaf_dash_%s_%d" % (tag, k)))

    for side in (-1, 1):
        tag = "l" if side < 0 else "r"
        x0, x1 = sx(side, 9.6, 14.2)
        parts.append(oct_box(x0, x1, 21.75, 22.05, -8.6, -1.0, PANEL,
                             bevel=0.03, name="bulk_panel_lo_" + tag))
        x0, x1 = sx(side, 10.1, 13.8)
        parts.append(oct_box(x0, x1, 21.62, 21.78, -6.9, -2.2, HULL,
                             bevel=0.025, name="bulk_panel_mid_" + tag))
        x0, x1 = sx(side, 10.2, 13.5)
        parts.append(oct_box(x0, x1, 21.5, 21.65, -5.9, -3.0, LIGHT,
                             bevel=0.02, name="bulk_panel_in_" + tag))
        for k in range(3):
            x0, x1 = sx(side, 10.7 + k * 0.85, 11.1 + k * 0.85)
            parts.append(oct_box(x0, x1, 21.39, 21.52, -4.9, -3.9,
                                 ACCENT if k == 1 else PANEL,
                                 bevel=0.0,
                                 name="bulk_slot_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 9.2, 14.5)
        parts.append(oct_box(x0, x1, 21.74, 22.04, 8.3, 9.6, PANEL,
                             bevel=0.03, name="bulk_panel_hi_" + tag))
        x0, x1 = sx(side, 9.7, 14.0)
        parts.append(oct_box(x0, x1, 21.62, 21.78, 8.65, 9.25, LIGHT,
                             bevel=0.02, name="bulk_panel_hi_in_" + tag))

    parts.append(oct_box(-4.4, 4.4, 21.74, 22.06, 8.35, 9.15, LIGHT,
                         bevel=0.025, name="bulk_sign"))
    parts.append(oct_box(-4.9, 4.9, 21.68, 22.06, 9.35, 9.75, ACCENT,
                         bevel=0.02, name="bulk_sign_bar"))
    parts.append(oct_box(-4.9, 4.9, 21.68, 22.06, 7.72, 8.02, HULL,
                         bevel=0.02, name="bulk_sign_rail"))
    for k, x in enumerate((-2.4, 2.4)):
        parts.append(oct_box(x - 0.14, x + 0.14, 21.68, 21.8, 7.0, 7.36,
                             ACCENT if k == 0 else LIGHT,
                             bevel=0.0,
                             name="bulk_sign_post_%d" % k))

    for k, (z, hw, mat) in enumerate(((7.95, 0.16, LIGHT),
                                      (8.35, 0.13, PANEL))):
        parts.append(oct_box(-13.2, 13.2, 21.86 - hw, 21.86 + hw,
                             z - hw, z + hw, mat, bevel=0.0,
                             name="bulk_conduit_%d" % k))
    for k in range(3):
        x = -11.0 + k * 11.0
        parts.append(oct_box(x - 0.18, x + 0.18, 21.42, 22.03,
                             7.7, 8.6, HULL, bevel=0.02,
                             name="bulk_conduit_clamp_%d" % k))

    parts.append(oct_box(-7.0, 7.0, 21.9, 24.0, -10.5, -9.54, PANEL,
                         bevel=0.03, name="door_apron"))
    parts.append(oct_box(-6.4, 6.4, 21.72, 22.2, -9.64, -9.5, ACCENT,
                         bevel=0.0, name="door_sill"))
    for side in (-1, 1):
        tag = "l" if side < 0 else "r"
        x0, x1 = sx(side, 8.2, 9.6)
        parts.append(oct_box(x0, x1, 23.0, 24.0, -10.2, -3.8, HULL,
                             bevel=0.04, name="door_pylon_" + tag))
        x0, x1 = sx(side, 8.0, 8.32)
        parts.append(oct_box(x0, x1, 23.1, 23.9, -8.6, -4.2, LIGHT,
                             bevel=0.02, name="door_pylon_strip_" + tag))
        x0, x1 = sx(side, 8.35, 9.45)
        parts.append(oct_box(x0, x1, 23.05, 23.95, -3.75, -3.2, ACCENT,
                             bevel=0.02, name="door_pylon_cap_" + tag))
    return parts


# ------------------------------------------------------------------- rear --

def rear_module():
    """Aft bulkhead behind the default camera (y = -24..-23.2)."""
    parts = []
    parts.append(oct_box(-13.86, 13.86, -24.0, -23.2, -9.66, 10.42,
                         PANEL, bevel=0.04, name="aft_wall"))
    parts.append(oct_box(-13.5, 13.5, -23.28, -23.12, 3.3, 4.1, HULL,
                         bevel=0.03, name="aft_belt_hi"))
    parts.append(oct_box(-13.5, 13.5, -23.28, -23.12, -2.8, -2.3, LIGHT,
                         bevel=0.025, name="aft_belt_lo"))
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, 11.4, 12.3)
        parts.append(oct_box(x0, x1, -23.25, -22.95, -9.62, 10.36, HULL,
                             bevel=0.035, name="aft_rib_" + tag))
        x0, x1 = sx(side, 7.4, 8.0)
        parts.append(oct_box(x0, x1, -23.25, -22.95, -9.62, 10.36, HULL,
                             bevel=0.035, name="aft_rib_in_" + tag))
        for k in range(3):
            x0, x1 = sx(side, 10.1 + k * 0.42, 10.38 + k * 0.42)
            parts.append(oct_box(x0, x1, -23.22, -23.1, 6.2, 9.0,
                                 LIGHT if k != 1 else PANEL,
                                 bevel=0.0,
                                 name="aft_pipe_%s_%d" % (tag, k)))
        x0, x1 = sx(side, 8.6, 9.5)
        parts.append(oct_box(x0, x1, -23.26, -23.08, -8.9, -5.2, HULL,
                             bevel=0.03, name="aft_locker_" + tag))
        x0, x1 = sx(side, 8.72, 9.38)
        parts.append(oct_box(x0, x1, -23.14, -22.98, -8.4, -5.8, PANEL,
                             bevel=0.02, name="aft_locker_door_" + tag))
        x0, x1 = sx(side, 8.95, 9.15)
        parts.append(oct_box(x0, x1, -23.02, -22.92, -6.36, -5.96, ACCENT,
                             bevel=0.0, name="aft_locker_tab_" + tag))
    parts.append(oct_box(-4.0, 4.0, -23.3, -22.96, 4.3, 6.7, HULL,
                         bevel=0.04, name="aft_hatch"))
    parts.append(oct_box(-3.4, 3.4, -23.02, -22.88, 4.8, 6.2, PANEL,
                         bevel=0.025, name="aft_hatch_pane"))
    parts.append(oct_box(-2.2, 2.2, -22.94, -22.82, 5.35, 5.65, ACCENT,
                         bevel=0.01, name="aft_hatch_bar"))
    parts.append(oct_box(-4.6, 4.6, -23.24, -23.06, 3.6, 4.16, LIGHT,
                         bevel=0.02, name="aft_hatch_light"))
    parts.append(oct_box(-12.6, 12.6, -23.26, -23.1, 9.2, 9.8, HULL,
                         bevel=0.025, name="aft_band_top"))
    return parts


# --------------------------------------------------------- service props --

def service_module():
    """Door-side service cabins, crates, tanks and floor equipment."""
    parts = []
    for side in (-1, 1):
        tag = "p" if side > 0 else "s"
        x0, x1 = sx(side, 10.15, 13.86)
        parts.append(oct_box(x0, x1, 18.3, 21.96, -9.62, -1.25, HULL,
                             bevel=0.045, name="cabin_body_" + tag))
        x0, x1 = sx(side, 10.35, 13.66)
        parts.append(oct_box(x0, x1, 18.05, 18.34, -1.35, -0.85, PANEL,
                             bevel=0.035, name="cabin_roof_" + tag))
        x0, x1 = sx(side, 11.1, 12.6)
        parts.append(oct_box(x0, x1, 18.18, 18.8, -0.9, -0.35, LIGHT,
                             bevel=0.03, name="cabin_vent_" + tag))
        x0, x1 = sx(side, 10.6, 11.7)
        parts.append(oct_box(x0, x1, 18.2, 18.32, -9.5, -5.85, PANEL,
                             bevel=0.025, name="cabin_door_" + tag))
        x0, x1 = sx(side, 10.42, 10.66)
        parts.append(oct_box(x0, x1, 18.15, 18.31, -9.48, -5.83, LIGHT,
                             bevel=0.015, name="cabin_door_l_" + tag))
        x0, x1 = sx(side, 11.64, 11.88)
        parts.append(oct_box(x0, x1, 18.15, 18.31, -9.48, -5.83, LIGHT,
                             bevel=0.015, name="cabin_door_r_" + tag))
        x0, x1 = sx(side, 10.86, 11.44)
        parts.append(oct_box(x0, x1, 18.12, 18.24, -7.8, -7.3, ACCENT,
                             bevel=0.0, name="cabin_door_bar_" + tag))
        x0, x1 = sx(side, 12.05, 13.3)
        parts.append(oct_box(x0, x1, 18.1, 18.34, -5.75, -4.9, PANEL,
                             bevel=0.025, name="cabin_win_frame_" + tag))
        x0, x1 = sx(side, 12.18, 13.17)
        parts.append(oct_box(x0, x1, 18.0, 18.12, -5.58, -5.07, LIGHT,
                             bevel=0.015, name="cabin_win_" + tag))
        x0, x1 = sx(side, 12.4, 12.95)
        parts.append(oct_box(x0, x1, 17.98, 18.06, -4.55, -4.25, ACCENT,
                             bevel=0.0, name="cabin_lamp_" + tag))
        x0, x1 = sx(side, 12.75, 13.25)
        parts.append(oct_box(x0, x1, 19.4, 20.4, -0.9, 0.15, PANEL,
                             bevel=0.03, name="cabin_stack_" + tag))
        x0, x1 = sx(side, 12.6, 13.4)
        parts.append(oct_box(x0, x1, 19.25, 20.55, 0.1, 0.32, LIGHT,
                             bevel=0.02, name="cabin_stack_cap_" + tag))
        x0, x1 = sx(side, 11.2, 13.8)
        parts.append(oct_box(x0, x1, 18.14, 18.34, -2.4, -1.9, PANEL,
                             bevel=0.02, name="cabin_band_" + tag))
        parts.append(bar((side * 11.6, 18.25, -1.7), (side * 11.6, 18.25, 3.0),
                         0.16, 0.16, LIGHT, bevel=0.0,
                         name="cabin_riser_a_" + tag))
        parts.append(bar((side * 12.2, 18.25, -1.7), (side * 12.2, 18.25, 3.0),
                         0.12, 0.12, PANEL, bevel=0.0,
                         name="cabin_riser_b_" + tag))

    crates = (
        (1, 12.0, 13.2, 0.55, 1.75, -9.6, -8.45, HULL),
        (1, 12.05, 13.15, 0.7, 1.6, -8.35, -7.4, PANEL),
        (1, 10.65, 11.75, 0.9, 2.0, -9.6, -8.6, PANEL),
        (1, 10.5, 11.45, -2.5, -1.3, -9.6, -8.5, PANEL),
        (-1, 11.9, 13.1, 0.4, 1.6, -9.6, -8.45, HULL),
        (-1, 12.3, 13.25, 0.75, 1.65, -8.35, -7.35, PANEL),
        (-1, 10.6, 11.55, 0.55, 1.5, -9.6, -8.65, PANEL),
    )
    for i, (side, xa, xb, ya, yb, za, zb, mat) in enumerate(crates):
        x0, x1 = sx(side, xa, xb)
        parts.append(oct_box(x0, x1, ya, yb, za - 0.05, zb, mat,
                             bevel=0.045, name="crate_%d" % i))
        parts.append(oct_box(x0 - 0.04, x1 + 0.04, ya - 0.05, yb + 0.05,
                             zb - 0.42, zb - 0.24, ACCENT,
                             bevel=0.015, name="crate_band_%d" % i))
    for i, (side, yc, mat) in enumerate(((-1, -11.9, LIGHT),
                                         (-1, -10.5, PANEL),
                                         (-1, 14.2, LIGHT),
                                         (-1, 15.6, PANEL))):
        cx = side * 12.9
        parts.append(_p("tank_%d" % i,
                        kit.bell(cx, -8.45, yc - 0.6, yc + 0.6, 0.58, 0.58, 8),
                        mat, 0.02))
        for k, dy in enumerate((-0.34, 0.34)):
            parts.append(_p("tank_band_%d_%d" % (i, k),
                            kit.bell(cx, -8.45, yc + dy - 0.1, yc + dy + 0.1,
                                     0.66, 0.66, 8), HULL, 0.015))
        x0, x1 = sx(side, 12.2, 13.5)
        parts.append(oct_box(x0, x1, yc - 0.64, yc + 0.64, -9.63, -9.15,
                             PANEL, bevel=0.025, name="tank_saddle_%d" % i))
    x0, x1 = sx(1, 10.4, 11.5)
    parts.append(oct_box(x0, x1, 2.7, 4.7, -9.63, -8.9, PANEL,
                         bevel=0.03, name="pallet_a"))
    x0, x1 = sx(1, 10.55, 11.35)
    parts.append(oct_box(x0, x1, 2.95, 4.45, -8.94, -8.0, LIGHT,
                         bevel=0.035, name="pallet_load"))
    x0, x1 = sx(-1, 10.9, 11.9)
    parts.append(oct_box(x0, x1, 2.9, 4.0, -9.62, -8.95, HULL,
                         bevel=0.035, name="equip_case"))
    return parts
