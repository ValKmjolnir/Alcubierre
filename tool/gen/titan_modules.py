"""Faceted titan module vocabulary: 10 km lean wedge fortress flagship hull.

Design statement -- colossal, lean, wedge-shaped.  One continuous faceted
core hull carries a low armoured bow crown that hugs the wedge deck, a broad
stepped deck citadel peaking slightly aft of midship, two tapered flank
bastion pods with stacked hangar bays that narrow toward bow and stern, a
shallow nearly flat ventral keel, stacked aft radiator banks and an eight-bell
octagonal stern cluster, so the side silhouette is a slender triangle like a
capital cruiser and the plan view is a long tapering wedge while still
dwarfing every escort hull.  Functional
story: three centreline pads carry capital sockets, two ventral sponsons
carry large downward sockets, four flank-deck pads carry small sockets, the
bow crown frames the forward targeting visor, the flank bastions house
recessed hangar bands with ribs and light strips, and the aft radiator comb
sheds drive heat above the stern bells.  Forbidden: plain cuboids, smooth
cylinders or rings, vertical masts or towers on the spine, modelled weapon
barrels, detached floating hull sections.  Visual events: the wide orange
brow visor on the bow crown, orange flank seam strips, hangar light strips,
citadel visors, radiator accent rails and eight orange-rimmed octagonal
stern bells.

Authored in Blender's frame -- bow along +Y, up along +Z (metres).  Every
section is an eight-point profile (kit.section8 / kit.section_spar and the
eight-point flat deck section below); circular rings, discs and bells use
eight segments.  Add-on blocks sink into their parent or stand proud, so no
two visible faces share a plane.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

TITAN_PALETTE = dict(sm.STATION_PALETTE)

# Main core hull: (y, half_w, top, bottom), section8 around z=0.
HULL_MAIN = [
    (496.0, 4.0, 4.0, 4.0),
    (484.0, 9.0, 5.5, 6.0),
    (464.0, 15.0, 7.0, 8.0),
    (434.0, 22.0, 9.0, 11.0),
    (392.0, 28.0, 11.5, 14.0),
    (332.0, 33.0, 13.8, 16.0),
    (252.0, 37.0, 16.8, 19.0),
    (148.0, 40.0, 20.0, 21.0),
    (38.0, 42.0, 25.0, 22.0),
    (-82.0, 43.0, 28.0, 22.0),
    (-192.0, 42.0, 29.0, 21.0),
    (-292.0, 39.0, 29.0, 19.0),
    (-362.0, 35.0, 27.0, 17.0),
    (-418.0, 31.0, 24.5, 16.0),
    (-452.0, 28.0, 22.5, 15.0),
]

# Ventral keel housing and blade: (y, cx, half_w, z_top, z_bot).
KEEL = [
    (300.0, 0.0, 11.0, -13.0, -20.0),
    (150.0, 0.0, 15.0, -17.0, -29.0),
    (0.0, 0.0, 17.0, -19.0, -30.5),
    (-150.0, 0.0, 17.0, -18.0, -30.5),
    (-300.0, 0.0, 14.0, -16.0, -28.0),
    (-408.0, 0.0, 10.0, -14.0, -24.0),
]
KEEL_BLADE = [
    (220.0, 0.0, 5.0, -24.0, -29.0),
    (100.0, 0.0, 7.0, -26.0, -31.5),
    (-40.0, 0.0, 8.0, -27.0, -33.0),
    (-170.0, 0.0, 8.0, -26.5, -33.0),
    (-280.0, 0.0, 6.0, -24.0, -31.0),
]

# Strongly tapered wedge deck tier: (y, cx, half_w, z_top, z_bot).
DECK_RINGS = [
    (462.0, 0.0, 12.0, 7.5, 3.0),
    (432.0, 0.0, 18.0, 10.0, 4.0),
    (392.0, 0.0, 24.0, 12.5, 5.0),
    (330.0, 0.0, 29.0, 14.5, 6.0),
    (250.0, 0.0, 33.0, 17.5, 7.0),
    (150.0, 0.0, 35.0, 21.5, 8.0),
    (40.0, 0.0, 36.0, 27.5, 9.0),
    (-80.0, 0.0, 36.0, 33.5, 10.0),
    (-190.0, 0.0, 35.0, 36.5, 10.0),
    (-290.0, 0.0, 32.0, 36.0, 9.0),
    (-370.0, 0.0, 28.0, 32.5, 8.0),
    (-425.0, 0.0, 22.0, 27.5, 7.0),
]

# Low armoured bow crown hugging the wedge deck: (y, cx, cz, hw, top, bottom).
PROW_CROWN = [
    (500.0, 0.0, 4.5, 4.0, 2.5, 3.0),
    (488.0, 0.0, 5.5, 10.0, 3.5, 4.0),
    (464.0, 0.0, 7.5, 17.0, 5.0, 6.0),
    (434.0, 0.0, 8.5, 24.0, 7.0, 6.5),
    (398.0, 0.0, 9.5, 29.0, 8.0, 8.0),
    (362.0, 0.0, 10.5, 27.0, 9.0, 9.0),
]
PROW_RIDGE = [
    (478.0, 0.0, 9.0, 7.0, 3.5, 6.5),
    (464.0, 0.0, 10.5, 13.0, 4.5, 7.5),
    (434.0, 0.0, 12.0, 17.0, 6.0, 8.0),
    (402.0, 0.0, 12.5, 15.0, 6.5, 8.0),
    (376.0, 0.0, 13.4, 9.0, 6.2, 8.0),
]

# Sloped wedge fortress deck tiers: (y, cx, half_w, z_top, z_bot).
CITADEL_BASE = [
    (62.0, 0.0, 24.0, 30.5, 22.0),
    (20.0, 0.0, 32.0, 35.5, 21.0),
    (-20.0, 0.0, 36.0, 39.5, 20.5),
    (-70.0, 0.0, 38.0, 42.5, 20.5),
    (-120.0, 0.0, 39.0, 43.5, 20.5),
    (-175.0, 0.0, 35.0, 42.3, 20.5),
    (-235.0, 0.0, 24.0, 40.2, 22.0),
]
CITADEL_TIER2 = [
    (44.0, 0.0, 14.0, 33.8, 28.0),
    (8.0, 0.0, 26.0, 37.8, 30.5),
    (-52.0, 0.0, 29.0, 43.0, 35.0),
    (-120.0, 0.0, 29.0, 44.6, 35.5),
    (-186.0, 0.0, 23.0, 43.0, 34.0),
    (-212.0, 0.0, 11.0, 41.8, 33.0),
]
CITADEL_TIER3 = [
    (-8.0, 0.0, 12.0, 40.2, 37.0),
    (-30.0, 0.0, 20.0, 43.0, 38.5),
    (-110.0, 0.0, 20.0, 45.6, 40.5),
    (-150.0, 0.0, 13.0, 45.0, 40.0),
]
CITADEL_CAP = [
    (-34.0, 0.0, 8.0, 44.8, 41.5),
    (-52.0, 0.0, 12.0, 45.8, 41.2),
    (-108.0, 0.0, 12.0, 46.3, 41.2),
    (-126.0, 0.0, 8.0, 45.9, 41.5),
]

# Flank bastion main volume and upper armour tier: (y, cx_abs, half_w, zt, zb).
BASTION_MAIN = [
    (262.0, 36.0, 4.0, 6.0, -4.0),
    (228.0, 41.0, 9.0, 13.0, -9.0),
    (168.0, 45.0, 13.0, 19.0, -12.0),
    (90.0, 50.0, 15.0, 22.0, -14.0),
    (30.0, 52.0, 15.0, 24.0, -16.0),
    (-170.0, 52.0, 15.0, 24.0, -16.0),
    (-230.0, 46.0, 12.0, 18.0, -12.0),
    (-288.0, 38.0, 6.0, 8.0, -5.0),
]
BASTION_UPPER = [
    (204.0, 42.0, 6.0, 21.0, 14.5),
    (176.0, 45.0, 10.0, 23.5, 17.5),
    (110.0, 49.0, 12.0, 26.5, 19.0),
    (40.0, 52.0, 12.5, 30.0, 19.5),
    (-80.0, 52.0, 12.5, 32.0, 19.5),
    (-160.0, 52.0, 12.5, 31.0, 19.5),
    (-196.0, 48.0, 10.0, 28.0, 19.0),
    (-222.0, 42.0, 5.0, 24.0, 18.0),
]
BASTION_BOW_WEDGE = [
    (260.0, 37.0, 4.0, 9.0, -1.0),
    (248.0, 40.0, 7.0, 13.0, -5.0),
    (228.0, 42.5, 9.0, 18.0, -8.0),
    (208.0, 43.5, 8.0, 22.0, -7.0),
]
BASTION_STERN_WEDGE = [
    (-286.0, 39.0, 4.5, 10.0, -1.0),
    (-266.0, 42.5, 7.0, 14.0, -5.0),
    (-246.0, 45.0, 8.5, 18.0, -7.0),
    (-226.0, 47.0, 7.0, 22.0, -6.0),
]

HANGAR_RIBS = (12.0, -44.0, -106.0, -158.0)
HANGAR_BAYS = ((1.0, -33.0), (-55.0, -95.0), (-117.0, -147.0))
HANGAR_STRIP_ROWS = (10.5, 1.5)

# Aft radiator banks: (y, cx_abs, half_w, zt, zb).
RAD_ROOT = [
    (-405.0, 42.0, 10.0, 22.0, 0.0),
    (-310.0, 42.0, 12.0, 22.0, 0.0),
]
RAD_HOUSING = [
    (-403.0, 42.0, 4.0, 28.5, 19.0),
    (-375.0, 42.0, 5.0, 28.5, 19.0),
    (-330.0, 42.0, 5.0, 28.5, 19.0),
    (-302.0, 42.0, 4.0, 28.5, 19.0),
]
RAD_VANE_LEVELS = ((6.0, LIGHT), (12.0, PANEL), (18.0, LIGHT),
                   (24.0, PANEL))

# Stern engine block and dorsal cap: (y, cx, half_w, z_top, z_bot).
ENGINE_BLOCK = [
    (-392.0, 0.0, 34.0, 23.0, -18.0),
    (-420.0, 0.0, 49.0, 28.0, -24.0),
    (-448.0, 0.0, 60.0, 30.5, -27.0),
    (-462.0, 0.0, 47.0, 27.0, -23.0),
]
ENGINE_CAP = [
    (-424.0, 0.0, 18.0, 28.5, 22.0),
    (-443.0, 0.0, 28.0, 31.0, 22.0),
    (-460.0, 0.0, 26.0, 30.5, 22.0),
]
ENGINE_BELLY = [
    (-388.0, 0.0, 10.0, -17.0, -27.0),
    (-424.0, 0.0, 14.0, -22.0, -30.5),
    (-456.0, 0.0, 11.0, -22.0, -28.0),
]

# Eight octagonal stern bells: (x, z) in Blender frame.
NOZZLES = ((-45.0, 15.5), (-15.0, 15.5), (15.0, 15.5), (45.0, 15.5),
           (-45.0, -15.5), (-15.0, -15.5), (15.0, -15.5), (45.0, -15.5))
NOZZLE_Y_ATTACH = -440.0
NOZZLE_Y_LIP = -488.0
NOZZLE_R_THROAT = 9.4
NOZZLE_R_LIP = 12.2

# Socket radii: outer collar (out, in), inner collar (out, in), cap radius.
SOCKET_SPEC = {
    "capital": (19.5, 14.6, 12.8, 9.4, 10.4),
    "large": (13.8, 10.2, 9.0, 6.4, 7.2),
    "small": (8.6, 6.2, 5.4, 3.6, 4.2),
}

# Empty weapon sockets in fixed order: 0-2 capital up, 3-4 large down,
# 5-8 small up.  (x, y, z_mount, facing, size_class) in Blender frame.
MOUNTS = [
    (0.0, 299.0, 16.2, 1.0, "capital"),
    (0.0, 157.0, 23.0, 1.0, "capital"),
    (0.0, -301.0, 39.0, 1.0, "capital"),
    (-34.0, -70.0, -29.5, -1.0, "large"),
    (34.0, -70.0, -29.5, -1.0, "large"),
    (-52.0, 36.0, 33.6, 1.0, "small"),
    (52.0, 36.0, 33.6, 1.0, "small"),
    (-52.0, -126.0, 33.8, 1.0, "small"),
    (52.0, -126.0, 33.8, 1.0, "small"),
]

CAP_PADS = (
    ("pad_capital_fore", 0.0, 254.0, 344.0, 28.0, 16.2),
    ("pad_capital_mid", 0.0, 112.0, 202.0, 28.0, 23.0),
    ("pad_capital_aft", 0.0, -346.0, -256.0, 27.5, 39.0),
)
LARGE_PADS = (
    ("pad_large_port", -34.0, -130.0, -10.0, 26.0, -15.0, -29.5),
    ("pad_large_star", 34.0, -130.0, -10.0, 26.0, -15.0, -29.5),
)
SMALL_PADS = (
    ("pad_small_port_fore", -52.0, 14.0, 58.0, 12.0, 33.6, 18.8),
    ("pad_small_star_fore", 52.0, 14.0, 58.0, 12.0, 33.6, 18.8),
    ("pad_small_port_aft", -52.0, -148.0, -104.0, 12.0, 33.8, 18.4),
    ("pad_small_star_aft", 52.0, -148.0, -104.0, 12.0, 33.8, 18.4),
)


def deck_section(half_w, top, bottom):
    """Eight-point flat-top deck section: wide deck, chamfered shoulders."""
    return [
        (half_w, -bottom * 0.45),
        (half_w, top * 0.62),
        (half_w * 0.88, top),
        (-half_w * 0.88, top),
        (-half_w, top * 0.62),
        (-half_w, -bottom * 0.45),
        (-half_w * 0.52, -bottom),
        (half_w * 0.52, -bottom),
    ]


def loft8(rings, material, profile=kit.section8, bevel=0.5, name="body"):
    """Eight-point loft along Y.  Rings are (y, cx, cz, half_w, top, bottom)."""
    sections = []
    for y, cx, cz, hw, top, bottom in rings:
        pts = [(cx + x, cz + z) for x, z in profile(hw, top, bottom)]
        sections.append((y, pts))
    return Part(name, kit.loft(sections), material, bevel)


def loft_span(rings, material, profile=deck_section, bevel=0.5, name="body"):
    """Eight-point loft with absolute z bounds.  Rings are (y, cx, hw, zt, zb)."""
    sections = []
    for y, cx, hw, zt, zb in rings:
        cz = (zt + zb) * 0.5
        t = (zt - zb) * 0.5
        pts = [(cx + x, cz + z) for x, z in profile(hw, t, t)]
        sections.append((y, pts))
    return Part(name, kit.loft(sections), material, bevel)


def span_block(cx, y0, y1, half_w, top_z, bottom_z, material,
               profile=deck_section, bevel=0.5, name="block"):
    """Pinched-end block with absolute z top and bottom."""
    cz = (top_z + bottom_z) * 0.5
    h = (top_z - bottom_z) * 0.5
    return sm.block(cx, cz, y0, y1, half_w, h, h, material,
                    profile=profile, bevel=bevel, name=name)


def spar(p0, p1, s0, s1, material, bevel=0.0, name="spar"):
    return Part(name, kit.strut(p0, p1, s0, s1, kit.section_spar),
                material, bevel)


def ring_z(x, y, z0, z1, r_out, r_in, material, segments=8, name="ring"):
    loops = ((z0, r_out), (z0, r_in), (z1, r_in), (z1, r_out))
    verts = []
    for z, r in loops:
        for i in range(segments):
            a = 2.0 * math.pi * i / segments
            verts.append((x + r * math.cos(a), y + r * math.sin(a), z))
    faces = []
    for loop in range(4):
        a = loop * segments
        b = ((loop + 1) % 4) * segments
        for i in range(segments):
            j = (i + 1) % segments
            faces.append((a + i, a + j, b + j, b + i))
    return Part(name, (verts, faces), material, 0.0)


def _interp(rings, y, col):
    if y >= rings[0][0]:
        return rings[0][col]
    if y <= rings[-1][0]:
        return rings[-1][col]
    for i in range(len(rings) - 1):
        y0 = rings[i][0]
        y1 = rings[i + 1][0]
        if y0 >= y >= y1:
            t = (y0 - y) / (y0 - y1)
            return rings[i][col] + (rings[i + 1][col] - rings[i][col]) * t
    return rings[-1][col]


def deck_half(y):
    return _interp(DECK_RINGS, y, 2)


def deck_top(y):
    return _interp(DECK_RINGS, y, 3)


def hull_half(y):
    return _interp(HULL_MAIN, y, 1)


def bastion_outer(y):
    return _interp(BASTION_MAIN, y, 1) + _interp(BASTION_MAIN, y, 2)


def hull_module():
    parts = []
    parts.append(sm.hull(HULL_MAIN, HULL, bevel=1.5, name="main_hull"))
    parts.append(loft_span(KEEL, HULL, kit.section_spar, 1.0,
                           "keel_housing"))
    parts.append(loft_span(KEEL_BLADE, PANEL, kit.section_spar, 0.8,
                           "keel_blade"))
    parts.append(loft_span(DECK_RINGS, HULL, deck_section, 1.2,
                           "deck_main"))

    parts.append(sm.belt(420.0, 436.0, 23.5, 9.5, 12.0, over=1.05,
                         material=LIGHT, bevel=0.8, name="belt_bow"))
    parts.append(sm.belt(320.0, 338.0, 33.5, 14.0, 16.2, over=1.05,
                         material=PANEL, bevel=0.8, name="belt_fore"))
    parts.append(sm.belt(100.0, 118.0, 40.5, 22.2, 21.4, over=1.05,
                         material=LIGHT, bevel=0.8, name="belt_mid"))
    parts.append(sm.belt(-170.0, -150.0, 42.3, 28.7, 21.2, over=1.05,
                         material=PANEL, bevel=0.8, name="belt_aft"))
    parts.append(sm.belt(-390.0, -372.0, 33.0, 26.0, 16.6, over=1.05,
                         material=LIGHT, bevel=0.8, name="belt_stern"))

    for side, tag in ((-1.0, "port"), (1.0, "star")):
        rings = []
        for y in (386.0, 368.0, 350.0):
            rings.append((y, side * (hull_half(y) + 0.8), 2.8,
                          10.0 + (386.0 - y) * 0.042, -2.0))
        parts.append(loft_span(rings, LIGHT, kit.section_spar, 0.5,
                               "hull_plate_bow_fore_" + tag))
        rings = []
        for y in (344.0, 322.0, 300.0):
            rings.append((y, side * (hull_half(y) + 0.8), 2.8,
                          12.5 + (344.0 - y) * 0.045, -1.0))
        parts.append(loft_span(rings, PANEL, kit.section_spar, 0.5,
                               "hull_plate_bow_aft_" + tag))
        rings = []
        for y in (358.0, 370.0, 382.0):
            rings.append((y, side * (hull_half(y) + 3.4), 0.9,
                          6.2, 3.8))
        parts.append(loft_span(rings, ACCENT, kit.section_spar, 0.0,
                               "hull_plate_bow_fore_slit_" + tag))
        rings = []
        for y in (310.0, 322.0, 334.0):
            rings.append((y, side * (hull_half(y) + 3.4), 0.9,
                          7.2, 4.8))
        parts.append(loft_span(rings, ACCENT, kit.section_spar, 0.0,
                               "hull_plate_bow_aft_slit_" + tag))
    return parts


def prow_module():
    parts = []
    parts.append(loft8(PROW_CROWN, HULL, kit.section8, 1.2, "prow_crown"))
    parts.append(loft8(PROW_RIDGE, LIGHT, kit.section8, 0.9, "prow_ridge"))
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(loft_span([
            (448.0, side * 20.0, 2.8, 13.5, 3.0),
            (432.0, side * 23.0, 3.0, 15.0, 3.0),
            (410.0, side * 25.2, 3.0, 16.5, 3.5),
            (392.0, side * 27.0, 3.0, 17.0, 4.0),
        ], PANEL, kit.section_spar, 0.6, "prow_cheek_" + tag))
        parts.append(loft_span([
            (438.0, side * 24.7, 1.8, 15.0, 11.0),
            (424.0, side * 26.5, 1.8, 16.3, 12.3),
            (410.0, side * 27.6, 1.8, 17.5, 13.3),
            (398.0, side * 28.7, 1.8, 17.3, 13.1),
        ], LIGHT, kit.section_spar, 0.4, "prow_cheek_plate_" + tag))
        parts.append(loft_span([
            (402.0, side * 29.9, 0.8, 16.2, 14.4),
            (414.0, side * 28.8, 0.8, 16.8, 15.0),
            (428.0, side * 27.4, 0.8, 15.5, 13.7),
        ], ACCENT, kit.section_spar, 0.0, "prow_cheek_slit_" + tag))
        parts.append(spar((side * 8.0, 440.0, 6.5),
                          (side * 8.0, 500.0, 6.5),
                          (1.2, 1.2, 1.2), (0.6, 0.6, 0.6), LIGHT,
                          name="antenna_bow_" + tag))
    parts.append(spar((-9.0, 488.0, 9.2), (9.0, 488.0, 9.2),
                      (1.7, 1.7, 1.7), (1.7, 1.7, 1.7), ACCENT,
                      name="prow_visor"))
    parts.append(spar((-6.5, 474.0, 13.4), (6.5, 474.0, 13.4),
                      (1.2, 1.4, 1.4), (1.2, 1.4, 1.4), ACCENT,
                      name="ridge_visor"))
    parts.append(loft_span([(432.0, 0.0, 8.0, -3.0, -12.5),
                            (392.0, 0.0, 10.0, -5.0, -15.5),
                            (340.0, 0.0, 8.0, -7.0, -14.0)],
                           PANEL, kit.section_spar, 0.7, "prow_ram"))
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(span_block(side * 22.0, 408.0, 428.0, 3.5, 17.8, 12.5,
                                LIGHT, deck_section, 0.5,
                                "prow_brow_plate_" + tag))
        parts.append(spar((side * 22.0, 412.0, 18.1),
                          (side * 22.0, 424.0, 18.1),
                          (1.3, 0.8, 0.8), (1.3, 0.8, 0.8), ACCENT,
                          name="prow_brow_bar_" + tag))
    return parts


def deck_module():
    parts = []
    stations = (350.0, 300.0, 250.0, 190.0, 130.0, 60.0, -10.0,
                -90.0, -170.0, -250.0, -320.0, -390.0, -418.0)
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        rings = []
        for y in stations:
            cx = side * (0.80 * deck_half(y))
            rings.append((y, cx, 4.2, deck_top(y) + 1.4, deck_top(y) - 6.0))
        parts.append(loft_span(rings, LIGHT, deck_section, 0.5,
                               "deck_strake_" + tag))

    parts.append(span_block(0.0, 214.0, 242.0, 24.0, 20.4, 11.0,
                            LIGHT, deck_section, 0.6, "deck_saddle_fore"))
    parts.append(spar((-14.0, 228.0, 20.9), (14.0, 228.0, 20.9),
                      (1.8, 1.4, 1.4), (1.8, 1.4, 1.4), ACCENT,
                      name="deck_saddle_fore_bar"))
    parts.append(span_block(0.0, 74.0, 98.0, 22.0, 26.4, 15.0,
                            LIGHT, deck_section, 0.6, "deck_step_mid"))
    parts.append(spar((-12.0, 86.0, 26.9), (12.0, 86.0, 26.9),
                      (1.6, 1.4, 1.4), (1.6, 1.4, 1.4), ACCENT,
                      name="deck_step_mid_bar"))
    parts.append(span_block(0.0, -405.0, -362.0, 18.0, 33.0, 18.0,
                            PANEL, deck_section, 0.6, "deck_hatch_aft"))
    parts.append(spar((0.0, -396.0, 33.6), (0.0, -370.0, 33.6),
                      (1.5, 1.2, 1.2), (1.5, 1.2, 1.2), ACCENT,
                      name="deck_hatch_aft_bar"))
    parts.append(spar((-22.0, 105.0, 25.6), (22.0, 105.0, 25.6),
                      (1.8, 1.5, 1.5), (1.8, 1.5, 1.5), ACCENT,
                      name="deck_seam_fore"))
    parts.append(spar((-22.0, -245.0, 37.0), (22.0, -245.0, 37.0),
                      (1.8, 1.5, 1.5), (1.8, 1.5, 1.5), ACCENT,
                      name="deck_seam_aft"))
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        rings = []
        for y in (-350.0, -380.0, -410.0):
            z = deck_top(y)
            rings.append((y, side * 13.0, 2.0, z + 2.3, z - 0.4))
        parts.append(loft_span(rings, ACCENT, kit.section_spar, 0.0,
                               "deck_seam_long_" + tag))
    return parts


def citadel_module():
    parts = []
    parts.append(loft_span(CITADEL_BASE, HULL, deck_section, 1.4,
                           "citadel_base"))
    parts.append(loft_span(CITADEL_TIER2, LIGHT, deck_section, 1.1,
                           "citadel_tier2"))
    parts.append(loft_span(CITADEL_TIER3, PANEL, kit.section8, 0.9,
                           "citadel_tier3"))
    parts.append(loft_span(CITADEL_CAP, LIGHT, kit.section_spar, 0.8,
                           "citadel_cap"))

    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(span_block(side * 34.0, -85.0, -15.0, 4.6, 44.4, 39.0,
                                PANEL, kit.section_spar, 0.6,
                                "citadel_shoulder_fore_" + tag))
        parts.append(span_block(side * 34.0, -172.0, -100.0, 4.6, 44.0,
                                39.0, PANEL, kit.section_spar, 0.6,
                                "citadel_shoulder_aft_" + tag))
        parts.append(spar((side * 39.1, -76.0, 41.8),
                          (side * 39.1, -24.0, 41.8),
                          (0.9, 1.2, 1.2), (0.9, 1.2, 1.2), ACCENT,
                          name="citadel_shoulder_slit_fore_" + tag))
        parts.append(spar((side * 39.1, -164.0, 41.8),
                          (side * 39.1, -108.0, 41.8),
                          (0.9, 1.2, 1.2), (0.9, 1.2, 1.2), ACCENT,
                          name="citadel_shoulder_slit_aft_" + tag))
        parts.append(spar((side * 29.5, -90.0, 41.0),
                          (side * 29.5, -20.0, 41.0),
                          (0.9, 1.2, 1.2), (0.9, 1.2, 1.2), ACCENT,
                          name="citadel_slit_fore_" + tag))
        parts.append(spar((side * 29.5, -162.0, 41.0),
                          (side * 29.5, -110.0, 41.0),
                          (0.9, 1.2, 1.2), (0.9, 1.2, 1.2), ACCENT,
                          name="citadel_slit_aft_" + tag))
        rings = []
        for y, hw, zt in ((-38.0, 2.4, 46.4), (-56.0, 2.8, 46.8),
                          (-112.0, 2.6, 46.8), (-124.0, 1.8, 46.4)):
            rings.append((y, side * 6.0, hw, zt, 44.0))
        parts.append(loft_span(rings, LIGHT, kit.section_spar, 0.3,
                               "citadel_blade_" + tag))

    parts.append(spar((-14.0, 45.2, 34.6), (14.0, 45.2, 34.6),
                      (1.5, 1.5, 1.5), (1.5, 1.5, 1.5), ACCENT,
                      name="citadel_visor"))
    parts.append(spar((-10.5, -8.5, 40.8), (10.5, -8.5, 40.8),
                      (1.3, 1.4, 1.4), (1.3, 1.4, 1.4), ACCENT,
                      name="citadel_tier3_visor"))
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(span_block(side * 22.5, -150.0, -50.0, 2.2, 45.4, 42.5,
                                LIGHT, kit.section_spar, 0.4,
                                "citadel_rail_" + tag))
        parts.append(spar((side * 22.5, -140.0, 45.7),
                          (side * 22.5, -60.0, 45.7),
                          (1.2, 0.8, 0.8), (1.2, 0.8, 0.8), ACCENT,
                          name="citadel_rail_bar_" + tag))
    parts.append(span_block(0.0, -230.0, -210.0, 15.0, 41.2, 35.5,
                            PANEL, deck_section, 0.6, "citadel_rear_step"))
    parts.append(spar((-9.0, -220.0, 41.6), (9.0, -220.0, 41.6),
                      (1.5, 0.9, 0.9), (1.5, 0.9, 0.9), ACCENT,
                      name="citadel_rear_bar"))
    parts.append(sm.oct_disc(0.0, -72.0, 45.4, 46.6, 2.2, LIGHT,
                             name="citadel_dish"))
    return parts


def bastion_module():
    parts = []
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        rings = [(y, side * cx, hw, zt, zb)
                 for y, cx, hw, zt, zb in BASTION_MAIN]
        parts.append(loft_span(rings, HULL, deck_section, 1.4,
                               "bastion_main_" + tag))
        rings = [(y, side * cx, hw, zt, zb)
                 for y, cx, hw, zt, zb in BASTION_UPPER]
        parts.append(loft_span(rings, HULL, deck_section, 1.1,
                               "bastion_upper_" + tag))

        parts.append(span_block(side * 67.8, -166.0, 18.0, 1.2, 16.5, -3.5,
                                PANEL, kit.section_spar, 0.0,
                                "hangar_mouth_" + tag))
        parts.append(span_block(side * 68.2, -168.0, 20.0, 1.6, 19.2, 14.4,
                                LIGHT, kit.section_spar, 0.0,
                                "hangar_lip_top_" + tag))
        parts.append(span_block(side * 68.2, -168.0, 20.0, 1.6, -2.2, -6.8,
                                LIGHT, kit.section_spar, 0.0,
                                "hangar_lip_bot_" + tag))
        for i, yc in enumerate(HANGAR_RIBS):
            parts.append(span_block(side * 68.6, yc - 5.0, yc + 5.0, 1.8,
                                    19.8, -7.4, LIGHT, kit.section_spar, 0.0,
                                    "hangar_rib_%s_%d" % (tag, i)))
        for bi, (y0, y1) in enumerate(HANGAR_BAYS):
            for ri, zc in enumerate(HANGAR_STRIP_ROWS):
                parts.append(spar((side * 69.4, y1 + 6.0, zc),
                                  (side * 69.4, y0 - 6.0, zc),
                                  (0.8, 1.1, 1.1), (0.8, 1.1, 1.1), ACCENT,
                                  name="hangar_strip_%s_%d_%d"
                                       % (tag, bi, ri)))
        parts.append(spar((side * 66.2, -155.0, 21.2),
                          (side * 66.2, 12.0, 21.2),
                          (1.8, 2.0, 2.0), (1.8, 2.0, 2.0), ACCENT,
                          name="bastion_shoulder_seam_" + tag))
        rings = []
        for y in (150.0, 110.0, 60.0, 40.0, -80.0, -160.0, -190.0):
            outer = (_interp(BASTION_UPPER, y, 1)
                     + _interp(BASTION_UPPER, y, 2))
            top = _interp(BASTION_UPPER, y, 3)
            rings.append((y, side * (outer - 0.8), 1.4,
                          top + 0.3, top - 5.4))
        parts.append(loft_span(rings, LIGHT, kit.section_spar, 0.3,
                               "bastion_strake_" + tag))
        rings = []
        for y in (0.0, -120.0):
            top = _interp(BASTION_UPPER, y, 3)
            rings.append((y, side * 64.9, 0.8, top - 0.6, top - 1.9))
        parts.append(loft_span(rings, ACCENT, kit.section_spar, 0.0,
                               "bastion_strake_accent_" + tag))

        rings = [(y, side * cx, hw, zt, zb)
                 for y, cx, hw, zt, zb in BASTION_BOW_WEDGE]
        parts.append(loft_span(rings, LIGHT, deck_section, 0.6,
                               "bastion_bow_wedge_" + tag))
        rings = [(y, side * cx, hw, zt, zb)
                 for y, cx, hw, zt, zb in BASTION_STERN_WEDGE]
        parts.append(loft_span(rings, LIGHT, deck_section, 0.6,
                               "bastion_stern_wedge_" + tag))
        parts.append(spar((side * 51.3, 214.0, 8.0),
                          (side * 51.3, 232.0, 8.0),
                          (0.9, 1.3, 1.3), (0.9, 1.3, 1.3), ACCENT,
                          name="bastion_bow_wedge_slit_" + tag))
        parts.append(spar((side * 53.2, -250.0, 7.5),
                          (side * 53.2, -234.0, 7.5),
                          (0.9, 1.3, 1.3), (0.9, 1.3, 1.3), ACCENT,
                          name="bastion_stern_wedge_slit_" + tag))

        parts.append(span_block(side * 52.0, -24.0, 10.0, 8.5, 33.4, 25.0,
                                PANEL, deck_section, 0.6,
                                "bastion_deckhouse_fore_" + tag))
        parts.append(spar((side * 61.0, -16.0, 33.4),
                          (side * 61.0, 2.0, 33.4),
                          (0.9, 1.2, 1.2), (0.9, 1.2, 1.2), ACCENT,
                          name="bastion_deckhouse_fore_bar_" + tag))
        parts.append(span_block(side * 52.0, -70.0, -34.0, 8.5, 33.6, 25.0,
                                LIGHT, deck_section, 0.6,
                                "bastion_deckhouse_aft_" + tag))
        parts.append(spar((side * 61.0, -62.0, 33.4),
                          (side * 61.0, -42.0, 33.4),
                          (0.9, 1.2, 1.2), (0.9, 1.2, 1.2), ACCENT,
                          name="bastion_deckhouse_aft_bar_" + tag))
        rings = []
        for y in (110.0, 60.0, 30.0, -90.0, -170.0, -210.0):
            rings.append((y, side * (bastion_outer(y) - 9.2), 10.0,
                          -10.5, -20.0))
        parts.append(loft_span(rings, LIGHT, deck_section, 0.6,
                               "bastion_skirt_" + tag))
        parts.append(spar((side * 68.3, -135.0, -15.0),
                          (side * 68.3, -55.0, -15.0),
                          (0.9, 1.3, 1.3), (0.9, 1.3, 1.3), ACCENT,
                          name="bastion_skirt_slit_a_" + tag))
        parts.append(spar((side * 68.3, -25.0, -15.0),
                          (side * 68.3, 10.0, -15.0),
                          (0.9, 1.3, 1.3), (0.9, 1.3, 1.3), ACCENT,
                          name="bastion_skirt_slit_b_" + tag))
    return parts


def radiator_module():
    parts = []
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        rings = [(y, side * cx, hw, zt, zb)
                 for y, cx, hw, zt, zb in RAD_ROOT]
        parts.append(loft_span(rings, HULL, deck_section, 0.8,
                               "rad_root_" + tag))
        rings = [(y, side * cx, hw, zt, zb)
                 for y, cx, hw, zt, zb in RAD_HOUSING]
        parts.append(loft_span(rings, LIGHT, deck_section, 0.5,
                               "rad_housing_" + tag))
        for i, (zc, mat) in enumerate(RAD_VANE_LEVELS):
            parts.append(span_block(side * 54.0, -402.0, -298.0, 14.0,
                                    zc + 1.6, zc - 1.6, mat,
                                    kit.section_spar, 0.4,
                                    "rad_vane_%s_%d" % (tag, i)))
        for j, (y0, y1) in enumerate(((-404.0, -396.0),
                                      (-304.0, -296.0))):
            parts.append(span_block(side * 54.0, y0, y1, 4.0, 27.5, 2.5,
                                    LIGHT, kit.section_spar, 0.3,
                                    "rad_post_%s_%d" % (tag, j)))
        parts.append(span_block(side * 54.0, -400.0, -300.0, 3.0, 29.8, 26.2,
                                LIGHT, kit.section_spar, 0.3,
                                "rad_bar_" + tag))
        parts.append(span_block(side * 54.0, -353.0, -347.0, 4.0, 27.5, 2.5,
                                LIGHT, kit.section_spar, 0.3,
                                "rad_post_mid_" + tag))
        parts.append(spar((side * 42.0, -390.0, 28.5),
                          (side * 42.0, -310.0, 28.5),
                          (1.8, 1.1, 1.1), (1.8, 1.1, 1.1), ACCENT,
                          name="rad_accent_" + tag))
    return parts


def nozzle_shell(x, z, y_attach, y_lip, r_throat, r_lip, wall_t, wall_l,
                 segments, name):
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
    for loop in range(4):
        a = loop * segments
        b = ((loop + 1) % 4) * segments
        for i in range(segments):
            j = (i + 1) % segments
            faces.append((a + i, a + j, b + j, b + i))
    return Part(name, (verts, faces), HULL, 0.0)


def nozzle_parts(tag, x, z):
    parts = []
    wall_t, wall_l = 3.0, 3.0
    y_attach = NOZZLE_Y_ATTACH
    y_lip = NOZZLE_Y_LIP
    r_throat = NOZZLE_R_THROAT
    r_lip = NOZZLE_R_LIP
    parts.append(nozzle_shell(x, z, y_attach, y_lip, r_throat, r_lip,
                              wall_t, wall_l, 8, tag + "_shell"))
    y_plug = y_lip + 6.0
    t = (y_plug - y_attach) / (y_lip - y_attach)
    r_tunnel = ((r_throat - wall_t)
                + ((r_lip - wall_l) - (r_throat - wall_t)) * t)
    r_plug = r_tunnel + 0.5
    parts.append(Part(tag + "_plug",
                      kit.bell(x, z, y_attach + 3.0, y_plug,
                               r_plug, r_plug, 8), PANEL, 0.0))
    parts.append(Part(tag + "_core",
                      kit.bell(x, z, y_plug - 5.0, y_plug + 4.0,
                               5.4, 5.4, 8), LIGHT, 0.0))
    parts.append(Part(tag + "_lip",
                      kit.annulus(x, z, y_lip - 6.0, y_lip + 5.0,
                                  r_lip + 2.4, r_lip - 3.2, 8),
                      LIGHT, 0.0))
    parts.append(Part(tag + "_rim",
                      kit.annulus(x, z, y_lip - 12.0, y_lip - 4.0,
                                  r_lip + 1.2, r_lip - 1.2, 8),
                      ACCENT, 0.0))
    return parts


def engine_module():
    parts = []
    parts.append(loft_span(ENGINE_BLOCK, HULL, kit.section8, 1.4,
                           "engine_block"))
    parts.append(loft_span(ENGINE_CAP, LIGHT, kit.section8, 0.9,
                           "engine_cap"))
    parts.append(spar((-14.0, -446.0, 30.6), (14.0, -446.0, 30.6),
                      (1.7, 1.0, 1.0), (1.7, 1.0, 1.0), ACCENT,
                      name="engine_cap_bar"))
    parts.append(loft_span(ENGINE_BELLY, PANEL, kit.section_spar, 0.7,
                           "engine_belly"))
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        rings = [(-404.0, side * 33.0, 7.0, 27.5, 22.0),
                 (-420.0, side * 38.0, 8.0, 29.5, 23.0),
                 (-438.0, side * 42.0, 7.0, 30.8, 24.0)]
        parts.append(loft_span(rings, LIGHT, deck_section, 0.6,
                               "engine_shoulder_" + tag))
    for i, (x, z) in enumerate(NOZZLES):
        parts += nozzle_parts("nozzle_%d" % i, x, z)
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(spar((side * 30.0, -452.0, 28.5),
                          (side * 30.0, -498.0, 28.5),
                          (1.8, 1.8, 1.8), (0.9, 0.9, 0.9), LIGHT,
                          name="antenna_stern_" + tag))
    return parts


def socket_parts(index, x, y, zs, up, cls):
    r_out, r_in, r2_out, r2_in, r_cap = SOCKET_SPEC[cls]
    parts = []
    z0 = min(zs + up * -1.2, zs + up * 2.4)
    z1 = max(zs + up * -1.2, zs + up * 2.4)
    parts.append(ring_z(x, y, z0, z1, r_out, r_in, LIGHT, 8,
                        "socket_%d_base" % index))
    z0 = min(zs + up * 0.8, zs + up * 3.6)
    z1 = max(zs + up * 0.8, zs + up * 3.6)
    parts.append(ring_z(x, y, z0, z1, r2_out, r2_in, LIGHT, 8,
                        "socket_%d_inner" % index))
    z0 = min(zs + up * -0.8, zs + up * 1.4)
    z1 = max(zs + up * -0.8, zs + up * 1.4)
    parts.append(Part("socket_%d_cap" % index,
                      kit.disc(x, y, z0, z1, r_cap, 8), PANEL, 0.0))
    return parts


def hardpoints_module():
    parts = []
    for name, cx, y0, y1, hw, top_z in CAP_PADS:
        parts.append(span_block(cx, y0, y1, hw, top_z, top_z - 19.0,
                                HULL, deck_section, 1.0, name))
    for name, cx, y0, y1, hw, top_z, bot_z in LARGE_PADS:
        parts.append(span_block(cx, y0, y1, hw, top_z, bot_z,
                                HULL, kit.section8, 1.0, name))
    for name, cx, y0, y1, hw, top_z, bot_z in SMALL_PADS:
        parts.append(span_block(cx, y0, y1, hw, top_z, bot_z,
                                HULL, deck_section, 0.7, name))
    for i, (x, y, zs, up, cls) in enumerate(MOUNTS[:3]):
        for side, tag in ((-1.0, "port"), (1.0, "star")):
            parts.append(spar((side * 21.8, y - 22.0, zs + 0.6),
                              (side * 21.8, y + 22.0, zs + 0.6),
                              (1.2, 1.0, 1.0), (1.2, 1.0, 1.0), ACCENT,
                              name="pad_%d_guide_%s" % (i, tag)))
    for i, (x, y, zs, up, cls) in enumerate(MOUNTS):
        parts += socket_parts(i, x, y, zs, up, cls)
    return parts


def all_modules():
    return [
        ("hull", hull_module()),
        ("prow", prow_module()),
        ("deck", deck_module()),
        ("citadel", citadel_module()),
        ("bastions", bastion_module()),
        ("radiators", radiator_module()),
        ("engines", engine_module()),
        ("hardpoints", hardpoints_module()),
    ]


def make_materials():
    return {key: kit.material("Titan" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in TITAN_PALETTE.items()}
