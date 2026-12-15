"""Faceted battleship module vocabulary: 1000 m fortress hull with layered armour belts.

Design statement -- broad, armoured, deliberate.  A wide eight-point hull carries
a raked prow crown, two massive flank bastions, a flush stepped fortress command
stack and a six-bell stern, so the silhouette reads as one heavy line-of-battle
hull.  Functional story: the prow crown and cheek plates shield the bow, the
flank bastions mount four large dorsal sockets inside raised octagonal collars,
the command tiers carry the forward visor and two medium sockets, the aft flanks
shed heat through stacked radiator vanes, and six octagonal bells exhaust the
stern.  Forbidden: plain cuboids, smooth tubes, vertical command towers or
separate scaled-up destroyer forms.  Visual beat: a wide orange brow visor,
restrained flank seams and orange bell rims against steel-blue plates.

All cross-sections are eight-point kit lofts (section8 / section_spar and the
eight-point flat deck section below).  Circular forms use eight segments
(collars, discs and bells).  Add-on blocks sink into their parent or stand
proud; the builder checks each pair of parts for coplanar overlap.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

BATTLESHIP_PALETTE = {
    HULL: ((0.12, 0.22, 0.46), 0.62),
    PANEL: ((0.06, 0.09, 0.15), 0.75),
    LIGHT: ((0.36, 0.48, 0.66), 0.55),
    ACCENT: ((1.00, 0.52, 0.20), 0.35),
}

# Main hull stations: (y, half_w, top, bottom), eight-point section8, cz = 0.
HULL_MAIN = [
    (485.0, 12.0, 6.0, 4.0),
    (450.0, 26.0, 13.0, 9.0),
    (395.0, 44.0, 21.0, 14.0),
    (315.0, 58.0, 27.0, 18.0),
    (215.0, 68.0, 32.0, 22.0),
    (105.0, 76.0, 35.0, 22.0),
    (-10.0, 80.0, 36.0, 23.0),
    (-125.0, 80.0, 36.0, 23.0),
    (-235.0, 78.0, 35.0, 23.0),
    (-330.0, 72.0, 32.0, 22.0),
    (-415.0, 62.0, 29.0, 21.0),
]

# Ventral keel: (y, cx, cz, half_w, top, bottom), section8.
KEEL = [
    (250.0, 0.0, -21.5, 3.0, 2.0, 1.6),
    (180.0, 0.0, -23.5, 5.0, 3.5, 2.5),
    (60.0, 0.0, -26.0, 6.0, 4.5, 4.0),
    (-60.0, 0.0, -27.5, 6.5, 5.0, 4.5),
    (-180.0, 0.0, -27.5, 6.5, 5.5, 4.5),
    (-300.0, 0.0, -26.0, 5.5, 4.5, 4.0),
    (-400.0, 0.0, -24.0, 3.5, 3.0, 2.0),
]

KEEL_BLADE = [
    (110.0, 0.0, -32.5, 2.2, 4.0, 2.5),
    (-30.0, 0.0, -37.0, 4.0, 6.5, 5.0),
    (-180.0, 0.0, -37.0, 4.0, 6.5, 5.0),
    (-320.0, 0.0, -31.5, 2.2, 4.0, 2.5),
]

# Raised mid deck (section_deck): flat top z=42 from y=180 to y=-255.
RAISED_DECK = [
    (225.0, 0.0, 31.0, 18.0, 5.0, 5.0),
    (180.0, 0.0, 33.5, 30.0, 8.5, 8.5),
    (120.0, 0.0, 33.5, 37.0, 8.5, 8.5),
    (20.0, 0.0, 33.5, 41.0, 8.5, 8.5),
    (-100.0, 0.0, 33.5, 42.0, 8.5, 8.5),
    (-190.0, 0.0, 33.5, 43.0, 8.5, 8.5),
    (-255.0, 0.0, 33.5, 38.0, 8.5, 8.5),
    (-292.0, 0.0, 31.0, 24.0, 5.0, 5.0),
]

# Forward armoured sill deck (section_deck): flat top z=38 from y=322 to y=262.
SILL_DECK = [
    (348.0, 0.0, 30.5, 14.0, 7.5, 7.5),
    (322.0, 0.0, 30.5, 26.0, 7.5, 7.5),
    (262.0, 0.0, 30.5, 31.0, 7.5, 7.5),
    (230.0, 0.0, 30.5, 22.0, 7.5, 7.5),
]

# Prow crown (section8): heavy forward-raked hood over the forward hull.
PROW_CROWN = [
    (500.0, 0.0, 13.0, 14.0, 11.0, 6.0),
    (474.0, 0.0, 13.0, 26.0, 17.0, 10.0),
    (435.0, 0.0, 13.0, 38.0, 25.0, 13.0),
    (388.0, 0.0, 13.0, 46.0, 29.0, 15.0),
    (342.0, 0.0, 12.0, 50.0, 27.0, 16.0),
]

# Lower prow ram under the crown (section8), ends just behind the crown tip.
PROW_RAM = [
    (498.0, 0.0, 5.0, 12.0, 6.5, 4.0),
    (484.0, 0.0, 4.0, 20.0, 9.0, 6.5),
    (452.0, 0.0, 2.0, 30.0, 12.0, 9.0),
    (410.0, 0.0, 0.0, 38.0, 15.0, 12.0),
]

# Prow cheek plates per side (mirrored on -X), section8: (y, cx, cz, hw, top, bottom).
PROW_CHEEK = [
    (452.0, 34.8, 10.0, 3.5, 8.0, 7.0),
    (415.0, 43.4, 10.0, 4.0, 9.0, 8.0),
    (378.0, 48.9, 10.0, 4.0, 8.5, 7.5),
    (345.0, 51.7, 10.0, 3.0, 6.5, 5.5),
]

# Flank bastion per side (section_deck): flat top z=40 from y=70 to y=-255.
BASTION = [
    (112.0, 56.0, 2.0, 12.0, 28.0, 20.0),
    (70.0, 63.0, 6.0, 21.0, 34.0, 26.0),
    (20.0, 66.5, 10.0, 24.0, 30.0, 30.0),
    (-110.0, 67.0, 10.0, 24.0, 30.0, 30.0),
    (-205.0, 66.5, 10.0, 24.0, 30.0, 30.0),
    (-255.0, 62.0, 8.0, 20.0, 32.0, 26.0),
    (-300.0, 52.0, 6.0, 12.0, 26.0, 20.0),
]

# Outboard flank armour plate per side (section_spar): outer face x = 93.5.
BASTION_PLATE = [
    (34.0, 87.0, 8.0, 3.5, 12.0, 12.0),
    (-16.0, 89.5, 8.0, 4.0, 16.0, 16.0),
    (-222.0, 89.5, 8.0, 4.0, 16.0, 16.0),
    (-256.0, 86.0, 7.0, 3.0, 11.0, 11.0),
]

# Radiator vanes per side: stacked horizontal plates (section_spar) at four heights.
VANE_LEVELS = (-5.0, 4.0, 13.0, 22.0)
VANE_RINGS = [
    (-312.0, 73.0, 8.0, 1.4, 1.4),
    (-338.0, 76.0, 12.0, 1.5, 1.5),
    (-374.0, 74.0, 11.0, 1.4, 1.4),
    (-396.0, 68.0, 7.0, 1.2, 1.2),
]

# Fortress command stack on the raised deck, section8 except tier 0 (section_deck).
TIER0 = [
    (95.0, 0.0, 42.0, 24.0, 6.5, 5.5),
    (76.0, 0.0, 44.5, 31.0, 9.0, 8.5),
    (10.0, 0.0, 46.3, 34.0, 9.5, 10.8),
    (-120.0, 0.0, 46.3, 34.0, 9.5, 10.8),
    (-152.0, 0.0, 44.5, 29.0, 9.0, 8.5),
    (-170.0, 0.0, 42.0, 22.0, 6.5, 5.5),
]

TIER1 = [
    (44.0, 0.0, 57.0, 23.0, 5.0, 3.5),
    (20.0, 0.0, 57.0, 26.0, 5.0, 3.5),
    (-96.0, 0.0, 57.0, 26.0, 5.0, 3.5),
    (-122.0, 0.0, 56.5, 22.0, 4.4, 3.5),
    (-138.0, 0.0, 55.5, 14.0, 3.2, 3.0),
]

TIER2 = [
    (8.0, 0.0, 61.5, 10.0, 3.0, 3.0),
    (-6.0, 0.0, 62.0, 16.0, 4.0, 3.2),
    (-42.0, 0.0, 62.0, 17.0, 4.0, 3.2),
    (-82.0, 0.0, 62.0, 16.0, 3.8, 3.2),
    (-100.0, 0.0, 61.0, 10.0, 2.8, 2.8),
]

TIER3 = [
    (-18.0, 0.0, 65.5, 5.0, 2.0, 2.0),
    (-28.0, 0.0, 66.0, 8.5, 2.4, 2.2),
    (-58.0, 0.0, 66.0, 8.5, 2.4, 2.2),
    (-74.0, 0.0, 65.5, 5.0, 1.8, 2.0),
]

# Stern engine block (section8).
ENGINE_BLOCK = [
    (-382.0, 0.0, 0.0, 56.0, 25.0, 20.0),
    (-424.0, 0.0, 0.0, 66.0, 28.0, 23.0),
    (-466.0, 0.0, 0.0, 68.0, 28.0, 23.0),
    (-478.0, 0.0, 0.0, 66.0, 26.0, 22.0),
]

# Exhaust bells: (tag, x, z, y_attach, y_lip, r_throat, r_lip, segments).
BELLS = [
    ("nozzle_large_port", -18.0, 1.5, -470.0, -498.0, 11.4, 15.0, 8),
    ("nozzle_large_star", 18.0, 1.5, -470.0, -498.0, 11.4, 15.0, 8),
    ("nozzle_upper_port", -52.0, 12.0, -472.0, -496.0, 6.9, 9.4, 8),
    ("nozzle_upper_star", 52.0, 12.0, -472.0, -496.0, 6.9, 9.4, 8),
    ("nozzle_lower_port", -52.0, -12.0, -472.0, -496.0, 6.9, 9.4, 8),
    ("nozzle_lower_star", 52.0, -12.0, -472.0, -496.0, 6.9, 9.4, 8),
]

MOUNT_RADII = {
    "large": (16.5, 12.6, 12.0),
    "medium": (11.5, 8.8, 8.3),
    "small": (7.5, 5.7, 5.3),
}
MOUNT_DEPTH = {
    "large": (5.0, 3.0, 2.2, 1.3),
    "medium": (4.0, 2.4, 1.8, 1.1),
    "small": (3.2, 2.0, 1.5, 0.9),
}

# Empty weapon sockets in fixed order:
# 0-3 large dorsal, 4-5 medium dorsal, 6-7 large ventral,
# 8-11 small dorsal, 12-13 small ventral.
SOCKETS = [
    ("s0_large_up_port_fore", -66.5, -30.0, 40.0, 1, "large"),
    ("s1_large_up_star_fore", 66.5, -30.0, 40.0, 1, "large"),
    ("s2_large_up_port_aft", -66.5, -175.0, 40.0, 1, "large"),
    ("s3_large_up_star_aft", 66.5, -175.0, 40.0, 1, "large"),
    ("s4_medium_up_fore", 0.0, 120.0, 42.0, 1, "medium"),
    ("s5_medium_up_aft", 0.0, -210.0, 42.0, 1, "medium"),
    ("s6_large_down_port", -25.0, -45.0, -23.0, -1, "large"),
    ("s7_large_down_star", 25.0, -45.0, -23.0, -1, "large"),
    ("s8_small_up_bow_port", -16.0, 282.0, 38.0, 1, "small"),
    ("s9_small_up_bow_star", 16.0, 282.0, 38.0, 1, "small"),
    ("s10_small_up_aft_port", -16.0, -242.0, 42.0, 1, "small"),
    ("s11_small_up_aft_star", 16.0, -242.0, 42.0, 1, "small"),
    ("s12_small_down_fore_port", -16.0, 150.0, -22.0, -1, "small"),
    ("s13_small_down_fore_star", 16.0, 150.0, -22.0, -1, "small"),
]


def deck_section(half_w, top, bottom):
    """Eight-point flat deck section: wide flat top, chamfered shoulders, keeled belly."""
    return [
        (half_w, -bottom * 0.45),
        (half_w, top * 0.62),
        (half_w * 0.82, top),
        (-half_w * 0.82, top),
        (-half_w, top * 0.62),
        (-half_w, -bottom * 0.45),
        (-half_w * 0.52, -bottom),
        (half_w * 0.52, -bottom),
    ]


def _interp(table, y, col):
    for i in range(len(table) - 1):
        y0, y1 = table[i][0], table[i + 1][0]
        if y0 >= y >= y1:
            t = (y0 - y) / (y0 - y1)
            return table[i][col] + (table[i + 1][col] - table[i][col]) * t
    row = table[0] if y > table[0][0] else table[-1]
    return row[col]


def loft8(rings, material, profile=kit.section8, bevel=0.3, name="body"):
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
    return parts


def hull_module():
    parts = []
    main = [(y, 0.0, 0.0, hw, top, bottom)
            for y, hw, top, bottom in HULL_MAIN]
    parts.append(loft8(main, HULL, profile=kit.section8, bevel=0.55,
                       name="hull_main"))
    parts.append(loft8(KEEL, PANEL, profile=kit.section8, bevel=0.28,
                       name="keel"))
    parts.append(loft8(KEEL_BLADE, PANEL, profile=kit.section_spar,
                       bevel=0.2, name="keel_blade"))
    parts.append(loft8(RAISED_DECK, HULL, profile=deck_section, bevel=0.45,
                       name="raised_deck"))
    parts.append(loft8(SILL_DECK, HULL, profile=deck_section, bevel=0.4,
                       name="sill_deck"))
    return parts


def bow_module():
    parts = []
    parts.append(loft8(PROW_CROWN, HULL, profile=kit.section8, bevel=0.5,
                       name="prow_crown"))
    parts.append(loft8(PROW_RAM, LIGHT, profile=kit.section8, bevel=0.35,
                       name="prow_ram"))
    belt = []
    for y in (458.0, 436.0):
        cz = _interp(PROW_CROWN, y, 2)
        hw = _interp(PROW_CROWN, y, 3) * 1.045
        top = _interp(PROW_CROWN, y, 4) * 1.045
        bottom = _interp(PROW_CROWN, y, 5) * 1.045
        belt.append((y, 0.0, cz, hw, top, bottom))
    parts.append(loft8(belt, LIGHT, profile=kit.section8, bevel=0.35,
                       name="crown_belt"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        cheek = [(y, side * cx, cz, hw, top, bottom)
                 for y, cx, cz, hw, top, bottom in PROW_CHEEK]
        parts.append(loft8(cheek, LIGHT, profile=kit.section8, bevel=0.3,
                           name="prow_cheek_" + tag))
        strip = []
        for y in (450.0, 415.0, 378.0, 347.0):
            cx = _interp(PROW_CHEEK, y, 1)
            hw = _interp(PROW_CHEEK, y, 3)
            strip.append((y, side * cx, 10.0, hw + 0.9, 1.3, 1.3))
        parts.append(loft8(strip, ACCENT, profile=kit.section_spar, bevel=0.0,
                           name="prow_strip_" + tag))
    spine = []
    for y, hw in ((492.0, 2.4), (462.0, 6.0), (420.0, 9.0), (372.0, 11.0),
                  (352.0, 12.0)):
        top_z = _interp(PROW_CROWN, y, 2) + _interp(PROW_CROWN, y, 4)
        spine.append((y, 0.0, top_z - 0.4, hw, 1.4, 4.0))
    parts.append(loft8(spine, LIGHT, profile=kit.section_spar, bevel=0.22,
                       name="crown_spine"))
    parts.append(sm.mast((0.0, 470.0, 30.5), (0.0, 499.0, 27.0), 0.8,
                         LIGHT, "prow_antenna"))
    return parts


def belt_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        bastion = [(y, side * cx, cz, hw, top, bottom)
                   for y, cx, cz, hw, top, bottom in BASTION]
        parts.append(loft8(bastion, HULL, profile=deck_section, bevel=0.5,
                           name="bastion_" + tag))
        plate = [(y, side * cx, cz, hw, top, bottom)
                 for y, cx, cz, hw, top, bottom in BASTION_PLATE]
        parts.append(loft8(plate, LIGHT, profile=kit.section_spar, bevel=0.35,
                           name="bastion_plate_" + tag))
        for k, (y0, y1) in enumerate(((-78.0, -36.0), (-182.0, -136.0))):
            strip = [(y0, side * 89.5, 8.0, 4.7, 1.4, 1.4),
                     (y1, side * 89.5, 8.0, 4.7, 1.4, 1.4)]
            parts.append(loft8(strip, ACCENT, profile=kit.section_spar,
                               bevel=0.0, name="flank_seam_%s_%d" % (tag, k)))
        parts.append(sm.block(side * 90.0, 8.0, -132.0, -96.0, 4.0, 3.0, 3.2,
                              PANEL, bevel=0.25, name="flank_vent_" + tag))
        for i, cz in enumerate(VANE_LEVELS):
            vane = [(y, side * cx, cz, hw, top, bottom)
                    for y, cx, hw, top, bottom in VANE_RINGS]
            mat = LIGHT if i in (1, 2) else PANEL
            parts.append(loft8(vane, mat, profile=kit.section_spar,
                               bevel=0.16,
                               name="rad_vane_%s_%d" % (tag, i)))
    return parts


def command_module():
    parts = []
    parts.append(loft8(TIER0, HULL, profile=deck_section, bevel=0.45,
                       name="tier0"))
    parts.append(loft8(TIER1, LIGHT, profile=kit.section8, bevel=0.35,
                       name="tier1"))
    parts.append(loft8(TIER2, PANEL, profile=kit.section8, bevel=0.3,
                       name="tier2"))
    parts.append(loft8(TIER3, LIGHT, profile=kit.section8, bevel=0.25,
                       name="tier3"))
    parts.append(sm.block(0.0, 59.9, 40.0, 52.0, 19.0, 2.6, 3.0,
                          PANEL, bevel=0.25, name="brow"))
    parts.append(sm.block(0.0, 60.1, 50.0, 54.5, 18.0, 2.2, 2.6,
                          ACCENT, kit.section_spar, 0.0, "visor"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 24.0, 56.2, -124.0, -8.0, 4.5,
                              4.2, 4.5, PANEL, bevel=0.3,
                              name="sponson_" + tag))
        parts.append(loft8([(-112.0, side * 28.9, 56.4, 0.75, 1.2, 1.2),
                            (-20.0, side * 28.9, 56.4, 0.75, 1.2, 1.2)],
                           ACCENT, profile=kit.section_spar, bevel=0.0,
                           name="sponson_slit_" + tag))
        parts.append(loft8([(-84.0, side * 26.2, 58.0, 0.8, 1.2, 1.2),
                            (-24.0, side * 26.2, 58.0, 0.8, 1.2, 1.2)],
                           ACCENT, profile=kit.section_spar, bevel=0.0,
                           name="tier1_slit_" + tag))
        parts.append(loft8([(-18.0, side * 6.3, 67.0, 1.1, 3.0, 1.6),
                            (-28.0, side * 6.3, 67.4, 1.25, 4.4, 1.6),
                            (-64.0, side * 6.3, 67.4, 1.25, 4.4, 1.6),
                            (-76.0, side * 6.3, 67.0, 1.0, 2.8, 1.6)],
                           LIGHT, profile=kit.section_spar, bevel=0.16,
                           name="sensor_blade_" + tag))
        parts.append(sm.block(side * 25.0, 42.5, -194.0, -176.0, 3.5, 2.0,
                              2.5, LIGHT, bevel=0.2,
                              name="aft_hatch_" + tag))
    parts.append(sm.oct_disc(0.0, -40.0, 68.0, 69.6, 4.0, PANEL,
                             "sensor_base"))
    parts.append(sm.oct_disc(0.0, -40.0, 69.2, 70.8, 2.9, LIGHT,
                             "sensor_dish"))
    return parts


def engine_module():
    parts = []
    parts.append(loft8(ENGINE_BLOCK, PANEL, profile=kit.section8, bevel=0.45,
                       name="engine_block"))
    for tag, x, z, y_attach, y_lip, r_throat, r_lip, segments in BELLS:
        parts += nozzle_parts(tag, x, z, y_attach, y_lip,
                              r_throat, r_lip, segments)
    parts.append(sm.block(0.0, 28.0, -464.0, -428.0, 32.0, 4.0, 5.0,
                          LIGHT, bevel=0.35, name="engine_cap"))
    parts.append(sm.block(0.0, 32.0, -456.0, -436.0, 11.0, 0.9, 1.2,
                          ACCENT, kit.section_spar, 0.0, "engine_slit"))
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
        ("belt", belt_module()),
        ("command", command_module()),
        ("engine", engine_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Battleship" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in BATTLESHIP_PALETTE.items()}
