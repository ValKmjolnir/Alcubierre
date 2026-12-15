"""Faceted battlecruiser module vocabulary: 700 m dagger hull with swept wing pods.

Design statement -- lean, layered, predatory.  A long dagger hull carries a low
flush dorsal deck that swells gently over the rear-mid hull, a low stepped
command citadel on the rear-mid deck, two swept-back outboard wing pods layered
with light armour plates, two stern radiator banks of alternating bright and
dark vanes, and a seven-bell octagonal engine cluster.  The belly is a broad,
flat, flush bottom plate with no hanging keel.  Functional story: the low bow
crown carries the orange visor, the rear-mid deck carries a four-tier flush
bridge stack (hull base, light tier, panel tier, light cap) flanked by light
shoulder armour bays and a low axial roof sensor pair, the forward deck carries
a dark centre channel, the wing pods widen the beam with layered upper and
lower armour plates and a thin swept sensor blade each, the stern radiator
banks frame the multi-tier exhaust cluster, and the flat belly carries the two
shallow ventral sockets.  Forbidden: plain cuboids, smooth tubes, any vertical
command tower, vertical spikes or masts on the spine, a thick raised forward
gun crate, a bulging keel or round belly.  Visual event: the orange bow visor,
bridge visor and side slits, long deck seam light strips, flank strips and
restrained radiator edge accents against steel-blue plates and dark panel
recesses.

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
    (348.0, 0.0, 1.5, 4.0, -2.0),
    (322.0, 0.0, 6.5, 7.5, -5.62),
    (282.0, 0.0, 13.0, 11.5, -11.19),
    (232.0, 0.0, 21.5, 16.5, -18.15),
    (172.0, 0.0, 31.0, 21.0, -26.5),
    (104.0, 0.0, 40.0, 24.5, -26.5),
    (28.0, 0.0, 46.0, 27.0, -26.5),
    (-52.0, 0.0, 49.0, 28.0, -26.5),
    (-128.0, 0.0, 49.5, 28.5, -26.5),
    (-200.0, 0.0, 47.0, 26.5, -26.5),
    (-262.0, 0.0, 42.0, 22.5, -26.5),
    (-302.0, 0.0, 34.0, 18.0, -26.5),
    (-326.0, 0.0, 24.0, 13.0, -26.5),
]

# Low flush dorsal deck: flat-topped eight-point deck that swells over the
# rear-mid hull and tapers cleanly toward the bow, carrying all dorsal sockets.
DECK_RINGS = [
    (268.0, 0.0, 5.0, 20.5, 8.0),
    (228.0, 0.0, 12.5, 25.2, 10.0),
    (180.0, 0.0, 22.0, 28.4, 12.0),
    (130.0, 0.0, 30.0, 30.2, 14.0),
    (72.0, 0.0, 35.5, 30.8, 16.0),
    (12.0, 0.0, 38.0, 31.0, 17.0),
    (-52.0, 0.0, 39.0, 32.4, 18.0),
    (-118.0, 0.0, 38.0, 34.8, 18.0),
    (-180.0, 0.0, 34.0, 34.2, 19.0),
    (-235.0, 0.0, 27.5, 37.0, 18.0),
    (-278.0, 0.0, 18.0, 34.2, 16.0),
    (-290.0, 0.0, 12.0, 29.0, 15.0),
]

# Low armoured prow crown, merging into the forward taper of the dorsal deck.
BOW_CROWN_RINGS = [
    (342.0, 0.0, 1.4, 6.4, 1.0),
    (318.0, 0.0, 5.0, 9.6, 3.0),
    (282.0, 0.0, 9.8, 13.8, 5.5),
    (242.0, 0.0, 15.0, 20.0, 9.0),
    (212.0, 0.0, 17.5, 21.5, 11.0),
    (200.0, 0.0, 13.0, 20.5, 11.5),
]

BOW_CHANNEL_RINGS = [
    (326.0, 0.0, 1.8, 9.05, 6.65),
    (298.0, 0.0, 2.6, 12.45, 10.05),
    (280.0, 0.0, 3.0, 14.6, 12.2),
]

BOW_VISOR_RINGS = [
    (272.0, 0.0, 12.0, 15.0, 12.2),
    (252.0, 0.0, 14.6, 19.05, 16.25),
    (236.0, 0.0, 16.4, 20.9, 18.1),
]

CHEEK_RINGS = [
    (312.0, 9.2, 3.2, 9.2, 2.5),
    (275.0, 14.8, 3.6, 13.4, 4.5),
    (238.0, 19.5, 4.0, 18.2, 7.5),
]

CHEEK_STRIP_RINGS = [
    (298.0, 15.4, 0.9, 7.4, 5.4),
    (270.0, 20.0, 0.9, 10.0, 8.0),
    (242.0, 24.9, 0.9, 13.5, 11.5),
]

# Swept-back outboard wing pods (cx positive, mirrored on -X).
WING_MAIN_RINGS = [
    (78.0, 35.0, 6.8, 8.5, -2.5),
    (25.0, 42.0, 10.2, 10.5, -6.0),
    (-45.0, 49.0, 12.5, 11.5, -7.5),
    (-115.0, 54.5, 12.0, 11.0, -6.0),
    (-160.0, 54.5, 9.5, 10.0, -3.5),
    (-186.0, 52.5, 7.0, 7.5, -0.5),
]

WING_PLATE_RINGS = [
    (62.0, 38.5, 5.0, 9.8, 5.6),
    (18.0, 44.5, 7.6, 12.0, 6.6),
    (-50.0, 54.0, 9.3, 13.0, 6.8),
    (-118.0, 58.8, 7.8, 12.2, 6.2),
    (-160.0, 55.5, 4.8, 10.5, 4.9),
]

WING_STRIP_RINGS = [
    (30.0, 50.15, 0.9, 9.1, 7.3),
    (-45.0, 62.8, 0.9, 10.3, 8.5),
    (-115.0, 66.85, 0.9, 10.0, 8.2),
]

WING_SENSOR_RINGS = [
    (-64.0, 56.6, 0.9, 15.6, 7.0),
    (-94.0, 58.7, 0.9, 18.9, 7.0),
    (-126.0, 59.5, 0.8, 16.5, 6.6),
    (-150.0, 57.2, 0.7, 13.9, 5.4),
]

# Lower wing armour strake sitting proud of the wing's lower outer flank.
WING_LOWER_RINGS = [
    (25.0, 43.5, 9.3, 2.5, -6.8),
    (-45.0, 52.0, 10.1, 3.0, -8.2),
    (-115.0, 57.5, 9.6, 2.5, -6.8),
    (-165.0, 56.0, 7.4, 2.0, -4.0),
]

# Layered forward flank plates between the bow cheeks and the wing roots.
FLANK_PLATE_RINGS = [
    (225.0, 23.2, 2.2, 8.0, -1.0),
    (170.0, 31.9, 2.2, 9.0, -2.0),
    (120.0, 38.5, 2.2, 9.0, -3.0),
    (85.0, 42.1, 2.2, 8.5, -3.5),
]

FLANK_STRIP_RINGS = [
    (172.0, 34.6, 0.9, 4.6, 2.2),
    (120.0, 41.5, 0.9, 5.0, 2.6),
    (95.0, 44.3, 0.9, 5.0, 2.6),
]

# Lower light flank strake running along the hull belly flank from bow to stern.
LOWER_STRAP_RINGS = [
    (250.0, 18.8, 2.0, 0.0, -6.5),
    (200.0, 26.4, 2.2, -0.5, -10.0),
    (150.0, 33.9, 2.3, -1.0, -12.5),
    (90.0, 41.3, 2.3, -1.0, -14.5),
    (20.0, 46.5, 2.3, -0.5, -15.5),
    (-60.0, 48.4, 2.3, -0.5, -16.0),
    (-120.0, 49.2, 2.3, -0.5, -16.0),
    (-175.0, 48.0, 2.2, -0.5, -14.5),
    (-195.0, 47.2, 2.2, -0.5, -13.0),
]

# Stern radiator banks: five stacked horizontal vanes per side, alternating
# bright/dark, held by a root rail, an outer rail and front/back end rails.
RAD_LAYERS = [
    (16.0, LIGHT),
    (9.0, PANEL),
    (2.0, LIGHT),
    (-5.0, PANEL),
    (-12.0, LIGHT),
]

RAD_LAYER_RINGS = [
    (-212.0, 51.5, 13.0),
    (-250.0, 49.5, 15.0),
    (-290.0, 45.5, 17.5),
    (-318.0, 40.0, 14.5),
]

RAD_ROOT_RINGS = [
    (-204.0, 45.5, 3.0, 18.8, -14.8),
    (-260.0, 41.5, 3.0, 18.8, -14.8),
    (-316.5, 26.5, 3.0, 18.8, -14.8),
]

RAD_RAIL_RINGS = [
    (-211.2, 63.8, 1.6, 10.4, 0.6),
    (-250.0, 63.8, 1.6, 10.4, 0.6),
    (-290.0, 62.2, 1.6, 10.4, 0.6),
    (-315.5, 52.9, 1.8, 10.4, 0.6),
]

RAD_ACCENT_RINGS = [
    (-240.0, 65.8, 0.7, 6.2, 4.6),
    (-282.0, 64.5, 0.7, 6.2, 4.6),
]

# Rear engine cuff and the seven-bell octagonal nozzle cluster.
ENGINE_BLOCK_RINGS = [
    (-286.0, 0.0, 33.0, 26.5, -25.0),
    (-315.0, 0.0, 30.0, 23.5, -24.5),
    (-335.0, 0.0, 26.0, 19.5, -22.5),
    (-342.0, 0.0, 23.0, 17.0, -20.5),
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

DECK_SEAM_STATIONS = (170.0, 115.0, 60.0, 0.0, -60.0, -118.0, -180.0, -230.0)

# Low stepped command citadel on the rear-mid dorsal deck, flush and layered
# (hull base, light tier, panel tier, light cap).
CITADEL_BASE_RINGS = [
    (48.0, 0.0, 18.0, 32.0, 17.0),
    (10.0, 0.0, 25.0, 32.8, 17.0),
    (-45.0, 0.0, 27.5, 34.0, 17.0),
    (-110.0, 0.0, 27.0, 36.6, 17.0),
    (-160.0, 0.0, 24.0, 37.0, 17.0),
    (-185.0, 0.0, 15.0, 35.0, 17.0),
    (-192.0, 0.0, 8.0, 34.0, 17.0),
]

CITADEL_LIGHT_RINGS = [
    (18.0, 0.0, 13.5, 34.3, 25.0),
    (-30.0, 0.0, 18.0, 35.4, 27.0),
    (-100.0, 0.0, 18.0, 37.6, 29.0),
    (-150.0, 0.0, 15.0, 38.0, 29.0),
    (-170.0, 0.0, 10.0, 37.3, 29.0),
]

CITADEL_PANEL_RINGS = [
    (-16.0, 0.0, 8.0, 36.6, 32.0),
    (-55.0, 0.0, 12.0, 37.8, 33.0),
    (-95.0, 0.0, 12.0, 38.8, 35.0),
    (-130.0, 0.0, 9.5, 39.2, 34.0),
    (-146.0, 0.0, 6.0, 38.6, 34.0),
]

CITADEL_CAP_RINGS = [
    (-18.0, 0.0, 4.2, 37.4, 36.0),
    (-45.0, 0.0, 6.8, 38.5, 37.0),
    (-84.0, 0.0, 6.8, 39.2, 38.0),
    (-108.0, 0.0, 4.8, 39.1, 38.0),
]

SOCKET_SPEC = {
    "small": (6.0, 4.6, 4.2),
    "medium": (10.0, 7.6, 7.0),
    "large": (14.0, 10.6, 9.8),
}

# Empty weapon sockets: 0-1 large dorsal, 2-5 medium dorsal (4), 6-7 medium
# ventral (2), 8-11 small dorsal (4).  (name, x, y, facing, size).
SOCKETS = [
    ("large_fore", 0.0, 72.0, 1, "large"),
    ("large_mid", 0.0, -215.0, 1, "large"),
    ("med_port_fore", -17.0, 102.0, 1, "medium"),
    ("med_star_fore", 17.0, 102.0, 1, "medium"),
    ("med_port_mid", -14.5, 137.0, 1, "medium"),
    ("med_star_mid", 14.5, 137.0, 1, "medium"),
    ("med_port_ventral", -14.0, -25.0, -1, "medium"),
    ("med_star_ventral", 14.0, -25.0, -1, "medium"),
    ("small_port_fore", -12.0, 175.0, 1, "small"),
    ("small_star_fore", 12.0, 175.0, 1, "small"),
    ("small_port_aft", -11.0, -250.0, 1, "small"),
    ("small_star_aft", 11.0, -250.0, 1, "small"),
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


def hull_section(half_w, top, bottom):
    """Eight-point hull section: wide flat shoulders, tall flush flanks, flat belly."""
    return [
        (half_w, -bottom * 0.88),
        (half_w, top * 0.55),
        (half_w * 0.86, top),
        (-half_w * 0.86, top),
        (-half_w, top * 0.55),
        (-half_w, -bottom * 0.88),
        (-half_w * 0.74, -bottom),
        (half_w * 0.74, -bottom),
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
        return _ring_value(DECK_RINGS, y, 3)
    return _ring_value(HULL_RINGS, y, 4)


def deck_top(y):
    return _ring_value(DECK_RINGS, y, 3)


def deck_hw(y):
    return _ring_value(DECK_RINGS, y, 2)


def citadel_top(rings, y):
    return _ring_value(rings, y, 3)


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
    parts.append(loft_y(HULL_RINGS, HULL, hull_section, 0.6, "hull_main"))
    parts.append(loft_y(DECK_RINGS, HULL, deck_section, 0.5, "dorsal_deck"))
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
        parts.append(loft_y(mirrored(WING_LOWER_RINGS, side), LIGHT,
                            blade_section, 0.3, "wing_lower_" + tag))
        parts.append(loft_y(mirrored(WING_PLATE_RINGS, side), LIGHT,
                            blade_section, 0.35, "wing_plate_" + tag))
        parts.append(loft_y(mirrored(WING_STRIP_RINGS, side), ACCENT,
                            kit.section_spar, 0.0, "wing_strip_" + tag))
        parts.append(loft_y(mirrored(WING_SENSOR_RINGS, side), LIGHT,
                            kit.section_spar, 0.0, "wing_sensor_" + tag))
        parts.append(sm.block(side * 53.5, 2.5, -200.0, -172.0, 5.3, 4.5, 4.0,
                              HULL, kit.section_spar, 0.4,
                              "wing_tip_pod_" + tag))
        parts.append(sm.block(side * 53.5, 2.5, -203.5, -197.5, 2.2, 1.8, 1.8,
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
        parts.append(loft_y(mirrored(LOWER_STRAP_RINGS, side), LIGHT,
                            kit.section_spar, 0.25, "lower_strap_" + tag))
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
        parts.append(sm.block(side * 63.4, 2.0, -215.5, -209.5, 1.8, 17.2, 17.2,
                              LIGHT, kit.section_spar, 0.25,
                              "rad_end_fore_" + tag))
        parts.append(sm.block(side * 52.8, 2.0, -320.5, -314.5, 1.8, 17.2, 17.2,
                              LIGHT, kit.section_spar, 0.25,
                              "rad_end_aft_" + tag))
        for i, (zc, mat) in enumerate(RAD_LAYERS):
            rings = [(y, cx, hw, zc + 2.0, zc - 2.0)
                     for y, cx, hw in RAD_LAYER_RINGS]
            parts.append(loft_y(mirrored(rings, side), mat,
                                kit.section_spar, 0.0,
                                "rad_layer_%s_%d" % (tag, i)))
    return parts


def citadel_module():
    parts = []
    parts.append(loft_y(CITADEL_BASE_RINGS, HULL, deck_section, 0.45,
                        "bridge_base"))
    parts.append(loft_y(CITADEL_LIGHT_RINGS, LIGHT, deck_section, 0.35,
                        "bridge_light"))
    parts.append(loft_y(CITADEL_PANEL_RINGS, PANEL, deck_section, 0.3,
                        "bridge_panel"))
    parts.append(loft_y(CITADEL_CAP_RINGS, LIGHT, deck_section, 0.25,
                        "bridge_cap"))
    parts.append(sm.block(0.0, 33.0, 14.0, 22.0, 10.0, 1.7, 1.6,
                          PANEL, kit.section_spar, 0.25, "bridge_brow"))
    parts.append(sm.block(0.0, 34.2, 17.0, 24.0, 8.2, 1.0, 1.1,
                          ACCENT, kit.section_spar, 0.0, "bridge_visor"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 17.5, 33.8, -90.0, -14.0, 3.2, 2.2, 2.8,
                              PANEL, kit.section_spar, 0.3,
                              "bridge_sponson_" + tag))
        parts.append(loft_y([
            (-80.0, side * 20.6, 0.65, 33.4, 32.0),
            (-24.0, side * 20.6, 0.65, 33.4, 32.0),
        ], ACCENT, kit.section_spar, 0.0, "bridge_sponson_slit_" + tag))
        parts.append(loft_y([
            (-64.0, side * 18.3, 0.7, 33.6, 32.4),
            (-32.0, side * 18.3, 0.7, 33.6, 32.4),
        ], ACCENT, kit.section_spar, 0.0, "bridge_tier1_slit_" + tag))
        parts.append(loft_y([
            (-42.0, side * 4.0, 1.0, 39.6, 37.4),
            (-50.0, side * 4.0, 1.0, 40.0, 37.6),
            (-88.0, side * 4.0, 1.0, 40.0, 37.8),
            (-98.0, side * 4.0, 0.75, 39.6, 37.6),
        ], LIGHT, kit.section_spar, 0.0, "bridge_sensor_blade_" + tag))
        parts.append(sm.block(side * 16.2, 31.8, 22.0, 42.0, 2.7, 1.2, 1.8,
                              LIGHT, kit.section_spar, 0.2,
                              "bridge_hatch_" + tag))
    parts.append(sm.oct_disc(0.0, -30.0, 37.3, 38.9, 3.0, PANEL,
                             "bridge_sensor_base"))
    parts.append(sm.oct_disc(0.0, -30.0, 38.5, 39.8, 2.1, LIGHT,
                             "bridge_sensor_dish"))
    return parts


def deck_detail_module():
    parts = []
    channel = []
    for y, hw in ((92.0, 3.4), (115.0, 3.8), (140.0, 3.4), (168.0, 2.4)):
        top = deck_top(y)
        channel.append((y, 0.0, hw, top + 0.7, top - 1.5))
    parts.append(loft_y(channel, PANEL, kit.section_spar, 0.2,
                        "fore_spine_channel"))
    slit = []
    for y, hw in ((116.0, 0.8), (136.0, 0.8), (152.0, 0.7)):
        top = deck_top(y)
        slit.append((y, 0.0, hw, top + 1.15, top + 0.35))
    parts.append(loft_y(slit, ACCENT, kit.section_spar, 0.0,
                        "fore_channel_slit"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        hatch = []
        for y in (150.0, 165.0):
            top = deck_top(y)
            hatch.append((y, side * 14.8, 2.8, top + 0.65, top - 1.3))
        parts.append(loft_y(hatch, LIGHT, deck_section, 0.2,
                            "fore_hatch_" + tag))
        plate = []
        for y, hw in ((64.0, 4.0), (88.0, 3.6)):
            top = deck_top(y)
            plate.append((y, side * 23.5, hw, top + 0.7, top - 1.4))
        parts.append(loft_y(plate, LIGHT, deck_section, 0.25,
                            "fore_socket_plate_" + tag))
        body = []
        cap = []
        slit2 = []
        for y in (-8.0, -50.0, -108.0, -155.0):
            hw = deck_hw(y)
            top = deck_top(y)
            body.append((y, side * (hw - 11.0), 3.2, top + 2.6, top - 2.0))
        for y in (-10.0, -50.0, -108.0, -153.0):
            hw = deck_hw(y)
            top = deck_top(y)
            cap.append((y, side * (hw - 11.0), 2.2, top + 3.4, top + 2.0))
        for y in (-25.0, -80.0, -140.0):
            hw = deck_hw(y)
            top = deck_top(y)
            slit2.append((y, side * (hw - 7.9), 0.65, top + 2.1, top + 1.1))
        parts.append(loft_y(body, LIGHT, deck_section, 0.3,
                            "shoulder_body_" + tag))
        parts.append(loft_y(cap, PANEL, kit.section_spar, 0.2,
                            "shoulder_cap_" + tag))
        parts.append(loft_y(slit2, ACCENT, kit.section_spar, 0.0,
                            "shoulder_slit_" + tag))
        parts.append(sm.block(side * 20.5, 35.8, -224.0, -202.0, 3.0, 1.2, 2.0,
                              LIGHT, kit.section_spar, 0.2,
                              "aft_hatch_" + tag))
        t1 = []
        for y in (-45.0, -85.0):
            top = citadel_top(CITADEL_LIGHT_RINGS, y)
            t1.append((y, side * 13.4, 2.2, top + 0.85, top - 1.15))
        parts.append(loft_y(t1, LIGHT, deck_section, 0.2,
                            "tier1_hatch_" + tag))
    aft = []
    for y, hw in ((-264.0, 3.0), (-280.0, 2.2)):
        top = deck_top(y)
        aft.append((y, 0.0, hw, top + 0.7, top - 1.5))
    parts.append(loft_y(aft, PANEL, kit.section_spar, 0.2,
                        "aft_spine_channel"))
    return parts


def engine_module():
    parts = []
    parts.append(loft_y(ENGINE_BLOCK_RINGS, PANEL, kit.section8, 0.5,
                        "engine_block"))
    parts.append(sm.block(0.0, 25.7, -312.0, -288.0, 9.0, 2.4, 2.4,
                          LIGHT, kit.section_spar, 0.3, "reactor_cap"))
    for tag, x, z, y_attach, y_lip, r_throat, r_lip in NOZZLES:
        parts += nozzle_parts(tag, x, z, y_attach, y_lip, r_throat, r_lip)
    return parts


def seam_module():
    parts = []
    rings = []
    for y in DECK_SEAM_STATIONS:
        top = deck_top(y)
        rings.append((y, 0.86 * deck_hw(y), 0.75, top + 0.5, top - 1.5))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(rings, side), ACCENT,
                            kit.section_spar, 0.0, "deck_seam_" + tag))
    return parts


def socket_module():
    parts = []
    for i, (name, x, y, facing, size) in enumerate(SOCKETS):
        r_out, r_in, r_cap = SOCKET_SPEC[size]
        zs = socket_surface(y, facing)
        if facing > 0:
            sunk, proud, cap_sunk, cap_proud = 3.0, 2.4, 1.2, 1.1
        else:
            sunk, proud, cap_sunk, cap_proud = 2.4, 1.5, 1.0, 0.8
        base = zs - facing * sunk
        top = zs + facing * proud
        z0, z1 = min(base, top), max(base, top)
        parts.append(ring_z(x, y, z0, z1, r_out, r_in, LIGHT, 8,
                            "socket_%d_ring" % i))
        c_in = zs - facing * cap_sunk
        c_out = zs + facing * cap_proud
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
        ("citadel", citadel_module()),
        ("deck_detail", deck_detail_module()),
        ("engines", engine_module()),
        ("seams", seam_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Battlecruiser" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in SHIP_PALETTE.items()}
