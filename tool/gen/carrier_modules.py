"""Carrier module vocabulary: 2000 m bastion flight-deck carrier.

Design statement -- layered, lean, deliberate.  A slender triangular wedge
core carries a stepped three-tier armoured flight deck and gallery, two low
stepped fortress islands (fore starboard, aft port), a central hangar
cathedral with an orange-browed forward mouth, oversized outboard wing pods
on heavy root booms, flank hangar bands with bright lips and ribs, layered
aft radiator combs over the wings and a six-bell octagonal stern cluster.
Functional story: twelve empty weapon sockets ride raised pads and sponsons
(four large up on fore/aft deck pads, two large down on ventral sponsons,
two small up on the forward gallery roof, two small up on the wing pads, two
small down on the belly); both flanks open into recessed dark hangar mouths
with bright lips, vertical ribs and orange light bars; the wing pods house
outboard bays and the radiator combs shed drive heat.  Forbidden: plain
cuboids, smooth cylinders or rings, vertical towers, masts or spikes on the
spine, modelled weapon barrels, deep belly bulges.  Visual events: the orange
gallery seam lines and cross seams, the orange-browed forward hangar mouth,
the flank hangar light bars, the orange island visors and strips, the
radiator accent bars and the six orange-rimmed stern bells.

Authored in Blender's frame -- bow +Y, up +Z (metres).  Every section is one
of kit's 8-point profiles (section8 / section_spar / the eight-point deck
section below); circular rings, discs and bells use 8 segments.  Add-on
blocks sink into their parent or stand proud, so no two parts share a coplanar
overlapping face.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

CARRIER_PALETTE = {
    HULL: ((0.12, 0.22, 0.46), 0.62),
    PANEL: ((0.06, 0.09, 0.15), 0.75),
    LIGHT: ((0.36, 0.48, 0.66), 0.55),
    ACCENT: ((1.00, 0.52, 0.20), 0.35),
}

# Main core hull: (y, cx, half_w, z_top, z_bot), bow +Y, stern -Y (metres).
HULL_RINGS = [
    (985.0, 0.0, 8.0, 22.0, 4.0),
    (940.0, 0.0, 24.0, 36.0, 0.0),
    (860.0, 0.0, 48.0, 44.0, -8.0),
    (720.0, 0.0, 74.0, 50.0, -18.0),
    (520.0, 0.0, 102.0, 54.0, -28.0),
    (260.0, 0.0, 126.0, 56.0, -36.0),
    (0.0, 0.0, 138.0, 58.0, -42.0),
    (-300.0, 0.0, 142.0, 58.0, -42.0),
    (-560.0, 0.0, 138.0, 54.0, -38.0),
    (-720.0, 0.0, 126.0, 46.0, -32.0),
    (-820.0, 0.0, 110.0, 38.0, -26.0),
    (-900.0, 0.0, 86.0, 28.0, -18.0),
]

# Wide armoured flight deck tier: (y, cx, half_w, z_top, z_bot).
DECK_RINGS = [
    (965.0, 0.0, 26.0, 48.0, 26.0),
    (910.0, 0.0, 72.0, 64.0, 34.0),
    (820.0, 0.0, 112.0, 75.0, 38.0),
    (660.0, 0.0, 146.0, 82.0, 42.0),
    (450.0, 0.0, 158.0, 86.0, 44.0),
    (100.0, 0.0, 162.0, 88.0, 44.0),
    (-350.0, 0.0, 162.0, 88.0, 44.0),
    (-600.0, 0.0, 154.0, 84.0, 44.0),
    (-750.0, 0.0, 134.0, 76.0, 42.0),
    (-855.0, 0.0, 106.0, 66.0, 30.0),
]

# Second armour gallery tier: (y, cx, half_w, z_top, z_bot).
GALLERY_RINGS = [
    (640.0, 0.0, 44.0, 99.0, 68.0),
    (560.0, 0.0, 84.0, 105.0, 62.0),
    (430.0, 0.0, 102.0, 110.0, 56.0),
    (180.0, 0.0, 106.0, 113.0, 56.0),
    (-260.0, 0.0, 106.0, 113.0, 56.0),
    (-480.0, 0.0, 98.0, 109.0, 60.0),
    (-600.0, 0.0, 80.0, 103.0, 64.0),
    (-660.0, 0.0, 46.0, 95.0, 70.0),
]

# Central hangar cathedral tier: (y, cx, half_w, z_top, z_bot).
CATHEDRAL_RINGS = [
    (460.0, 0.0, 28.0, 117.0, 88.0),
    (390.0, 0.0, 52.0, 123.0, 94.0),
    (250.0, 0.0, 64.0, 127.0, 96.0),
    (60.0, 0.0, 68.0, 128.0, 96.0),
    (-220.0, 0.0, 68.0, 128.0, 96.0),
    (-400.0, 0.0, 60.0, 124.0, 96.0),
    (-520.0, 0.0, 48.0, 119.0, 92.0),
    (-590.0, 0.0, 26.0, 113.0, 90.0),
]

# Oversized outboard wing pod per side: (y, cx_abs, half_w, z_top, z_bot).
WING_RINGS = [
    (380.0, 190.0, 16.0, 54.0, 36.0),
    (300.0, 194.0, 24.0, 62.0, 32.0),
    (120.0, 196.0, 28.0, 66.0, 30.0),
    (-160.0, 196.0, 28.0, 66.0, 30.0),
    (-420.0, 194.0, 26.0, 64.0, 32.0),
    (-570.0, 190.0, 20.0, 58.0, 34.0),
    (-640.0, 184.0, 12.0, 50.0, 36.0),
]

# Outboard hangar pod riding the wing: (y, cx_abs, half_w, z_top, z_bot).
WING_POD_RINGS = [
    (110.0, 194.0, 18.0, 72.0, 34.0),
    (50.0, 196.0, 25.0, 82.0, 26.0),
    (-40.0, 197.0, 26.0, 86.0, 22.0),
    (-150.0, 196.0, 25.0, 84.0, 24.0),
    (-230.0, 194.0, 18.0, 74.0, 32.0),
]

# Heavy wing root booms: (cx, cz, y0, y1, half_w, top, bottom).
WING_ROOT_BOOMS = (
    (154.0, 54.0, 276.0, 374.0, 36.0, 24.0, 24.0),
    (154.0, 56.0, 60.0, 155.0, 36.0, 26.0, 26.0),
    (154.0, 57.0, -165.0, -70.0, 36.0, 25.0, 25.0),
    (154.0, 54.5, -390.0, -295.0, 36.0, 24.0, 24.0),
)

# Stern engine block: (y, cx, half_w, z_top, z_bot).
ENGINE_RINGS = [
    (-735.0, 0.0, 98.0, 52.0, -38.0),
    (-785.0, 0.0, 118.0, 56.0, -44.0),
    (-870.0, 0.0, 124.0, 56.0, -48.0),
    (-935.0, 0.0, 112.0, 46.0, -46.0),
    (-965.0, 0.0, 94.0, 36.0, -40.0),
]

HANGAR_RIBS = (223.0, 94.0, -36.0, -166.0, -295.0)
HANGAR_BAYS = ((279.0, 235.0), (211.0, 106.0), (82.0, -24.0),
               (-48.0, -154.0), (-178.0, -283.0), (-307.0, -395.0))
HANGAR_STRIP_ROWS = ((24.2, 17.8), (9.2, 2.8))

RAD_VANES = ((78.0, LIGHT), (87.0, PANEL), (96.0, LIGHT),
             (105.0, PANEL))

NOZZLES = ((-52.0, 24.0), (0.0, 24.0), (52.0, 24.0),
           (-52.0, -24.0), (0.0, -24.0), (52.0, -24.0))

NOZZLE_Y_ATTACH = -880.0
NOZZLE_Y_LIP = -976.0
NOZZLE_R_THROAT = 14.0
NOZZLE_R_LIP = 20.0

SOCKET_SPEC = {
    "large": (36.0, 27.0, 22.0),
    "small": (20.0, 15.0, 12.0),
}

LARGE_FORE_PAD_TOP = 94.0
LARGE_AFT_PAD_TOP = 90.0
VENTRAL_PAD_BOTTOM = -50.0
WING_PAD_TOP = 76.0

# Empty weapon sockets: 0-3 large up, 4-5 large down, 6-9 small up,
# 10-11 small down.  (name, x, y, facing, size); z is the mounting surface.
SOCKETS = [
    ("large_port_fore", -46.0, 714.0, 1, "large"),
    ("large_star_fore", 46.0, 714.0, 1, "large"),
    ("large_port_aft", -50.0, -714.0, 1, "large"),
    ("large_star_aft", 50.0, -714.0, 1, "large"),
    ("large_port_ventral", -80.0, -140.0, -1, "large"),
    ("large_star_ventral", 80.0, -140.0, -1, "large"),
    ("small_port_gallery", -34.0, 555.0, 1, "small"),
    ("small_star_gallery", 34.0, 555.0, 1, "small"),
    ("small_wing_port", -194.0, 211.0, 1, "small"),
    ("small_wing_star", 194.0, 211.0, 1, "small"),
    ("small_port_ventral", -24.0, 540.0, -1, "small"),
    ("small_star_ventral", 24.0, 540.0, -1, "small"),
]


def deck_section(half_w, top, bottom):
    """Eight-point deck section: wide flat top, chamfered shoulders, keeled belly."""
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


def loft_y(rings, material, profile=kit.section8, bevel=1.0, name="body"):
    """Eight-point loft along Y.  Each ring is (y, cx, half_w, z_top, z_bot)."""
    sections = []
    for y, cx, hw, zt, zb in rings:
        cz = (zt + zb) * 0.5
        t = (zt - zb) * 0.5
        pts = [(cx + x, cz + z) for x, z in profile(hw, t, t)]
        sections.append((y, pts))
    return Part(name, kit.loft(sections), material, bevel)


def spar(p0, p1, s0, s1, material, bevel=0.0, name="spar"):
    return Part(name, kit.strut(p0, p1, s0, s1, kit.section_spar),
                material, bevel)


def _ring_value(rings, y, index):
    """Linearly interpolate a ring field at y (rings ordered descending y)."""
    for i in range(len(rings) - 1):
        y0, y1 = rings[i][0], rings[i + 1][0]
        if y0 >= y >= y1:
            t = (y0 - y) / (y0 - y1)
            return rings[i][index] + (rings[i + 1][index]
                                      - rings[i][index]) * t
    raise ValueError("y %.2f outside ring span" % y)


def deck_top(y):
    return _ring_value(DECK_RINGS, y, 3)


def gallery_top(y):
    return _ring_value(GALLERY_RINGS, y, 3)


def gallery_half(y):
    return _ring_value(GALLERY_RINGS, y, 2)


def hull_bottom(y):
    return _ring_value(HULL_RINGS, y, 4)


def wing_top(y):
    return _ring_value(WING_RINGS, y, 3)


def wing_cx(y):
    return _ring_value(WING_RINGS, y, 1)


def ring_z(x, y, z0, z1, r_out, r_in, material, segments=8, name="ring"):
    """Octagonal washer around the Z axis (raised socket collar)."""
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
    for loop in range(4):
        a = loop * segments
        b = ((loop + 1) % 4) * segments
        for i in range(segments):
            j = (i + 1) % segments
            faces.append((a + i, a + j, b + j, b + i))
    return Part(name, (verts, faces), HULL, 0.0)


def nozzle_parts(tag, x, z):
    parts = []
    wall_t, wall_l = 2.4, 2.4
    y_attach, y_lip = NOZZLE_Y_ATTACH, NOZZLE_Y_LIP
    r_throat, r_lip = NOZZLE_R_THROAT, NOZZLE_R_LIP
    parts.append(nozzle_shell(x, z, y_attach, y_lip, r_throat, r_lip,
                              wall_t, wall_l, 8, tag + "_shell"))
    y_plug = y_lip + 9.0
    t = (y_plug - y_attach) / (y_lip - y_attach)
    r_tunnel = ((r_throat - wall_t)
                + ((r_lip - wall_l) - (r_throat - wall_t)) * t)
    r_plug = r_tunnel + 0.4
    parts.append(Part(tag + "_plug",
                      kit.bell(x, z, y_attach + 3.0, y_plug,
                               r_plug, r_plug, 8), PANEL, 0.0))
    parts.append(Part(tag + "_lip",
                      kit.annulus(x, z, y_lip - 14.0, y_lip + 4.0,
                                  r_lip + 3.5, r_lip - 4.5, 8),
                      LIGHT, 0.0))
    parts.append(Part(tag + "_rim",
                      kit.annulus(x, z, y_lip - 24.0, y_lip - 16.0,
                                  r_lip + 2.5, r_lip - 1.5, 8),
                      ACCENT, 0.0))
    return parts


def hull_module():
    parts = []
    parts.append(loft_y(HULL_RINGS, HULL, kit.section8, 1.6, "hull_core"))
    parts.append(loft_y(DECK_RINGS, HULL, deck_section, 1.5, "deck_flight"))
    parts.append(loft_y(GALLERY_RINGS, HULL, deck_section, 1.3,
                        "deck_gallery"))
    parts.append(loft_y(CATHEDRAL_RINGS, HULL, deck_section, 1.2,
                        "deck_cathedral"))
    return parts


def prow_module():
    parts = []
    parts.append(loft_y([
        (890.0, 0.0, 42.0, 76.0, 56.0),
        (945.0, 0.0, 28.0, 68.0, 42.0),
        (985.0, 0.0, 14.0, 52.0, 20.0),
        (1000.0, 0.0, 5.0, 34.0, 14.0),
    ], LIGHT, deck_section, 1.0, "prow_blade"))
    for side, tag in ((-1.0, "l"), (1.0, "r")):
        parts.append(spar((side * 56.0, 780.0, 79.0),
                          (side * 20.0, 905.0, 69.0),
                          (4.0, 4.5, 4.5), (2.4, 3.0, 3.0), LIGHT,
                          name="prow_rail_" + tag))
        parts.append(spar((side * 24.0, 890.0, 72.0),
                          (side * 8.0, 998.0, 48.0),
                          (2.2, 2.2, 2.2), (1.1, 1.1, 1.1), LIGHT,
                          name="antenna_bow_" + tag))
    parts.append(spar((-12.0, 986.0, 42.0), (12.0, 986.0, 42.0),
                      (2.4, 3.0, 3.0), (2.4, 3.0, 3.0), ACCENT,
                      name="prow_bar"))
    return parts


def deck_module():
    parts = []
    stations = (900.0, 790.0, 660.0, 480.0, 250.0, -50.0, -350.0,
                -600.0, -760.0, -820.0)
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        rings = []
        for y in stations:
            cx = side * (0.88 * deck_half(y) - 9.0)
            zt = deck_top(y) + 4.0
            zb = deck_top(y) - 9.0
            rings.append((y, cx, 8.0, zt, zb))
        parts.append(loft_y(rings, LIGHT, deck_section, 0.8,
                            "deck_strake_" + tag))

        seam = []
        for y in (600.0, 480.0, 330.0, 120.0, -100.0, -320.0, -540.0,
                  -620.0):
            cx = side * (0.80 * gallery_half(y))
            seam.append((y, cx, 3.2,
                         gallery_top(y) + 2.4, gallery_top(y) - 2.6))
        parts.append(loft_y(seam, ACCENT, kit.section_spar, 0.0,
                            "deck_seam_" + tag))

    for y, half_x, z, tag in ((515.0, 66.0, gallery_top(515.0) + 1.0, "fore"),
                              (-620.0, 48.0, gallery_top(-620.0) + 1.0, "aft")):
        parts.append(spar((-half_x, y, z), (half_x, y, z),
                          (3.0, 2.6, 1.8), (3.0, 2.6, 1.8), ACCENT,
                          name="deck_seam_cross_" + tag))

    parts.append(sm.block(0.0, 130.0, -130.0, 130.0, 20.0, 8.0, 10.0,
                          PANEL, kit.section_spar, 0.9, "dorsal_block"))
    parts.append(spar((0.0, -70.0, 139.5), (0.0, 70.0, 139.5),
                      (2.6, 2.4, 2.4), (2.6, 2.4, 2.4), ACCENT,
                      name="dorsal_strip"))

    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(sm.block(side * 46.0, 81.0, 668.0, 760.0, 44.0,
                              13.0, 13.0, HULL, deck_section, 1.2,
                              "pad_large_fore_" + tag))
        parts.append(sm.block(side * 50.0, 77.0, -760.0, -668.0, 44.0,
                              13.0, 13.0, HULL, deck_section, 1.2,
                              "pad_large_aft_" + tag))
    return parts


def deck_half(y):
    return _ring_value(DECK_RINGS, y, 2)


def cathedral_module():
    parts = []
    parts.append(sm.block(0.0, 112.0, 420.0, 530.0, 46.0, 12.0, 14.0,
                          PANEL, kit.section_spar, 1.0, "cathedral_mouth"))
    parts.append(sm.block(0.0, 124.0, 432.0, 542.0, 52.0, 6.0, 7.0,
                          LIGHT, kit.section_spar, 0.8, "cathedral_brow"))
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(sm.block(side * 50.0, 110.0, 442.0, 528.0, 5.0,
                              16.0, 16.0, LIGHT, kit.section_spar, 0.7,
                              "cathedral_jamb_" + tag))
        parts.append(spar((side * 61.0, -350.0, 112.0),
                          (side * 61.0, 320.0, 112.0),
                          (6.0, 8.0, 8.0), (6.0, 8.0, 8.0), LIGHT,
                          name="cathedral_rail_" + tag))
        parts.append(spar((side * 68.5, -320.0, 112.0),
                          (side * 68.5, 290.0, 112.0),
                          (2.4, 2.8, 2.8), (2.4, 2.8, 2.8), ACCENT,
                          name="cathedral_seam_" + tag))
    parts.append(spar((-33.0, 531.5, 113.0), (33.0, 531.5, 113.0),
                      (3.1, 2.8, 2.8), (3.1, 2.8, 2.8), ACCENT,
                      name="cathedral_bar_0"))
    parts.append(spar((-24.0, 531.5, 103.5), (24.0, 531.5, 103.5),
                      (2.8, 2.6, 2.6), (2.8, 2.6, 2.6), ACCENT,
                      name="cathedral_bar_1"))
    return parts


def island_module():
    parts = []
    parts.append(sm.block(70.0, 119.0, 90.0, 250.0, 26.0, 11.0, 11.0,
                          HULL, kit.section_spar, 1.2, "island_fore_base"))
    parts.append(sm.block(74.0, 130.0, 118.0, 222.0, 17.0, 9.0, 9.0,
                          LIGHT, kit.section_spar, 0.9,
                          "island_fore_tier2"))
    parts.append(sm.block(77.0, 138.5, 150.0, 202.0, 10.0, 6.5, 6.5,
                          PANEL, kit.section_spar, 0.7,
                          "island_fore_tier3"))
    parts.append(spar((62.0, 221.5, 130.0), (86.0, 221.5, 130.0),
                      (2.6, 3.2, 3.2), (2.6, 3.2, 3.2), ACCENT,
                      name="island_fore_visor"))
    parts.append(spar((91.5, 128.0, 128.0), (91.5, 212.0, 128.0),
                      (2.2, 2.6, 2.6), (2.2, 2.6, 2.6), ACCENT,
                      name="island_fore_strip"))
    parts.append(loft_y([
        (210.0, 77.0, 1.5, 143.0, 133.0),
        (195.0, 77.0, 2.4, 151.0, 136.0),
        (160.0, 77.0, 2.6, 153.0, 136.0),
        (135.0, 77.0, 1.8, 146.0, 133.0),
    ], LIGHT, kit.section_spar, 0.0, "island_fore_blade"))

    parts.append(sm.block(-66.0, 113.0, -470.0, -310.0, 27.0, 11.0, 11.0,
                          HULL, kit.section_spar, 1.2, "island_aft_base"))
    parts.append(sm.block(-70.0, 125.0, -442.0, -338.0, 18.0, 8.0, 8.0,
                          PANEL, kit.section_spar, 0.9,
                          "island_aft_tier2"))
    parts.append(sm.block(-72.0, 131.0, -418.0, -362.0, 11.0, 6.5, 6.5,
                          LIGHT, kit.section_spar, 0.7,
                          "island_aft_tier3"))
    parts.append(spar((-82.0, -337.5, 124.5), (-58.0, -337.5, 124.5),
                      (2.6, 3.0, 3.0), (2.6, 3.0, 3.0), ACCENT,
                      name="island_aft_visor"))
    parts.append(spar((-88.5, -425.0, 123.0), (-88.5, -355.0, 123.0),
                      (2.2, 2.6, 2.6), (2.2, 2.6, 2.6), ACCENT,
                      name="island_aft_strip"))
    parts.append(loft_y([
        (-348.0, -72.0, 1.4, 135.0, 126.0),
        (-360.0, -72.0, 2.2, 141.0, 128.0),
        (-392.0, -72.0, 2.4, 142.0, 127.0),
        (-426.0, -72.0, 1.5, 136.0, 125.0),
    ], LIGHT, kit.section_spar, 0.0, "island_aft_blade"))
    return parts


def hangar_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 136.0, 16.0, -430.0, 300.0, 20.0,
                              38.0, 30.0, HULL, kit.section_spar, 1.2,
                              "hangar_body_" + tag))
        parts.append(sm.block(side * 155.5, 14.0, -408.0, 283.0, 4.5,
                              26.0, 26.0, PANEL, kit.section_spar, 0.0,
                              "hangar_mouth_" + tag))
        parts.append(sm.block(side * 155.0, 37.0, -416.0, 290.0, 7.5,
                              8.0, 8.0, LIGHT, kit.section_spar, 0.0,
                              "hangar_lip_top_" + tag))
        parts.append(sm.block(side * 155.0, -8.0, -416.0, 290.0, 7.5,
                              7.0, 7.0, LIGHT, kit.section_spar, 0.0,
                              "hangar_lip_bot_" + tag))
        for i, yc in enumerate(HANGAR_RIBS):
            parts.append(sm.block(side * 155.0, 16.0, yc - 8.0, yc + 8.0,
                                  9.0, 31.0, 29.0, LIGHT,
                                  kit.section_spar, 0.0,
                                  "hangar_rib_%s_%d" % (tag, i)))
        for bi, (y0, y1) in enumerate(HANGAR_BAYS):
            for ri, (zt, zb) in enumerate(HANGAR_STRIP_ROWS):
                parts.append(loft_y([
                    (y0, side * 159.75, 2.25, zt, zb),
                    (y1, side * 159.75, 2.25, zt, zb),
                ], ACCENT, kit.section_spar, 0.0,
                    "hangar_light_%s_%d_%d" % (tag, bi, ri)))
    return parts


def wing_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        rings = [(y, side * cx, hw, zt, zb)
                 for y, cx, hw, zt, zb in WING_RINGS]
        parts.append(loft_y(rings, HULL, deck_section, 1.4,
                            "wing_main_" + tag))

        strake_ys = (340.0, 260.0, 120.0, -60.0, -250.0, -450.0, -560.0)
        strake = []
        for y in strake_ys:
            strake.append((y, side * wing_cx(y), 7.0,
                           wing_top(y) + 3.5, wing_top(y) - 8.0))
        parts.append(loft_y(strake, LIGHT, kit.section_spar, 0.0,
                            "wing_strake_" + tag))

        pod_rings = [(y, side * cx, hw, zt, zb)
                     for y, cx, hw, zt, zb in WING_POD_RINGS]
        parts.append(loft_y(pod_rings, HULL, kit.section8, 1.2,
                            "wing_pod_" + tag))
        parts.append(sm.block(side * 220.0, 50.0, -180.0, -90.0, 3.5,
                              12.0, 12.0, PANEL, kit.section_spar, 0.0,
                              "wing_pod_plate_" + tag))
        parts.append(spar((side * 224.0, -160.0, 50.0),
                          (side * 224.0, -115.0, 50.0),
                          (2.4, 3.4, 3.4), (2.4, 3.4, 3.4), ACCENT,
                          name="wing_pod_strip_" + tag))
        parts.append(sm.block(side * 197.0, 82.0, -170.0, -90.0, 15.0,
                              10.0, 12.0, LIGHT, kit.section_spar, 0.0,
                              "wing_pod_tier_" + tag))

        for i, (cx, cz, y0, y1, hw, top, bot) in enumerate(WING_ROOT_BOOMS):
            parts.append(sm.block(side * cx, cz, y0, y1, hw, top, bot,
                                  HULL, kit.section_spar, 1.0,
                                  "wing_boom_%s_%d" % (tag, i)))

        parts.append(sm.block(side * 194.0, 64.0, 178.0, 244.0, 25.0,
                              12.0, 14.0, HULL, deck_section, 0.9,
                              "wing_pad_" + tag))
    return parts


def radiator_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 194.0, 64.0, -580.0, -380.0, 27.0,
                              14.0, 14.0, HULL, kit.section_spar, 1.0,
                              "rad_root_" + tag))
        for i, (zc, mat) in enumerate(RAD_VANES):
            parts.append(sm.block(side * 194.0, zc, -576.0, -384.0, 27.0,
                                  2.8, 2.8, mat, kit.section_spar, 0.0,
                                  "rad_vane_%s_%d" % (tag, i)))
        parts.append(sm.block(side * 172.0, 88.0, -578.0, -382.0, 4.5,
                              20.0, 20.0, LIGHT, kit.section_spar, 0.0,
                              "rad_spine_" + tag))
        parts.append(spar((side * 222.0, -500.0, 105.0),
                          (side * 222.0, -460.0, 105.0),
                          (2.2, 2.2, 2.2), (2.2, 2.2, 2.2), ACCENT,
                          name="rad_accent_" + tag))
    return parts


def engine_module():
    parts = []
    rings = [(y, cx, hw, zt, zb) for y, cx, hw, zt, zb in ENGINE_RINGS]
    parts.append(loft_y(rings, HULL, kit.section8, 1.5, "engine_block"))
    parts.append(sm.block(0.0, 56.0, -870.0, -770.0, 34.0, 8.0, 10.0,
                          LIGHT, kit.section_spar, 0.9, "reactor_cap"))
    parts.append(spar((-22.0, -790.0, 65.5), (22.0, -790.0, 65.5),
                      (2.8, 2.6, 2.6), (2.8, 2.6, 2.6), ACCENT,
                      name="reactor_strip"))
    for i, (x, z) in enumerate(NOZZLES):
        parts += nozzle_parts("nozzle_%d" % i, x, z)
    return parts


def ventral_pads_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 80.0, -30.0, -300.0, 20.0, 68.0,
                              20.0, 20.0, HULL, kit.section8, 1.4,
                              "ventral_pad_" + tag))
    return parts


def socket_surface(x, y, facing, cls):
    if facing > 0:
        if cls == "large":
            return LARGE_FORE_PAD_TOP if y > 0.0 else LARGE_AFT_PAD_TOP
        if abs(abs(x) - 194.0) < 1.0:
            return WING_PAD_TOP
        return gallery_top(y)
    if cls == "large":
        return VENTRAL_PAD_BOTTOM
    return hull_bottom(y)


def socket_module():
    parts = []
    for i, (name, x, y, facing, cls) in enumerate(SOCKETS):
        r_out, r_in, r_cap = SOCKET_SPEC[cls]
        zs = socket_surface(x, y, facing, cls)
        z0 = min(zs - facing * 4.5, zs + facing * 3.5)
        z1 = max(zs - facing * 4.5, zs + facing * 3.5)
        parts.append(ring_z(x, y, z0, z1, r_out, r_in, LIGHT, 8,
                            "socket_%d_ring" % i))
        c0 = min(zs - facing * 1.8, zs + facing * 1.6)
        c1 = max(zs - facing * 1.8, zs + facing * 1.6)
        parts.append(Part("socket_%d_cap" % i,
                          kit.disc(x, y, c0, c1, r_cap, 8), PANEL, 0.0))
    return parts


def all_modules():
    return [
        ("hull", hull_module()),
        ("prow", prow_module()),
        ("deck", deck_module()),
        ("cathedral", cathedral_module()),
        ("islands", island_module()),
        ("hangars", hangar_module()),
        ("wings", wing_module()),
        ("radiators", radiator_module()),
        ("engines", engine_module()),
        ("ventral", ventral_pads_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Carrier" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in CARRIER_PALETTE.items()}



