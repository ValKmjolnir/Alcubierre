"""Faceted dreadnought module vocabulary: 3000 m heavy-gun spinal battery hull.

Design statement -- heavy, armoured, deliberate.  One continuous faceted hull
carries an oversized forward spinal-gun shroud and spear prow, broad layered
flank bastions, a flush stepped command block, two banks of stacked radiator
vanes and a five-bell stern cluster, so the silhouette reads as a heavy-gun
dreadnought rather than a scaled escort.  Functional story: the fore spine
platform and the aft high platform each mount a capital socket, four flank pads
mount large dorsal sockets, two ventral sponsons mount large down sockets and
four shoulder pads mount small sockets; the prow shroud protects the spinal
battery, and the radiator banks shed heat from the main drive.  Forbidden:
plain cuboids, smooth cylinders, vertical masts or towers, modelled weapon
barrels, and detached floating blocks.  Visual events: an orange brow visor on
the prow shroud, twin orange channel lines along the spinal ridge, restrained
orange flank seams, orange radiator tips and orange bell rims.

Authored in Blender's frame -- nose along +Y, up along +Z.  Every section is an
eight-point kit profile (section8 / section_spar); octagonal rings, discs and
bells use eight segments.  Add-on blocks sink into their parent or stand proud,
so no two visible faces share a plane.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

DREADNOUGHT_PALETTE = dict(sm.STATION_PALETTE)

# Main hull stations: (y, cx, cz, half_w, top, bottom), section8.
HULL_MAIN = [
    (1380.0, 0.0, 0.0, 18.0, 20.0, 14.0),
    (1260.0, 0.0, 0.0, 44.0, 36.0, 26.0),
    (1120.0, 0.0, 0.0, 76.0, 52.0, 34.0),
    (960.0, 0.0, 0.0, 102.0, 62.0, 42.0),
    (760.0, 0.0, 0.0, 124.0, 70.0, 48.0),
    (520.0, 0.0, 0.0, 144.0, 78.0, 54.0),
    (240.0, 0.0, 0.0, 158.0, 82.0, 58.0),
    (-100.0, 0.0, 0.0, 164.0, 82.0, 60.0),
    (-440.0, 0.0, 0.0, 162.0, 80.0, 60.0),
    (-760.0, 0.0, 0.0, 150.0, 74.0, 56.0),
    (-980.0, 0.0, 0.0, 136.0, 68.0, 52.0),
    (-1120.0, 0.0, 0.0, 122.0, 62.0, 48.0),
    (-1220.0, 0.0, 0.0, 106.0, 56.0, 44.0),
]

# Ventral keel housing and blade: (y, cx, cz, half_w, top, bottom).
KEEL = [
    (760.0, 0.0, -42.0, 20.0, 20.0, 16.0),
    (360.0, 0.0, -56.0, 30.0, 24.0, 18.0),
    (-120.0, 0.0, -62.0, 34.0, 26.0, 18.0),
    (-560.0, 0.0, -60.0, 32.0, 24.0, 20.0),
    (-900.0, 0.0, -54.0, 26.0, 22.0, 18.0),
    (-1180.0, 0.0, -44.0, 18.0, 16.0, 14.0),
]

KEEL_BLADE = [
    (700.0, 0.0, -72.0, 10.0, 20.0, 14.0),
    (300.0, 0.0, -92.0, 14.0, 26.0, 18.0),
    (-160.0, 0.0, -104.0, 16.0, 28.0, 20.0),
    (-600.0, 0.0, -100.0, 15.0, 26.0, 20.0),
    (-1080.0, 0.0, -82.0, 11.0, 20.0, 16.0),
]

# Armoured spear prow shell: (y, cx, cz, half_w, top, bottom), section8.
PROW_SHELL = [
    (1470.0, 0.0, 6.0, 8.0, 10.0, 8.0),
    (1400.0, 0.0, 6.0, 30.0, 24.0, 18.0),
    (1300.0, 0.0, 6.0, 58.0, 42.0, 30.0),
    (1180.0, 0.0, 6.0, 86.0, 58.0, 40.0),
    (1060.0, 0.0, 6.0, 104.0, 68.0, 48.0),
    (960.0, 0.0, 6.0, 110.0, 70.0, 50.0),
    (860.0, 0.0, 4.0, 88.0, 56.0, 42.0),
]

# Prow cheek armour plate per side: (y, cx_abs, cz, half_w, top, bottom).
PROW_CHEEK = [
    (1300.0, 52.0, 6.0, 10.0, 22.0, 20.0),
    (1180.0, 78.0, 6.0, 12.0, 30.0, 26.0),
    (1060.0, 96.0, 6.0, 12.0, 34.0, 30.0),
]

# Spinal gun housing sitting on the fore deck: (y, cx, cz, half_w, top, bottom).
GUN_HOUSING = [
    (1360.0, 0.0, 62.0, 38.0, 18.0, 28.0),
    (1260.0, 0.0, 74.0, 62.0, 26.0, 28.0),
    (1120.0, 0.0, 80.0, 86.0, 32.0, 26.0),
    (940.0, 0.0, 82.0, 98.0, 36.0, 24.0),
    (680.0, 0.0, 82.0, 94.0, 32.0, 22.0),
    (520.0, 0.0, 82.0, 82.0, 26.0, 20.0),
]

# Raised spinal gun ridge / muzzle shroud: (y, cx, cz, half_w, top, bottom).
GUN_RIDGE = [
    (1455.0, 0.0, 34.0, 5.0, 8.0, 28.0),
    (1440.0, 0.0, 40.0, 10.0, 14.0, 36.0),
    (1340.0, 0.0, 66.0, 20.0, 20.0, 42.0),
    (1220.0, 0.0, 86.0, 28.0, 20.0, 42.0),
    (1100.0, 0.0, 100.0, 34.0, 18.0, 44.0),
    (1030.0, 0.0, 104.0, 38.0, 20.0, 46.0),
]

# Flank bastion per side: (y, cx_abs, cz, half_w, top, bottom), section8.
BASTION = [
    (900.0, 120.0, 10.0, 24.0, 28.0, 22.0),
    (760.0, 134.0, 10.0, 38.0, 34.0, 30.0),
    (520.0, 154.0, 10.0, 48.0, 42.0, 36.0),
    (240.0, 164.0, 12.0, 52.0, 44.0, 40.0),
    (-120.0, 164.0, 12.0, 52.0, 44.0, 40.0),
    (-440.0, 160.0, 12.0, 50.0, 40.0, 38.0),
    (-720.0, 152.0, 10.0, 44.0, 38.0, 34.0),
    (-900.0, 142.0, 8.0, 38.0, 32.0, 28.0),
    (-1040.0, 128.0, 6.0, 28.0, 26.0, 22.0),
]

# Outboard light armour plate on each flank bastion: (y, cx_abs, cz, half_w, top, bottom).
BASTION_PLATE = [
    (280.0, 204.0, 14.0, 7.0, 29.0, 27.0),
    (240.0, 210.0, 14.0, 8.0, 36.0, 34.0),
    (-200.0, 210.0, 14.0, 8.0, 36.0, 34.0),
    (-260.0, 202.0, 14.0, 7.0, 28.0, 26.0),
]

# Radiator root rail per side: (y, cx_abs, cz, half_w, top, bottom).
RAD_RAIL = [
    (-800.0, 146.0, 45.0, 12.0, 45.0, 45.0),
    (-960.0, 142.0, 45.0, 12.0, 45.0, 45.0),
    (-1140.0, 124.0, 45.0, 12.0, 45.0, 45.0),
    (-1190.0, 120.0, 45.0, 12.0, 45.0, 45.0),
]

# Radiator vane plan per level: (y, cx_abs, half_w, top, bottom).
RAD_VANE = [
    (-820.0, 146.0, 14.0, 4.0, 4.0),
    (-880.0, 178.0, 46.0, 4.0, 4.0),
    (-1080.0, 176.0, 48.0, 4.0, 4.0),
    (-1180.0, 146.0, 20.0, 4.0, 4.0),
]
RAD_LEVELS = (6.0, 32.0, 58.0, 84.0)

# Stepped flush command block tiers: (y, cx, cz, half_w, top, bottom), section8.
TIER0 = [
    (300.0, 0.0, 82.0, 86.0, 22.0, 24.0),
    (160.0, 0.0, 86.0, 104.0, 26.0, 28.0),
    (-120.0, 0.0, 88.0, 112.0, 28.0, 28.0),
    (-360.0, 0.0, 86.0, 104.0, 24.0, 26.0),
    (-430.0, 0.0, 84.0, 88.0, 20.0, 24.0),
]
TIER1 = [
    (240.0, 0.0, 104.0, 68.0, 16.0, 18.0),
    (140.0, 0.0, 108.0, 76.0, 18.0, 20.0),
    (20.0, 0.0, 110.0, 78.0, 18.0, 20.0),
    (-140.0, 0.0, 108.0, 72.0, 16.0, 20.0),
    (-220.0, 0.0, 104.0, 56.0, 12.0, 18.0),
]
TIER2 = [
    (180.0, 0.0, 122.0, 38.0, 8.0, 14.0),
    (80.0, 0.0, 126.0, 54.0, 10.0, 16.0),
    (-60.0, 0.0, 126.0, 54.0, 10.0, 16.0),
    (-160.0, 0.0, 122.0, 42.0, 8.0, 14.0),
]
COMMAND_CAP = [
    (-20.0, 0.0, 132.0, 24.0, 6.0, 12.0),
    (-110.0, 0.0, 132.0, 22.0, 6.0, 12.0),
]

# Stern engine block: (y, cx, cz, half_w, top, bottom), section8.
ENGINE_BLOCK = [
    (-1150.0, 0.0, 0.0, 96.0, 46.0, 38.0),
    (-1250.0, 0.0, 0.0, 148.0, 62.0, 56.0),
    (-1380.0, 0.0, 0.0, 154.0, 66.0, 60.0),
    (-1432.0, 0.0, 0.0, 148.0, 62.0, 56.0),
]

# Exhaust bells: (tag, x, z, y_attach, y_lip, r_throat, r_lip, segments).
BELLS = [
    ("bell_core", 0.0, 2.0, -1400.0, -1497.5, 46.0, 62.0, 8),
    ("bell_upper_port", -104.0, 40.0, -1405.0, -1488.0, 25.0, 36.0, 8),
    ("bell_upper_star", 104.0, 40.0, -1405.0, -1488.0, 25.0, 36.0, 8),
    ("bell_lower_port", -104.0, -40.0, -1405.0, -1488.0, 25.0, 36.0, 8),
    ("bell_lower_star", 104.0, -40.0, -1405.0, -1488.0, 25.0, 36.0, 8),
]

MOUNT_RADII = {
    "capital": (60.0, 46.0, 44.0),
    "large": (44.0, 34.0, 32.5),
    "small": (28.0, 21.5, 20.5),
}
MOUNT_DEPTH = {
    "capital": (4.5, 6.0, 1.5, 2.4),
    "large": (3.2, 4.2, 1.1, 1.7),
    "small": (2.2, 3.0, 0.8, 1.2),
}

# Empty weapon sockets in fixed order:
# 0-1 capital dorsal, 2-5 large dorsal, 6-7 large ventral, 8-11 small dorsal.
SOCKETS = [
    ("s0_capital_fore_spine", 0.0, 930.0, 124.0, 1, "capital"),
    ("s1_capital_aft_platform", 0.0, -555.0, 130.0, 1, "capital"),
    ("s2_large_up_port_fore", -155.0, 430.0, 72.0, 1, "large"),
    ("s3_large_up_star_fore", 155.0, 430.0, 72.0, 1, "large"),
    ("s4_large_up_port_aft", -155.0, -440.0, 72.0, 1, "large"),
    ("s5_large_up_star_aft", 155.0, -440.0, 72.0, 1, "large"),
    ("s6_large_down_port", -72.0, -80.0, -86.0, -1, "large"),
    ("s7_large_down_star", 72.0, -80.0, -86.0, -1, "large"),
    ("s8_small_up_bow_port", -126.0, 800.0, 76.0, 1, "small"),
    ("s9_small_up_bow_star", 126.0, 800.0, 76.0, 1, "small"),
    ("s10_small_up_aft_port", -126.0, -700.0, 76.0, 1, "small"),
    ("s11_small_up_aft_star", 126.0, -700.0, 76.0, 1, "small"),
]


def _interp(table, y, col):
    for i in range(len(table) - 1):
        y0 = table[i][0]
        y1 = table[i + 1][0]
        if y0 >= y >= y1:
            t = (y0 - y) / (y0 - y1)
            return table[i][col] + (table[i + 1][col] - table[i][col]) * t
    row = table[0] if y > table[0][0] else table[-1]
    return row[col]


def loft8(rings, material, profile=kit.section8, bevel=1.0, name="body"):
    """Eight-point loft along Y.  Each ring is (y, cx, cz, half_w, top, bottom)."""
    sections = []
    for y, cx, cz, hw, top, bottom in rings:
        pts = [(cx + x, cz + z) for x, z in profile(hw, top, bottom)]
        sections.append((y, pts))
    return Part(name, kit.loft(sections), material, bevel)


def ring_z(x, y, z0, z1, r_out, r_in, material, segments=8, name="collar"):
    """Octagonal washer around the Z axis (raised socket collar)."""
    loops = ((z0, r_out), (z0, r_in), (z1, r_in), (z1, r_out))
    verts = []
    for z, r in loops:
        for i in range(segments):
            a = 2.0 * math.pi * i / segments
            verts.append((x + r * math.cos(a), y + r * math.sin(a), z))
    faces = []
    for L in range(4):
        a = L * segments
        b = ((L + 1) % 4) * segments
        for i in range(segments):
            j = (i + 1) % segments
            faces.append((a + i, a + j, b + j, b + i))
    return Part(name, (verts, faces), material, 0.0)


def nozzle_shell(x, z, y_attach, y_lip, r_throat, r_lip, wall_t, wall_l,
                 segments, name):
    """Open flared octagonal bell shell around the Y axis."""
    loops = (
        (y_attach, r_throat),
        (y_lip, r_lip),
        (y_lip, r_lip - wall_l),
        (y_attach, r_throat - wall_t),
    )
    verts = []
    for y, r in loops:
        for i in range(segments):
            a = 2.0 * math.pi * i / segments
            verts.append((x + r * math.cos(a), y, z + r * math.sin(a)))
    faces = []
    for L in range(4):
        a = L * segments
        b = ((L + 1) % 4) * segments
        for i in range(segments):
            j = (i + 1) % segments
            faces.append((a + i, a + j, b + j, b + i))
    return Part(name, (verts, faces), HULL, 0.0)


def nozzle_parts(tag, x, z, y_attach, y_lip, r_throat, r_lip, segments):
    parts = []
    wall_t = round(r_lip * 0.16, 2)
    wall_l = round(r_lip * 0.13, 2)
    parts.append(nozzle_shell(x, z, y_attach, y_lip, r_throat, r_lip,
                              wall_t, wall_l, segments, tag + "_shell"))
    depth = r_lip * 0.6
    y_plug = y_lip + depth
    t = (y_plug - y_attach) / (y_lip - y_attach)
    r_tunnel = ((r_throat - wall_t)
                + ((r_lip - wall_l) - (r_throat - wall_t)) * t)
    r_plug = r_tunnel + 0.15
    parts.append(Part(tag + "_plug",
                      kit.bell(x, z, y_attach + 0.8, y_plug,
                               r_plug, r_plug, segments), PANEL, 0.0))
    y0 = y_lip - 0.9
    y1 = y_lip + 1.2
    r_out = r_lip + 1.0
    parts.append(Part(tag + "_lip",
                      kit.annulus(x, z, y0, y1, r_out, r_lip - 0.15, segments),
                      LIGHT, 0.0))
    parts.append(Part(tag + "_rim",
                      kit.annulus(x, z, y0 + 0.2, y0 + 0.8,
                                  r_out + 0.35, r_out - 0.05, segments),
                      ACCENT, 0.0))
    parts.append(Part(tag + "_core",
                      kit.bell(x, z, y_plug - 2.5, y_plug + 0.5,
                               r_plug * 0.62, r_plug * 0.62, segments),
                      LIGHT, 0.0))
    return parts


def hull_module():
    parts = []
    parts.append(loft8(HULL_MAIN, HULL, kit.section8, 1.6, "hull_main"))
    parts.append(sm.belt(315.0, 355.0, 153.0, 80.5, 56.5, over=1.055,
                         material=LIGHT, bevel=0.9, name="belt_fore"))
    parts.append(sm.belt(-790.0, -750.0, 149.0, 74.0, 56.0, over=1.05,
                         material=PANEL, bevel=0.9, name="belt_aft"))
    parts.append(loft8(KEEL, PANEL, kit.section_spar, 0.9, "keel"))
    parts.append(loft8(KEEL_BLADE, PANEL, kit.section_spar, 0.7, "keel_blade"))
    return parts


def bow_module():
    parts = []
    parts.append(loft8(PROW_SHELL, HULL, kit.section8, 1.4, "prow_shell"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        cheek = [(y, side * cx, cz, hw, top, bottom)
                 for y, cx, cz, hw, top, bottom in PROW_CHEEK]
        parts.append(loft8(cheek, LIGHT, kit.section_spar, 0.8,
                           "prow_cheek_" + tag))
        strip = []
        for y in (1066.0, 1182.0, 1294.0):
            cx = _interp(PROW_CHEEK, y, 1)
            hw = _interp(PROW_CHEEK, y, 3)
            strip.append((y, side * (cx + hw + 2.0), 6.0, 2.5, 4.0, 4.0))
        parts.append(loft8(strip, ACCENT, kit.section_spar, 0.0,
                           "prow_strip_" + tag))
        parts.append(sm.Part(
            "prow_antenna_" + tag,
            kit.strut((side * 56.0, 1300.0, 10.0),
                      (side * 22.0, 1500.0, 6.0),
                      (2.2, 2.2, 2.2), (1.2, 1.2, 1.2),
                      kit.section_spar), LIGHT, 0.0))
    parts.append(sm.block(0.0, 37.0, 1348.0, 1374.0, 29.0, 8.0, 8.0,
                          ACCENT, bevel=0.0, name="prow_visor"))
    return parts


def spine_gun_module():
    parts = []
    parts.append(loft8(GUN_HOUSING, HULL, kit.section8, 1.3, "gun_housing"))
    parts.append(loft8(GUN_RIDGE, LIGHT, kit.section_spar, 0.9, "gun_ridge"))

    # Twin orange gun-slot channel lines along the ridge top.
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(sm.Part(
            "gun_slot_%s_a" % tag,
            kit.strut((side * 9.0, 1040.0, 123.0),
                      (side * 8.4, 1175.0, 111.9),
                      (2.8, 2.8, 2.4), (2.8, 2.8, 2.4),
                      kit.section_spar), ACCENT, 0.0))
        parts.append(sm.Part(
            "gun_slot_%s_b" % tag,
            kit.strut((side * 8.2, 1160.0, 111.3),
                      (side * 6.0, 1290.0, 94.6),
                      (2.5, 2.6, 2.2), (2.5, 2.6, 2.2),
                      kit.section_spar), ACCENT, 0.0))

    # Bright side collar blocks flanking the aft spine housing.
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(sm.block(side * 84.0, 94.0, 600.0, 820.0, 16.0, 12.0,
                              16.0, PANEL, bevel=0.8,
                              name="gun_collar_" + tag))
        parts.append(sm.block(side * 102.0, 100.0, 640.0, 780.0, 2.5, 3.5,
                              3.5, ACCENT, bevel=0.0,
                              name="gun_collar_slit_" + tag))
    return parts


def belt_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        bastion = [(y, side * cx, cz, hw, top, bottom)
                   for y, cx, cz, hw, top, bottom in BASTION]
        parts.append(loft8(bastion, HULL, kit.section8, 1.5,
                           "bastion_" + tag))
        plate = [(y, side * cx, cz, hw, top, bottom)
                 for y, cx, cz, hw, top, bottom in BASTION_PLATE]
        parts.append(loft8(plate, LIGHT, kit.section_spar, 0.8,
                           "flank_plate_" + tag))
        parts.append(sm.block(side * 219.0, 14.0, -180.0, -40.0, 2.2, 3.2,
                              3.2, ACCENT, bevel=0.0,
                              name="flank_seam_" + tag))
        parts.append(sm.block(side * 219.0, 27.0, -20.0, 90.0, 4.0, 5.0,
                              5.0, PANEL, bevel=0.5,
                              name="flank_vent_" + tag))
    return parts


def radiator_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        rail = [(y, side * cx, cz, hw, top, bottom)
                for y, cx, cz, hw, top, bottom in RAD_RAIL]
        parts.append(loft8(rail, PANEL, kit.section_spar, 0.9,
                           "rad_rail_" + tag))
        for i, level in enumerate(RAD_LEVELS):
            vane = [(y, side * cx, level, hw, top, bottom)
                    for y, cx, hw, top, bottom in RAD_VANE]
            mat = LIGHT if i in (1, 3) else PANEL
            parts.append(loft8(vane, mat, kit.section8, 0.6,
                               "rad_vane_%s_%d" % (tag, i)))
        parts.append(sm.Part(
            "rad_tip_" + tag,
            kit.strut((side * 224.0, -1070.0, 84.0),
                      (side * 224.0, -890.0, 84.0),
                      (3.0, 2.2, 2.2), (3.0, 2.2, 2.2),
                      kit.section_spar), ACCENT, 0.0))
    return parts


def command_module():
    parts = []
    parts.append(loft8(TIER0, HULL, kit.section8, 1.4, "tier0"))
    parts.append(loft8(TIER1, LIGHT, kit.section8, 1.1, "tier1"))
    parts.append(loft8(TIER2, PANEL, kit.section8, 0.9, "tier2"))
    parts.append(loft8(COMMAND_CAP, LIGHT, kit.section8, 0.7, "command_cap"))
    parts.append(sm.block(0.0, 128.0, 70.0, 84.0, 30.0, 3.2, 3.2,
                          ACCENT, bevel=0.0, name="command_visor"))
    parts.append(sm.oct_disc(0.0, -70.0, 137.0, 139.5, 9.5, PANEL,
                             "sensor_dish"))

    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(sm.block(side * 115.0, 92.0, -160.0, 60.0, 12.0,
                              14.0, 16.0, LIGHT, bevel=1.0,
                              name="sponson_" + tag))
        parts.append(sm.block(side * 128.0, 94.0, -140.0, 40.0, 2.0, 3.2,
                              3.2, ACCENT, bevel=0.0,
                              name="sponson_slit_" + tag))
        blade = [
            (20.0, side * 64.0, 128.0, 4.0, 6.0, 10.0),
            (-90.0, side * 64.0, 128.0, 4.0, 6.0, 10.0),
            (-200.0, side * 64.0, 126.0, 3.0, 4.0, 8.0),
        ]
        parts.append(loft8(blade, LIGHT, kit.section_spar, 0.5,
                           "sensor_blade_" + tag))
    return parts


def platforms_module():
    parts = []
    parts.append(sm.block(0.0, 113.0, 840.0, 1020.0, 92.0, 11.0, 18.0,
                          HULL, bevel=1.4, name="pad_gun"))
    parts.append(sm.block(0.0, 112.0, -670.0, -440.0, 96.0, 18.0, 40.0,
                          HULL, bevel=1.4, name="pad_aft"))
    parts.append(sm.block(0.0, 72.0, -680.0, -420.0, 84.0, 32.0, 32.0,
                          HULL, bevel=1.2, name="pad_aft_support"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 155.0, 64.0, 375.0, 485.0, 54.0,
                              8.0, 20.0, HULL, bevel=1.2,
                              name="pad_large_up_fore_" + tag))
        parts.append(sm.block(side * 155.0, 64.0, -495.0, -385.0, 54.0,
                              8.0, 20.0, HULL, bevel=1.2,
                              name="pad_large_up_aft_" + tag))
        parts.append(sm.block(side * 126.0, 64.0, 760.0, 840.0, 36.0,
                              12.0, 22.0, HULL, bevel=1.0,
                              name="pad_small_up_bow_" + tag))
        parts.append(sm.block(side * 126.0, 64.0, -740.0, -660.0, 36.0,
                              12.0, 22.0, HULL, bevel=1.0,
                              name="pad_small_up_aft_" + tag))
        parts.append(sm.block(side * 72.0, -76.0, -150.0, -10.0, 50.0,
                              28.0, 10.0, HULL, bevel=1.2,
                              name="pad_large_down_" + tag))
    return parts


def engine_module():
    parts = []
    parts.append(loft8(ENGINE_BLOCK, PANEL, kit.section8, 1.5,
                       "engine_block"))
    for tag, x, z, y_attach, y_lip, r_throat, r_lip, segments in BELLS:
        parts += nozzle_parts(tag, x, z, y_attach, y_lip,
                              r_throat, r_lip, segments)
    parts.append(sm.block(0.0, 74.0, -1370.0, -1270.0, 60.0, 6.0, 10.0,
                          LIGHT, bevel=0.8, name="engine_cap"))
    parts.append(sm.block(0.0, 79.0, -1355.0, -1285.0, 44.0, 2.2, 2.2,
                          ACCENT, bevel=0.0, name="engine_slit"))
    return parts


def socket_module():
    parts = []
    for i, (name, x, y, zs, up, size_class) in enumerate(SOCKETS):
        r_out, r_in, r_cap = MOUNT_RADII[size_class]
        sunk, proud, cap_sunk, cap_proud = MOUNT_DEPTH[size_class]
        z_a = min(zs - up * sunk, zs + up * proud)
        z_b = max(zs - up * sunk, zs + up * proud)
        parts.append(ring_z(x, y, z_a, z_b, r_out, r_in, LIGHT, 8,
                            "socket_%d_ring" % i))
        c_a = min(zs - up * cap_sunk, zs + up * cap_proud)
        c_b = max(zs - up * cap_sunk, zs + up * cap_proud)
        parts.append(Part("socket_%d_cap" % i,
                          kit.disc(x, y, c_a, c_b, r_cap, 8), PANEL, 0.0))
    return parts


def all_modules():
    return [
        ("hull", hull_module()),
        ("bow", bow_module()),
        ("spine", spine_gun_module()),
        ("belt", belt_module()),
        ("radiator", radiator_module()),
        ("command", command_module()),
        ("platforms", platforms_module()),
        ("engine", engine_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Dreadnought" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in DREADNOUGHT_PALETTE.items()}
