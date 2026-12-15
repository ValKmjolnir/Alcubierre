"""Supercarrier module vocabulary: 6000 m bastion flight-deck supercarrier.

Design statement -- colossal, layered, deliberate.  A wide faceted flight deck
carries two stacked cathedral hangar tiers and low twin stepped fortress
islands, both flanks carry oversized outboard wing pods on heavy root booms,
and a comb of giant radiator banks rises over the aft wings above an
eight-bell stern cluster, so the silhouette reads as a broad armoured
supercarrier rather than a scaled escort or a long spear.  Functional story:
fourteen empty weapon sockets ride raised deck pads (two capital up fore/aft
centre, four large up on gallery bastions, two large down on ventral
sponsons, six small up on the gallery roof and wing pads); the front hangar
brow and both flank hangar bands open into recessed dark mouths with bright
lips, ribs and orange light bars; the wing pods house outboard bays and the
radiator banks shed drive heat.  Forbidden: plain cuboids, smooth cylinders
or rings, vertical towers, masts or spikes on the spine, modelled weapon
barrels, detached floating blocks.  Visual events: twin orange deck seam
lines and cross seams on the gallery, the orange-browed front hangar mouth,
the recessed flank hangar light strips, the orange seams on the fortress
islands, the radiator accent strips and the eight orange-rimmed octagonal
stern bells.

Authored in Blender's frame -- bow along +Y, up along +Z (metres).  Every
section is one of kit's 8-point profiles (section8 / section_spar / the
eight-point deck section below); circular rings, discs and bells use 8
segments.  Add-on blocks sink into their parent or stand proud, so no two
visible faces share a plane.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

SUPERCARRIER_PALETTE = {
    HULL: ((0.12, 0.22, 0.46), 0.62),
    PANEL: ((0.06, 0.09, 0.15), 0.75),
    LIGHT: ((0.36, 0.48, 0.66), 0.55),
    ACCENT: ((1.00, 0.52, 0.20), 0.35),
}

# Main core hull: (y, cx, half_w, z_top, z_bot), bow +Y, stern -Y.
HULL_RINGS = [
    (2940.0, 0.0, 20.0, 34.0, -18.0),
    (2860.0, 0.0, 48.0, 50.0, -32.0),
    (2700.0, 0.0, 72.0, 66.0, -44.0),
    (2450.0, 0.0, 132.0, 84.0, -62.0),
    (2100.0, 0.0, 184.0, 100.0, -80.0),
    (1600.0, 0.0, 214.0, 118.0, -96.0),
    (800.0, 0.0, 228.0, 128.0, -108.0),
    (-200.0, 0.0, 234.0, 130.0, -112.0),
    (-1200.0, 0.0, 228.0, 126.0, -108.0),
    (-1900.0, 0.0, 212.0, 114.0, -98.0),
    (-2350.0, 0.0, 190.0, 98.0, -86.0),
    (-2540.0, 0.0, 164.0, 84.0, -74.0),
]

# Wide armoured flight deck: (y, cx, half_w, z_top, z_bot).
DECK_RINGS = [
    (2880.0, 0.0, 50.0, 150.0, 100.0),
    (2760.0, 0.0, 120.0, 178.0, 86.0),
    (2500.0, 0.0, 200.0, 200.0, 70.0),
    (2100.0, 0.0, 255.0, 212.0, 58.0),
    (1500.0, 0.0, 278.0, 220.0, 50.0),
    (600.0, 0.0, 288.0, 224.0, 48.0),
    (-400.0, 0.0, 288.0, 224.0, 48.0),
    (-1300.0, 0.0, 276.0, 220.0, 52.0),
    (-1950.0, 0.0, 238.0, 210.0, 62.0),
    (-2250.0, 0.0, 172.0, 190.0, 80.0),
]

# Second armour gallery tier: (y, cx, half_w, z_top, z_bot).
GALLERY_RINGS = [
    (2450.0, 0.0, 78.0, 246.0, 172.0),
    (2200.0, 0.0, 150.0, 262.0, 158.0),
    (1700.0, 0.0, 180.0, 272.0, 152.0),
    (800.0, 0.0, 188.0, 278.0, 150.0),
    (-500.0, 0.0, 188.0, 278.0, 150.0),
    (-1400.0, 0.0, 176.0, 270.0, 156.0),
    (-1850.0, 0.0, 142.0, 256.0, 168.0),
    (-2000.0, 0.0, 88.0, 238.0, 184.0),
]

# Central cathedral hangar tier: (y, cx, half_w, z_top, z_bot).
CATHRAL_RINGS = [
    (2000.0, 0.0, 44.0, 272.0, 180.0),
    (1750.0, 0.0, 90.0, 296.0, 200.0),
    (1200.0, 0.0, 104.0, 314.0, 205.0),
    (400.0, 0.0, 108.0, 322.0, 205.0),
    (-400.0, 0.0, 108.0, 322.0, 205.0),
    (-1000.0, 0.0, 100.0, 310.0, 200.0),
    (-1500.0, 0.0, 78.0, 292.0, 195.0),
    (-1700.0, 0.0, 40.0, 272.0, 190.0),
]

# Ventral keel blade: (y, cx, half_w, z_top, z_bot).
KEEL_RINGS = [
    (1400.0, 0.0, 22.0, -68.0, -112.0),
    (800.0, 0.0, 32.0, -82.0, -136.0),
    (0.0, 0.0, 38.0, -92.0, -150.0),
    (-800.0, 0.0, 36.0, -90.0, -148.0),
    (-1600.0, 0.0, 28.0, -82.0, -134.0),
    (-2100.0, 0.0, 18.0, -68.0, -116.0),
]

# Oversized outboard wing pod per side: (y, cx_abs, half_w, z_top, z_bot).
WING_RINGS = [
    (1150.0, 350.0, 50.0, 114.0, 44.0),
    (850.0, 372.0, 66.0, 128.0, 34.0),
    (150.0, 394.0, 74.0, 132.0, 30.0),
    (-600.0, 396.0, 74.0, 130.0, 30.0),
    (-1250.0, 396.0, 66.0, 126.0, 34.0),
    (-1780.0, 386.0, 44.0, 110.0, 46.0),
]

# Outboard hangar pod riding the wing: (y, cx_abs, half_w, z_top, z_bot).
WING_POD_RINGS = [
    (300.0, 384.0, 36.0, 170.0, 34.0),
    (140.0, 396.0, 58.0, 200.0, 12.0),
    (-160.0, 402.0, 64.0, 210.0, 4.0),
    (-450.0, 400.0, 64.0, 206.0, 8.0),
    (-650.0, 396.0, 48.0, 180.0, 26.0),
]

# Stern engine block: (y, cx, half_w, z_top, z_bot).
ENGINE_RINGS = [
    (-2480.0, 0.0, 180.0, 88.0, -84.0),
    (-2560.0, 0.0, 206.0, 100.0, -96.0),
    (-2720.0, 0.0, 210.0, 98.0, -96.0),
    (-2800.0, 0.0, 188.0, 86.0, -84.0),
]

WING_ROOT_BOOMS = (
    (300.0, 82.0, 560.0, 820.0, 55.0, 50.0, 55.0),
    (305.0, 86.0, 100.0, 360.0, 55.0, 56.0, 58.0),
    (303.0, 86.0, -360.0, -100.0, 55.0, 56.0, 58.0),
    (308.0, 82.0, -960.0, -700.0, 55.0, 50.0, 55.0),
)

HANGAR_RIBS = (620.0, 260.0, -100.0, -460.0, -820.0)
HANGAR_BAYS = ((800.0, 648.0), (592.0, 288.0), (232.0, -72.0),
               (-128.0, -432.0), (-488.0, -792.0), (-852.0, -1080.0))
HANGAR_STRIP_ROWS = (6.0, -30.0)

RAD_VANES = ((160.0, LIGHT), (190.0, PANEL), (220.0, LIGHT),
             (250.0, PANEL))

# Eight octagonal stern bells: (x, z) in Blender frame.
NOZZLES = ((-150.0, 48.0), (-50.0, 48.0), (50.0, 48.0), (150.0, 48.0),
           (-150.0, -48.0), (-50.0, -48.0), (50.0, -48.0), (150.0, -48.0))

NOZZLE_Y_ATTACH = -2730.0
NOZZLE_Y_LIP = -2976.0
NOZZLE_R_THROAT = 31.0
NOZZLE_R_LIP = 44.0

SOCKET_SPEC = {
    "capital": (110.0, 82.0, 74.0),
    "large": (86.0, 61.0, 54.0),
    "small": (54.0, 37.0, 32.0),
}

CAPITAL_FORE_TOP = 220.0
CAPITAL_AFT_TOP = 220.0
LARGE_PAD_TOP = 292.0
VENTRAL_PAD_BOTTOM = -152.0
WING_PAD_TOP = 142.0

# Empty weapon sockets.  (name, x, y, facing, size).
SOCKETS = [
    ("capital_fore", 0.0, 2580.0, 1, "capital"),
    ("capital_aft", 0.0, -2120.0, 1, "capital"),
    ("large_fore_port", -158.0, 2010.0, 1, "large"),
    ("large_fore_star", 158.0, 2010.0, 1, "large"),
    ("large_aft_port", -158.0, -1620.0, 1, "large"),
    ("large_aft_star", 158.0, -1620.0, 1, "large"),
    ("large_ventral_port", -165.0, -400.0, -1, "large"),
    ("large_ventral_star", 165.0, -400.0, -1, "large"),
    ("small_fore_port", -58.0, 2230.0, 1, "small"),
    ("small_fore_star", 58.0, 2230.0, 1, "small"),
    ("small_wing_fore_port", -362.0, 910.0, 1, "small"),
    ("small_wing_fore_star", 362.0, 910.0, 1, "small"),
    ("small_aft_port", -60.0, -1830.0, 1, "small"),
    ("small_aft_star", 60.0, -1830.0, 1, "small"),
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


def _ring_value(rings, y, index):
    for i in range(len(rings) - 1):
        y0, y1 = rings[i][0], rings[i + 1][0]
        if y0 >= y >= y1:
            t = (y0 - y) / (y0 - y1)
            return rings[i][index] + (rings[i + 1][index] - rings[i][index]) * t
    raise ValueError("y %.2f outside ring span" % y)


def deck_top(y):
    return _ring_value(DECK_RINGS, y, 3)


def deck_half(y):
    return _ring_value(DECK_RINGS, y, 2)


def gallery_top(y):
    return _ring_value(GALLERY_RINGS, y, 3)


def gallery_half(y):
    return _ring_value(GALLERY_RINGS, y, 2)


def socket_surface(x, y, facing, cls):
    if facing > 0:
        if cls == "capital":
            return CAPITAL_FORE_TOP if y > 0.0 else CAPITAL_AFT_TOP
        if cls == "large":
            return LARGE_PAD_TOP
        if abs(abs(x) - 362.0) < 1.0:
            return WING_PAD_TOP
        return gallery_top(y)
    return VENTRAL_PAD_BOTTOM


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
    wall_t, wall_l = 5.0, 5.0
    y_attach, y_lip = NOZZLE_Y_ATTACH, NOZZLE_Y_LIP
    r_throat, r_lip = NOZZLE_R_THROAT, NOZZLE_R_LIP
    parts.append(nozzle_shell(x, z, y_attach, y_lip, r_throat, r_lip,
                              wall_t, wall_l, 8, tag + "_shell"))
    y_plug = y_lip + 14.0
    t = (y_plug - y_attach) / (y_lip - y_attach)
    r_tunnel = ((r_throat - wall_t)
                + ((r_lip - wall_l) - (r_throat - wall_t)) * t)
    r_plug = r_tunnel + 0.4
    parts.append(Part(tag + "_plug",
                      kit.bell(x, z, y_attach + 4.0, y_plug,
                               r_plug, r_plug, 8), PANEL, 0.0))
    parts.append(Part(tag + "_core",
                      kit.bell(x, z, y_plug - 6.0, y_plug + 4.0,
                               17.0, 17.0, 8), LIGHT, 0.0))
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
    parts.append(loft_y(HULL_RINGS, HULL, kit.section8, 3.0, "hull_core"))
    parts.append(loft_y(KEEL_RINGS, PANEL, kit.section_spar, 2.0,
                        "keel_blade"))
    parts.append(loft_y(DECK_RINGS, HULL, deck_section, 3.0, "deck_flight"))
    parts.append(loft_y(GALLERY_RINGS, HULL, deck_section, 2.6,
                        "deck_gallery"))
    parts.append(loft_y(CATHRAL_RINGS, HULL, deck_section, 2.6,
                        "deck_cathedral"))
    return parts


def prow_module():
    parts = []
    parts.append(loft_y([
        (2760.0, 0.0, 40.0, 190.0, 150.0),
        (2900.0, 0.0, 22.0, 166.0, 128.0),
        (2990.0, 0.0, 8.0, 142.0, 114.0),
    ], LIGHT, deck_section, 1.5, "prow_blade"))
    for side, tag in ((-1.0, "l"), (1.0, "r")):
        parts.append(spar((side * 108.0, 2540.0, 200.0),
                          (side * 42.0, 2850.0, 163.0),
                          (6.0, 8.0, 8.0), (4.0, 6.0, 6.0), LIGHT,
                          name="prow_rail_" + tag))
        parts.append(spar((side * 46.0, 2800.0, 190.0),
                          (side * 12.0, 3000.0, 142.0),
                          (3.0, 3.0, 3.0), (1.4, 1.4, 1.4), LIGHT,
                          name="antenna_bow_" + tag))
    parts.append(spar((-22.0, 2942.0, 140.0), (22.0, 2942.0, 140.0),
                      (3.0, 4.0, 4.0), (3.0, 4.0, 4.0), ACCENT,
                      name="prow_bar"))
    return parts


def deck_module():
    parts = []
    stations = (2680.0, 2400.0, 2000.0, 1500.0, 800.0, 0.0,
                -800.0, -1500.0, -2050.0)
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        rings = []
        for y in stations:
            cx = side * (0.82 * deck_half(y) - 20.0)
            zt = deck_top(y) + 6.0
            zb = deck_top(y) - 12.0
            rings.append((y, cx, 17.0, zt, zb))
        parts.append(loft_y(rings, LIGHT, deck_section, 1.2,
                            "deck_strake_" + tag))

        seam_ys = (2300.0, 1900.0, 1400.0, 800.0, 200.0, -300.0,
                   -800.0, -1250.0, -1700.0, -1940.0)
        seam = []
        for y in seam_ys:
            cx = side * (0.80 * gallery_half(y))
            zt = gallery_top(y) + 3.0
            zb = gallery_top(y) - 4.0
            seam.append((y, cx, 5.0, zt, zb))
        parts.append(loft_y(seam, ACCENT, kit.section_spar, 0.0,
                            "deck_seam_" + tag))

    for y, tag in ((1450.0, "fore"), (-1300.0, "aft")):
        half_x = 0.78 * gallery_half(y)
        z = gallery_top(y) + 1.0
        parts.append(spar((-half_x, y, z), (half_x, y, z),
                          (5.0, 4.0, 4.0), (5.0, 4.0, 4.0), ACCENT,
                          name="deck_seam_cross_" + tag))

    parts.append(sm.block(0.0, 328.0, -280.0, 280.0, 34.0, 12.0, 18.0,
                          PANEL, kit.section_spar, 1.5, "dorsal_block"))
    parts.append(spar((0.0, -140.0, 338.0), (0.0, 140.0, 338.0),
                      (4.0, 5.0, 5.0), (4.0, 5.0, 5.0), ACCENT,
                      name="dorsal_strip"))

    parts.append(sm.block(0.0, 196.0, 2455.0, 2695.0, 128.0, 24.0, 26.0,
                          HULL, deck_section, 2.2, "pad_capital_fore"))
    parts.append(sm.block(0.0, 198.0, -2235.0, -2005.0, 118.0, 22.0, 28.0,
                          HULL, deck_section, 2.2, "pad_capital_aft"))
    for side, tag in ((-1.0, "port"), (1.0, "star")):
        parts.append(sm.block(side * 158.0, 247.0, 1915.0, 2105.0, 98.0,
                              45.0, 45.0, HULL, deck_section, 2.2,
                              "pad_large_fore_" + tag))
        parts.append(sm.block(side * 158.0, 247.0, -1715.0, -1525.0, 98.0,
                              45.0, 45.0, HULL, deck_section, 2.2,
                              "pad_large_aft_" + tag))
    return parts


def cathedral_module():
    parts = []
    parts.append(sm.block(0.0, 292.0, 1950.0, 2120.0, 108.0, 24.0, 30.0,
                          PANEL, kit.section_spar, 1.8, "hangar_mouth_fore"))
    parts.append(sm.block(0.0, 320.0, 1965.0, 2145.0, 120.0, 10.0, 16.0,
                          LIGHT, kit.section_spar, 1.4, "hangar_brow_fore"))
    for side, tag in ((-1.0, "l"), (1.0, "r")):
        parts.append(sm.block(side * 112.0, 282.0, 1972.0, 2138.0, 10.0,
                              32.0, 32.0, LIGHT, kit.section_spar, 1.2,
                              "hangar_jamb_" + tag))
        parts.append(spar((side * 106.0, -1150.0, 270.0),
                          (side * 106.0, 1300.0, 270.0),
                          (14.0, 46.0, 48.0), (14.0, 46.0, 48.0), LIGHT,
                          bevel=1.5, name="cathedral_rail_" + tag))
        parts.append(spar((side * 122.0, -1100.0, 270.0),
                          (side * 122.0, 1250.0, 270.0),
                          (2.8, 4.0, 4.0), (2.8, 4.0, 4.0), ACCENT,
                          name="cathedral_seam_" + tag))
    for i, z in enumerate((300.0, 276.0)):
        parts.append(spar((-88.0, 2126.0, z), (88.0, 2126.0, z),
                          (4.5, 10.0, 10.0), (4.5, 10.0, 10.0), ACCENT,
                          name="hangar_bar_fore_%d" % i))
    return parts


def island_module():
    parts = []
    parts.append(sm.block(118.0, 320.0, -40.0, 420.0, 68.0, 34.0, 50.0,
                          HULL, kit.section_spar, 2.2, "island_f_base"))
    parts.append(sm.block(122.0, 372.0, 40.0, 330.0, 46.0, 20.0, 28.0,
                          LIGHT, kit.section_spar, 1.8, "island_f_tier2"))
    parts.append(sm.block(122.0, 398.0, 110.0, 260.0, 27.0, 12.0, 18.0,
                          PANEL, kit.section_spar, 1.4, "island_f_tier3"))
    parts.append(spar((90.0, 334.0, 376.0), (154.0, 334.0, 376.0),
                      (5.0, 5.0, 5.0), (5.0, 5.0, 5.0), ACCENT,
                      name="island_f_visor"))
    parts.append(spar((170.0, 60.0, 366.0), (170.0, 310.0, 366.0),
                      (3.0, 4.5, 4.5), (3.0, 4.5, 4.5), ACCENT,
                      name="island_f_strip"))
    parts.append(loft_y([
        (280.0, 122.0, 2.5, 420.0, 404.0),
        (200.0, 122.0, 3.8, 432.0, 404.0),
        (110.0, 122.0, 3.0, 428.0, 406.0),
        (55.0, 122.0, 2.0, 418.0, 406.0),
    ], LIGHT, kit.section_spar, 0.4, "island_f_blade"))

    parts.append(sm.block(-112.0, 306.0, -920.0, -430.0, 60.0, 30.0, 46.0,
                          HULL, kit.section_spar, 2.2, "island_a_base"))
    parts.append(sm.block(-115.0, 352.0, -840.0, -490.0, 40.0, 18.0, 26.0,
                          PANEL, kit.section_spar, 1.8, "island_a_tier2"))
    parts.append(sm.block(-115.0, 376.0, -760.0, -540.0, 22.0, 10.0, 16.0,
                          LIGHT, kit.section_spar, 1.4, "island_a_tier3"))
    parts.append(spar((-146.0, -486.0, 358.0), (-84.0, -486.0, 358.0),
                      (5.0, 5.0, 5.0), (5.0, 5.0, 5.0), ACCENT,
                      name="island_a_visor"))
    parts.append(spar((-157.0, -800.0, 350.0), (-157.0, -530.0, 350.0),
                      (3.0, 4.5, 4.5), (3.0, 4.5, 4.5), ACCENT,
                      name="island_a_strip"))
    parts.append(loft_y([
        (-600.0, -115.0, 2.5, 404.0, 380.0),
        (-640.0, -115.0, 3.5, 410.0, 378.0),
        (-700.0, -115.0, 2.8, 406.0, 380.0),
        (-750.0, -115.0, 2.0, 398.0, 380.0),
    ], LIGHT, kit.section_spar, 0.4, "island_a_blade"))
    return parts


def hangar_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 234.0, -18.0, -1200.0, 900.0, 44.0,
                              58.0, 54.0, HULL, kit.section_spar, 2.4,
                              "hangar_body_" + tag))
        parts.append(sm.block(side * 270.0, -18.0, -1130.0, 830.0, 12.0,
                              44.0, 40.0, PANEL, kit.section_spar, 0.0,
                              "hangar_mouth_" + tag))
        parts.append(sm.block(side * 276.0, 36.0, -1140.0, 840.0, 16.0,
                              10.0, 14.0, LIGHT, kit.section_spar, 0.0,
                              "hangar_lip_top_" + tag))
        parts.append(sm.block(side * 276.0, -58.0, -1140.0, 840.0, 16.0,
                              14.0, 10.0, LIGHT, kit.section_spar, 0.0,
                              "hangar_lip_bot_" + tag))
        for i, yc in enumerate(HANGAR_RIBS):
            parts.append(sm.block(side * 272.0, -18.0, yc - 22.0,
                                  yc + 22.0, 12.0, 60.0, 60.0, LIGHT,
                                  kit.section_spar, 0.0,
                                  "hangar_rib_%s_%d" % (tag, i)))
        for bi, (y0, y1) in enumerate(HANGAR_BAYS):
            for ri, zc in enumerate(HANGAR_STRIP_ROWS):
                parts.append(spar((side * 281.0, y0, zc),
                                  (side * 281.0, y1, zc),
                                  (4.0, 4.5, 4.5), (4.0, 4.5, 4.5), ACCENT,
                                  name="hangar_light_%s_%d_%d" % (tag, bi, ri)))
    return parts


def wing_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        rings = [(y, side * cx, hw, zt, zb)
                 for y, cx, hw, zt, zb in WING_RINGS]
        parts.append(loft_y(rings, HULL, deck_section, 2.4, "wing_main_" + tag))

        parts.append(loft_y([
            (1050.0, side * 358.0, 12.0, 124.0, 102.0),
            (800.0, side * 372.0, 14.0, 137.0, 114.0),
            (150.0, side * 394.0, 15.0, 141.0, 117.0),
            (-600.0, side * 398.0, 15.0, 139.0, 115.0),
            (-1200.0, side * 398.0, 13.0, 135.0, 113.0),
            (-1650.0, side * 386.0, 11.0, 123.0, 103.0),
        ], LIGHT, kit.section_spar, 0.0, "wing_strake_" + tag))

        pod_rings = [(y, side * cx, hw, zt, zb)
                     for y, cx, hw, zt, zb in WING_POD_RINGS]
        parts.append(loft_y(pod_rings, HULL, kit.section8, 2.0,
                            "wing_pod_" + tag))
        parts.append(sm.block(side * 458.0, 105.0, -430.0, -170.0, 12.0,
                              56.0, 56.0, PANEL, kit.section_spar, 0.0,
                              "wing_pod_plate_" + tag))
        parts.append(spar((side * 472.0, -390.0, 105.0),
                          (side * 472.0, -210.0, 105.0),
                          (3.0, 5.0, 5.0), (3.0, 5.0, 5.0), ACCENT,
                          name="wing_pod_strip_" + tag))
        parts.append(sm.block(side * 398.0, 212.0, -420.0, -180.0, 40.0,
                              12.0, 20.0, LIGHT, kit.section_spar, 1.4,
                              "wing_pod_tier_" + tag))

        for i, (cx, cz, y0, y1, hw, top, bot) in enumerate(WING_ROOT_BOOMS):
            parts.append(sm.block(side * cx, cz, y0, y1, hw, top, bot,
                                  HULL, kit.section_spar, 2.0,
                                  "wing_boom_%s_%d" % (tag, i)))

        parts.append(sm.block(side * 362.0, 126.0, 825.0, 1005.0, 62.0,
                              16.0, 24.0, HULL, deck_section, 1.4,
                              "wing_pad_fore_" + tag))
    return parts


def radiator_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 386.0, 138.0, -1050.0, -1730.0, 52.0,
                              16.0, 22.0, HULL, kit.section_spar, 1.6,
                              "rad_root_" + tag))
        for i, (zc, mat) in enumerate(RAD_VANES):
            parts.append(sm.block(side * 386.0, zc, -1080.0, -1720.0, 52.0,
                                  8.0, 8.0, mat, kit.section_spar, 1.2,
                                  "rad_vane_%s_%d" % (tag, i)))
        for j, (y0, y1) in enumerate(((-1095.0, -1065.0),
                                      (-1735.0, -1705.0))):
            parts.append(sm.block(side * 386.0, 193.0, y0, y1, 12.0,
                                  72.0, 85.0, LIGHT, kit.section_spar, 0.0,
                                  "rad_post_%s_%d" % (tag, j)))
        parts.append(sm.block(side * 386.0, 260.0, -1085.0, -1715.0, 8.0,
                              6.0, 10.0, LIGHT, kit.section_spar, 0.0,
                              "rad_bar_" + tag))
        parts.append(spar((side * 386.0, -1490.0, 268.0),
                          (side * 386.0, -1270.0, 268.0),
                          (4.0, 4.0, 4.0), (4.0, 4.0, 4.0), ACCENT,
                          name="rad_accent_" + tag))
    return parts


def engine_module():
    parts = []
    rings = [(y, cx, hw, zt, zb) for y, cx, hw, zt, zb in ENGINE_RINGS]
    parts.append(loft_y(rings, HULL, kit.section8, 2.8, "engine_block"))
    parts.append(sm.block(0.0, 108.0, -2680.0, -2540.0, 62.0, 16.0, 26.0,
                          LIGHT, kit.section_spar, 1.8, "reactor_cap"))
    parts.append(spar((-40.0, -2640.0, 122.0), (40.0, -2640.0, 122.0),
                      (4.0, 4.0, 4.0), (4.0, 4.0, 4.0), ACCENT,
                      name="reactor_strip"))
    for i, (x, z) in enumerate(NOZZLES):
        parts += nozzle_parts("nozzle_%d" % i, x, z)
    return parts


def ventral_pads_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 165.0, -112.0, -680.0, -120.0, 104.0,
                              26.0, 40.0, HULL, kit.section8, 2.0,
                              "ventral_pad_" + tag))
    return parts


def socket_module():
    parts = []
    for i, (name, x, y, facing, cls) in enumerate(SOCKETS):
        r_out, r_in, r_cap = SOCKET_SPEC[cls]
        zs = socket_surface(x, y, facing, cls)
        z0 = min(zs - facing * 8.0, zs + facing * 8.0)
        z1 = max(zs - facing * 8.0, zs + facing * 8.0)
        parts.append(ring_z(x, y, z0, z1, r_out, r_in, LIGHT, 8,
                            "socket_%d_ring" % i))
        c0 = min(zs - facing * 2.0, zs + facing * 5.0)
        c1 = max(zs - facing * 2.0, zs + facing * 5.0)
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
    return {key: kit.material("Supercarrier" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in SUPERCARRIER_PALETTE.items()}
