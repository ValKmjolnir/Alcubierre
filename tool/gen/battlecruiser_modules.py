"""Faceted battlecruiser module vocabulary: 700 m dagger hull with swept wing pods.

Design statement -- heavy, crisp, predatory.  A long dagger hull carries a wide
thick forward gun deck, two swept-back outboard wing pods layered with light
armour plates, two stern radiator banks of alternating bright and dark vanes,
and a seven-bell octagonal engine cluster.  Functional story: the raised bow
crown carries the orange visor, the forward gun deck hosts the two capital
sockets and four flank sockets, the wing pods widen the beam with layered
armour and a thin swept sensor blade each, the stern radiator banks frame the
multi-tier exhaust cluster, and the stem carries the two ventral sockets.
Forbidden: plain cuboids, smooth tubes, any vertical command tower, vertical
spikes or masts on the spine.  Visual event: the orange bow visor, long deck
seam light strips, flank strips and restrained radiator edge accents against
steel-blue plates and dark panel recesses.

All cross-sections are eight-point lofts (kit section8 / section_spar plus the
eight-point deck and blade sections below).  Circular forms use eight segments
(eight-point collars, discs and bells).  Add-on blocks sink into their parent or
stand proud; the builder checks each pair of parts for coplanar overlap.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

SHIP_PALETTE = {
    HULL: ((0.12, 0.22, 0.46), 0.62),
    PANEL: ((0.06, 0.09, 0.15), 0.75),
    LIGHT: ((0.36, 0.48, 0.66), 0.55),
    ACCENT: ((1.00, 0.52, 0.20), 0.35),
}

# Main hull rings: (y, cx, half_w, z_top, z_bot).  Bow +Y, stern -Y (metres).
HULL_RINGS = [
    (348.0, 0.0, 1.5, 5.0, -2.0),
    (322.0, 0.0, 6.5, 11.0, -6.0),
    (282.0, 0.0, 13.0, 17.0, -11.0),
    (232.0, 0.0, 21.5, 24.0, -17.0),
    (172.0, 0.0, 31.0, 30.0, -23.0),
    (104.0, 0.0, 40.0, 35.0, -27.0),
    (28.0, 0.0, 46.0, 37.0, -29.0),
    (-52.0, 0.0, 49.0, 37.0, -30.0),
    (-128.0, 0.0, 49.5, 35.0, -30.0),
    (-200.0, 0.0, 47.0, 32.0, -28.0),
    (-262.0, 0.0, 42.0, 28.0, -25.0),
    (-302.0, 0.0, 34.0, 22.0, -20.0),
    (-326.0, 0.0, 24.0, 16.0, -15.0),
]

# Ventral keel blade.
KEEL_RINGS = [
    (170.0, 0.0, 2.0, -18.0, -25.0),
    (110.0, 0.0, 2.6, -25.0, -33.0),
    (40.0, 0.0, 3.6, -28.0, -40.0),
    (-40.0, 0.0, 5.5, -29.0, -42.0),
    (-130.0, 0.0, 5.5, -29.0, -41.0),
    (-220.0, 0.0, 4.5, -27.0, -37.0),
    (-290.0, 0.0, 3.5, -23.0, -31.0),
]

# Forward wide gun deck: flat-topped eight-point deck carrying the main sockets.
GUN_DECK_RINGS = [
    (270.0, 0.0, 6.0, 18.0, 10.0),
    (230.0, 0.0, 17.0, 31.0, 12.0),
    (180.0, 0.0, 27.0, 39.0, 14.0),
    (120.0, 0.0, 34.0, 45.0, 16.0),
    (50.0, 0.0, 38.0, 47.0, 16.0),
    (-10.0, 0.0, 36.0, 46.0, 18.0),
    (-45.0, 0.0, 29.0, 43.0, 20.0),
]

# Stepped aft deck (lower and narrower than the gun deck).
AFT_DECK_RINGS = [
    (-25.0, 0.0, 27.0, 42.5, 20.0),
    (-60.0, 0.0, 26.0, 41.5, 20.0),
    (-120.0, 0.0, 25.0, 40.0, 20.0),
    (-185.0, 0.0, 22.0, 36.5, 19.0),
    (-240.0, 0.0, 17.0, 32.0, 17.0),
    (-280.0, 0.0, 11.0, 27.0, 14.0),
]

# Raised armoured prow crown, forward of the gun deck.
BOW_CROWN_RINGS = [
    (342.0, 0.0, 1.4, 7.8, 1.0),
    (318.0, 0.0, 5.2, 12.8, 3.0),
    (282.0, 0.0, 10.4, 19.8, 6.0),
    (242.0, 0.0, 16.2, 27.4, 10.0),
    (212.0, 0.0, 19.6, 31.6, 12.0),
    (198.0, 0.0, 16.2, 31.4, 13.0),
]

BOW_CHANNEL_RINGS = [
    (326.0, 0.0, 2.0, 11.8, 9.0),
    (298.0, 0.0, 2.8, 17.0, 14.6),
    (278.0, 0.0, 3.2, 21.0, 18.4),
]

BOW_VISOR_RINGS = [
    (272.0, 0.0, 12.7, 22.3, 19.3),
    (252.0, 0.0, 15.6, 26.1, 23.1),
    (236.0, 0.0, 17.8, 28.9, 25.9),
]

CHEEK_RINGS = [
    (312.0, 9.2, 3.2, 12.2, 3.0),
    (275.0, 14.8, 3.6, 19.2, 6.0),
    (238.0, 19.5, 4.0, 25.6, 10.0),
]

CHEEK_STRIP_RINGS = [
    (298.0, 15.4, 0.9, 10.8, 8.0),
    (270.0, 20.0, 0.9, 13.0, 10.2),
    (242.0, 24.9, 0.9, 18.5, 15.7),
]

# Swept-back outboard wing pods (cx positive, mirrored on -X).
WING_MAIN_RINGS = [
    (78.0, 35.5, 7.0, 12.0, -4.0),
    (25.0, 43.5, 10.5, 15.0, -6.0),
    (-45.0, 51.5, 13.0, 16.0, -6.5),
    (-115.0, 57.5, 12.0, 15.0, -5.0),
    (-160.0, 57.5, 9.5, 13.5, -3.0),
    (-186.0, 54.5, 7.2, 10.5, -0.5),
]

WING_PLATE_RINGS = [
    (62.0, 39.0, 5.2, 14.2, 8.4),
    (18.0, 46.5, 7.8, 17.4, 9.8),
    (-50.0, 57.0, 9.5, 18.8, 10.2),
    (-118.0, 62.0, 8.0, 17.6, 9.4),
    (-160.0, 58.0, 4.8, 14.6, 7.0),
]

WING_STRIP_RINGS = [
    (30.0, 51.9, 0.9, 14.8, 11.8),
    (-45.0, 66.0, 0.9, 15.2, 12.2),
    (-115.0, 70.4, 0.9, 14.8, 11.8),
]

WING_SENSOR_RINGS = [
    (-64.0, 59.5, 0.9, 22.0, 10.0),
    (-94.0, 62.5, 0.9, 26.2, 11.0),
    (-126.0, 61.5, 0.8, 23.8, 10.0),
    (-150.0, 58.5, 0.7, 19.2, 9.0),
]

# Layered forward flank plates between the bow cheeks and the wing roots.
FLANK_PLATE_RINGS = [
    (225.0, 23.2, 2.2, 12.5, -1.0),
    (170.0, 31.9, 2.2, 13.5, -2.0),
    (120.0, 38.5, 2.2, 13.5, -3.5),
    (85.0, 42.1, 2.2, 13.0, -4.0),
]

FLANK_STRIP_RINGS = [
    (172.0, 34.6, 0.9, 8.0, 5.4),
    (120.0, 41.5, 0.9, 8.4, 5.8),
    (95.0, 44.3, 0.9, 8.4, 5.8),
]

# Stern radiator banks: five stacked horizontal vanes per side, alternating
# bright/dark, held by a root rail, an outer rail and front/back end rails.
RAD_LAYERS = [
    (20.0, LIGHT),
    (11.5, PANEL),
    (3.0, LIGHT),
    (-5.5, PANEL),
    (-14.0, LIGHT),
]

RAD_LAYER_RINGS = [
    (-212.0, 53.0, 13.5),
    (-250.0, 51.0, 15.5),
    (-290.0, 47.0, 18.0),
    (-318.0, 41.0, 15.0),
]

RAD_ROOT_RINGS = [
    (-204.0, 45.5, 3.0, 23.0, -17.0),
    (-260.0, 41.5, 3.0, 23.0, -17.0),
    (-316.5, 26.5, 3.0, 23.0, -17.0),
]

RAD_RAIL_RINGS = [
    (-211.2, 65.8, 1.6, 12.4, 1.2),
    (-250.0, 65.8, 1.6, 12.4, 1.2),
    (-290.0, 64.2, 1.6, 12.4, 1.2),
    (-315.5, 54.6, 1.8, 12.4, 1.2),
]

RAD_ACCENT_RINGS = [
    (-240.0, 67.8, 0.7, 7.8, 6.0),
    (-282.0, 66.5, 0.7, 7.8, 6.0),
]

# Rear engine cuff and the seven-bell octagonal nozzle cluster.
ENGINE_BLOCK_RINGS = [
    (-286.0, 0.0, 33.0, 25.0, -21.0),
    (-315.0, 0.0, 30.0, 21.5, -18.5),
    (-335.0, 0.0, 26.0, 17.0, -15.0),
    (-342.0, 0.0, 23.0, 14.0, -13.0),
]

# (tag, x, z, y_attach, y_lip, r_throat, r_lip).
NOZZLES = [
    ("nozzle_center", 0.0, 0.0, -330.0, -350.0, 6.6, 9.4),
    ("nozzle_port", -16.5, -2.0, -329.0, -348.5, 4.4, 6.2),
    ("nozzle_star", 16.5, -2.0, -329.0, -348.5, 4.4, 6.2),
    ("nozzle_up_port", -10.5, 10.0, -328.0, -346.5, 3.0, 4.2),
    ("nozzle_up_star", 10.5, 10.0, -328.0, -346.5, 3.0, 4.2),
    ("nozzle_low_port", -10.5, -11.0, -328.0, -346.5, 2.9, 4.0),
    ("nozzle_low_star", 10.5, -11.0, -328.0, -346.5, 2.9, 4.0),
]

# Orange deck seam light strips running along the gun deck shoulders.
DECK_SEAM_RINGS = [
    (172.0, 28.5, 1.0, 34.0, 31.6),
    (120.0, 34.55, 1.0, 38.0, 35.6),
    (60.0, 37.98, 1.0, 39.9, 37.5),
    (10.0, 37.22, 1.0, 40.3, 37.9),
    (-25.0, 33.55, 1.0, 39.8, 37.4),
]

SOCKET_SPEC = {
    "small": (6.0, 4.6, 4.2),
    "medium": (10.0, 7.6, 7.0),
    "large": (14.0, 10.6, 9.8),
}

# Empty weapon sockets: 0-1 large dorsal, 2-5 medium dorsal (4), 6-7 medium
# ventral (2), 8-11 small dorsal (4).  (name, x, y, facing, size).
SOCKETS = [
    ("large_fore", 0.0, 145.0, 1, "large"),
    ("large_mid", 0.0, 40.0, 1, "large"),
    ("med_port_fore", -18.0, 112.0, 1, "medium"),
    ("med_star_fore", 18.0, 112.0, 1, "medium"),
    ("med_port_mid", -22.0, 5.0, 1, "medium"),
    ("med_star_mid", 22.0, 5.0, 1, "medium"),
    ("med_port_ventral", -13.0, 70.0, -1, "medium"),
    ("med_star_ventral", 13.0, 70.0, -1, "medium"),
    ("small_port_fore", -12.0, 205.0, 1, "small"),
    ("small_star_fore", 12.0, 205.0, 1, "small"),
    ("small_port_aft", -14.0, -145.0, 1, "small"),
    ("small_star_aft", 14.0, -145.0, 1, "small"),
]


def deck_section(half_w, top, bottom):
    """Eight-point deck section: wide flat top, chamfered shoulders, tapered belly."""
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


def blade_section(half_w, top, bottom):
    """Eight-point blade section: tall vertical sides, chamfered crown and keel."""
    return [
        (half_w, -bottom * 0.55),
        (half_w, top * 0.72),
        (half_w * 0.72, top),
        (-half_w * 0.72, top),
        (-half_w, top * 0.72),
        (-half_w, -bottom * 0.55),
        (-half_w * 0.58, -bottom),
        (half_w * 0.58, -bottom),
    ]


def loft_y(rings, material, profile=kit.section8, bevel=0.5, name="body"):
    """Eight-point loft along Y.  Each ring is (y, cx, half_w, z_top, z_bot)."""
    sections = []
    for y, cx, hw, zt, zb in rings:
        cz = (zt + zb) * 0.5
        t = (zt - zb) * 0.5
        pts = [(cx + x, cz + z) for x, z in profile(hw, t, t)]
        sections.append((y, pts))
    return Part(name, kit.loft(sections), material, bevel)


def mirrored(rings, side):
    """Mirror a ring list across X; cx is stored positive in the tables."""
    return [(y, side * cx, hw, zt, zb) for y, cx, hw, zt, zb in rings]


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


def _ring_value(rings, y, index):
    """Linearly interpolate a ring field (3 = z_top, 4 = z_bot) at y."""
    for i in range(len(rings) - 1):
        y0, y1 = rings[i][0], rings[i + 1][0]
        if y0 >= y >= y1:
            t = (y0 - y) / (y0 - y1)
            return rings[i][index] + (rings[i + 1][index] - rings[i][index]) * t
    raise ValueError("y %.2f outside ring span" % y)


def socket_surface(y, facing):
    if facing > 0:
        rings = GUN_DECK_RINGS if y >= -20.0 else AFT_DECK_RINGS
        return _ring_value(rings, y, 3)
    return _ring_value(HULL_RINGS, y, 4)


def slab(cx, y0, y1, half_w, z_top, depth, material,
         profile=kit.section_spar, bevel=0.2, name="slab"):
    """Horizontal-topped add-on block with its top at z_top."""
    top = 1.0
    return sm.block(cx, z_top - top, y0, y1, half_w, top, depth,
                    material, profile=profile, bevel=bevel, name=name)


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


def nozzle_parts(tag, x, z, y_attach, y_lip, r_throat, r_lip, segments=8):
    parts = []
    wall_t, wall_l = 1.2, 1.0
    parts.append(nozzle_shell(x, z, y_attach, y_lip, r_throat, r_lip,
                              wall_t, wall_l, segments, tag + "_shell"))
    y_plug = y_lip + 4.0
    t = (y_plug - y_attach) / (y_lip - y_attach)
    r_tunnel = ((r_throat - wall_t)
                + ((r_lip - wall_l) - (r_throat - wall_t)) * t)
    r_plug = r_tunnel + 0.2
    parts.append(Part(tag + "_plug",
                      kit.bell(x, z, y_attach + 0.8, y_plug,
                               r_plug, r_plug, segments), PANEL, 0.0))
    y0, y1 = y_lip - 0.6, y_lip + 0.7
    r_out = r_lip + 0.7
    parts.append(Part(tag + "_lip",
                      kit.annulus(x, z, y0, y1, r_out, r_lip - 0.15, segments),
                      LIGHT, 0.0))
    parts.append(Part(tag + "_rim",
                      kit.annulus(x, z, y0 + 0.1, y0 + 0.2,
                                  r_out + 0.1, r_out - 0.02, segments),
                      ACCENT, 0.0))
    return parts


def hull_module():
    parts = []
    parts.append(loft_y(HULL_RINGS, HULL, kit.section8, 0.6, "hull_main"))
    parts.append(loft_y(KEEL_RINGS, PANEL, kit.section_spar, 0.4, "keel_blade"))
    parts.append(loft_y(GUN_DECK_RINGS, HULL, deck_section, 0.55, "gun_deck"))
    parts.append(loft_y(AFT_DECK_RINGS, HULL, deck_section, 0.45, "aft_deck"))
    parts.append(slab(0.0, 60.0, 96.0, 9.0, 47.0, 2.6, LIGHT,
                      profile=deck_section, bevel=0.3, name="deck_plate"))
    parts.append(sm.block(0.0, 31.2, -262.0, -236.0, 9.0, 2.6, 2.6,
                          LIGHT, deck_section, 0.35, "aft_reactor_cap"))
    return parts


def bow_module():
    parts = []
    parts.append(loft_y(BOW_CROWN_RINGS, HULL, deck_section, 0.45, "bow_crown"))
    parts.append(loft_y(BOW_CHANNEL_RINGS, PANEL, kit.section_spar, 0.15,
                        "bow_channel"))
    parts.append(loft_y(BOW_VISOR_RINGS, ACCENT, deck_section, 0.2,
                        "bow_visor"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(CHEEK_RINGS, side), LIGHT,
                            kit.section_spar, 0.35, "bow_cheek_" + tag))
        parts.append(loft_y(mirrored(CHEEK_STRIP_RINGS, side), ACCENT,
                            kit.section_spar, 0.0, "bow_strip_" + tag))
    return parts


def wing_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(WING_MAIN_RINGS, side), HULL,
                            blade_section, 0.5, "wing_main_" + tag))
        parts.append(loft_y(mirrored(WING_PLATE_RINGS, side), LIGHT,
                            blade_section, 0.35, "wing_plate_" + tag))
        parts.append(loft_y(mirrored(WING_STRIP_RINGS, side), ACCENT,
                            kit.section_spar, 0.0, "wing_strip_" + tag))
        parts.append(loft_y(mirrored(WING_SENSOR_RINGS, side), LIGHT,
                            kit.section_spar, 0.0, "wing_sensor_" + tag))
        parts.append(sm.block(side * 55.5, 4.0, -200.0, -172.0, 5.5, 5.5, 5.0,
                              HULL, kit.section_spar, 0.4,
                              "wing_tip_pod_" + tag))
        parts.append(sm.block(side * 55.5, 4.0, -203.5, -197.5, 2.2, 2.0, 2.0,
                              ACCENT, kit.section_spar, 0.0,
                              "wing_beacon_" + tag))
    return parts


def flank_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(FLANK_PLATE_RINGS, side), LIGHT,
                            kit.section_spar, 0.3, "flank_plate_" + tag))
        parts.append(loft_y(mirrored(FLANK_STRIP_RINGS, side), ACCENT,
                            kit.section_spar, 0.0, "flank_strip_" + tag))
    return parts


def radiator_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(RAD_ROOT_RINGS, side), PANEL,
                            kit.section_spar, 0.3, "rad_root_" + tag))
        parts.append(loft_y(mirrored(RAD_RAIL_RINGS, side), LIGHT,
                            kit.section_spar, 0.2, "rad_rail_" + tag))
        parts.append(loft_y(mirrored(RAD_ACCENT_RINGS, side), ACCENT,
                            kit.section_spar, 0.0, "rad_accent_" + tag))
        parts.append(sm.block(side * 65.5, 3.0, -215.5, -209.5, 1.8, 19.4, 19.4,
                              LIGHT, kit.section_spar, 0.25,
                              "rad_end_fore_" + tag))
        parts.append(sm.block(side * 54.4, 3.0, -320.5, -314.5, 1.8, 19.4, 19.4,
                              LIGHT, kit.section_spar, 0.25,
                              "rad_end_aft_" + tag))
        for i, (zc, mat) in enumerate(RAD_LAYERS):
            rings = [(y, cx, hw, zc + 2.2, zc - 2.2)
                     for y, cx, hw in RAD_LAYER_RINGS]
            parts.append(loft_y(mirrored(rings, side), mat,
                                kit.section_spar, 0.0,
                                "rad_layer_%s_%d" % (tag, i)))
    return parts


def engine_module():
    parts = []
    parts.append(loft_y(ENGINE_BLOCK_RINGS, PANEL, kit.section8, 0.5,
                        "engine_block"))
    parts.append(sm.block(0.0, 22.0, -318.0, -294.0, 8.5, 2.4, 2.0,
                          LIGHT, kit.section_spar, 0.3, "reactor_cap"))
    for tag, x, z, y_attach, y_lip, r_throat, r_lip in NOZZLES:
        parts += nozzle_parts(tag, x, z, y_attach, y_lip, r_throat, r_lip)
    return parts


def seam_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(DECK_SEAM_RINGS, side), ACCENT,
                            kit.section_spar, 0.0, "deck_seam_" + tag))
    return parts


def socket_module():
    parts = []
    for i, (name, x, y, facing, size) in enumerate(SOCKETS):
        r_out, r_in, r_cap = SOCKET_SPEC[size]
        zs = socket_surface(y, facing)
        base = zs - facing * 3.0
        top = zs + facing * 2.4
        z0, z1 = min(base, top), max(base, top)
        parts.append(ring_z(x, y, z0, z1, r_out, r_in, LIGHT, 8,
                            "socket_%d_ring" % i))
        c_in = zs - facing * 1.2
        c_out = zs + facing * 1.1
        c0, c1 = min(c_in, c_out), max(c_in, c_out)
        parts.append(Part("socket_%d_cap" % i,
                          kit.disc(x, y, c0, c1, r_cap, 8), PANEL, 0.0))
    return parts


def all_modules():
    return [
        ("hull", hull_module()),
        ("bow", bow_module()),
        ("wings", wing_module()),
        ("flank", flank_module()),
        ("radiators", radiator_module()),
        ("engines", engine_module()),
        ("seams", seam_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Battlecruiser" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in SHIP_PALETTE.items()}
