"""Faceted spear destroyer module vocabulary: long wedge hull, tucked belly, stepped citadel.

Design statement -- long, lean, layered.  A single 300 m wedge thins into a
sharp prow over a shallow flat-bottomed shell, with a low armoured crown, a
low stepped dorsal deck carrying a multi-tier citadel and two long outboard
flank blades running back to three recessed octagonal bells.  Functional
story: the prow crown carries the orange visor and forward cheek armour, the
stepped dorsal deck hosts ten empty weapon sockets grouped in the mid-rear,
the layered citadel and aft deck plates give the dorsal line stepped volume
with a brow visor, side sponsons, roof vents, a low sensor dish and axial
sensor blades, and the stern frames the engine bells behind low swept blades.
Forbidden: plain cuboids, smooth tubes, tall towers or masts, a bulging belly
or simple scaled-up corvette.  Visual event: the orange prow visor, citadel
brow and twin flank light bands against steel-blue plates.

All cross-sections are eight-point lofts (hull / deck / blade / spar sections
below).  Circular forms use at most twelve segments (eight for collars, discs
and side bells).  Add-on blocks sink into their parent or stand proud; the
builder checks each pair of parts for coplanar overlap.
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

# Main hull rings: (y, cx, half_w, z_top, z_bot).  Bow +Y, stern -Y.
# The top line climbs to the mid-rear then thins into a lean bow wedge; the
# belly is shallow and tucked up so the lower edge stays flush and even.
HULL_RINGS = [
    (150.0, 0.0, 1.0, 1.4, 0.4),
    (136.0, 0.0, 3.4, 4.2, 0.0),
    (112.0, 0.0, 6.4, 6.6, -0.6),
    (82.0, 0.0, 10.4, 9.6, -2.4),
    (48.0, 0.0, 14.5, 12.4, -5.0),
    (12.0, 0.0, 18.5, 14.2, -7.4),
    (-24.0, 0.0, 21.5, 15.4, -8.8),
    (-64.0, 0.0, 22.5, 15.8, -9.2),
    (-98.0, 0.0, 21.5, 15.0, -9.0),
    (-126.0, 0.0, 18.0, 13.4, -8.0),
    (-140.0, 0.0, 14.0, 11.6, -7.0),
]

# Stepped dorsal deck: flat-topped eight-point plate carrying sockets and citadel.
DECK_RINGS = [
    (84.0, 0.0, 7.5, 10.4, 3.8),
    (50.0, 0.0, 12.8, 13.0, 4.8),
    (14.0, 0.0, 12.5, 15.2, 5.4),
    (-24.0, 0.0, 13.0, 16.6, 5.9),
    (-64.0, 0.0, 12.8, 17.0, 5.9),
    (-98.0, 0.0, 11.8, 16.6, 5.6),
    (-124.0, 0.0, 7.5, 15.8, 5.0),
]

# Low armoured bow crown: hugs the forward hull as a raised ridge.
CROWN_RINGS = [
    (148.0, 0.0, 1.2, 2.0, 0.8),
    (132.0, 0.0, 3.4, 5.2, 1.4),
    (110.0, 0.0, 6.4, 7.8, 2.4),
    (88.0, 0.0, 9.8, 10.2, 3.4),
    (82.0, 0.0, 10.4, 10.8, 4.0),
]

# Shallow flush ventral keel blade (sits just proud of the belly).
KEEL_RINGS = [
    (90.0, 0.0, 1.4, 0.2, -2.8),
    (56.0, 0.0, 2.8, -3.6, -7.0),
    (20.0, 0.0, 3.4, -5.8, -10.4),
    (-20.0, 0.0, 3.8, -7.6, -13.6),
    (-56.0, 0.0, 4.0, -8.0, -14.2),
    (-92.0, 0.0, 3.4, -7.8, -11.8),
    (-128.0, 0.0, 2.2, -6.6, -9.0),
]

# Outboard long flank blade per side (mirrored on -X).
BLADE_RINGS = [
    (46.0, 16.0, 2.4, 7.6, 3.0),
    (20.0, 21.0, 4.0, 9.4, 1.6),
    (-18.0, 24.8, 5.4, 10.4, -0.4),
    (-58.0, 26.2, 5.8, 10.0, -1.2),
    (-96.0, 25.2, 5.2, 8.8, -0.6),
    (-128.0, 19.5, 3.2, 6.6, 1.0),
]

BLADE_PLATE_RINGS = [
    (10.0, 26.3, 1.2, 7.2, 2.4),
    (-18.0, 30.2, 1.4, 7.8, 1.4),
    (-58.0, 32.0, 1.5, 7.4, 1.8),
    (-88.0, 30.5, 1.25, 6.6, 2.0),
]

BLADE_STRIP_RINGS = [
    (4.0, 28.4, 0.5, 4.9, 3.6),
    (-22.0, 31.9, 0.5, 4.9, 3.6),
    (-58.0, 33.6, 0.5, 4.9, 3.6),
    (-80.0, 32.3, 0.5, 4.9, 3.6),
]

SKIRT_RINGS = [
    (64.0, 12.4, 1.3, 3.0, -0.6),
    (30.0, 16.5, 1.3, 3.4, -0.6),
    (-4.0, 19.9, 1.3, 3.2, -0.8),
    (-28.0, 21.8, 1.2, 2.6, -1.0),
]

CHEEK_RINGS = [
    (118.0, 4.9, 2.0, 4.4, -0.2),
    (104.0, 7.4, 2.5, 4.6, -0.8),
    (86.0, 10.2, 3.0, 4.4, -1.4),
    (66.0, 13.0, 2.8, 3.2, -2.4),
]

CHEEK_STRIP_RINGS = [
    (112.0, 8.3, 0.5, 1.8, 0.4),
    (86.0, 13.3, 0.5, 1.8, 0.4),
    (70.0, 15.4, 0.5, 1.6, 0.2),
]

# Low swept sensor blades hugging the aft shoulders (mirrored on -X).
FIN_RINGS = [
    (-70.0, 15.8, 0.8, 16.2, 6.5),
    (-88.0, 16.6, 0.85, 17.0, 6.8),
    (-104.0, 16.6, 0.8, 17.2, 6.5),
    (-120.0, 15.0, 0.65, 16.8, 6.0),
    (-134.0, 12.2, 0.45, 14.6, 4.8),
]

# Stepped command citadel on the rear-mid deck: hull base, light tier,
# panel tier, light cap.  Flush and layered, never a tower.
CITADEL_BASE_RINGS = [
    (6.0, 0.0, 4.0, 16.2, 12.0),
    (-6.0, 0.0, 7.6, 17.0, 12.4),
    (-26.0, 0.0, 9.0, 17.5, 12.8),
    (-50.0, 0.0, 9.2, 17.6, 12.8),
    (-66.0, 0.0, 7.6, 17.45, 12.6),
    (-72.0, 0.0, 5.0, 17.1, 12.2),
]

CITADEL_LIGHT_RINGS = [
    (-4.0, 0.0, 4.0, 17.3, 15.4),
    (-20.0, 0.0, 6.0, 17.9, 15.6),
    (-42.0, 0.0, 6.4, 18.1, 15.7),
    (-60.0, 0.0, 5.8, 18.05, 15.7),
    (-68.0, 0.0, 3.6, 17.65, 15.4),
]

CITADEL_PANEL_RINGS = [
    (-16.0, 0.0, 3.0, 17.85, 17.0),
    (-30.0, 0.0, 4.0, 18.2, 17.2),
    (-48.0, 0.0, 4.0, 18.3, 17.3),
    (-60.0, 0.0, 3.2, 18.15, 17.2),
    (-66.0, 0.0, 2.0, 17.9, 17.0),
]

CITADEL_CAP_RINGS = [
    (-26.0, 0.0, 1.8, 18.22, 17.75),
    (-36.0, 0.0, 2.6, 18.36, 17.85),
    (-50.0, 0.0, 2.6, 18.34, 17.85),
    (-58.0, 0.0, 1.8, 18.16, 17.75),
]

SOCKET_SPEC = {
    "small": (3.6, 2.8, 2.5),
    "medium": (5.6, 4.3, 3.9),
}

# Empty weapon sockets: 0-1 medium dorsal, 2-7 small dorsal, 8-9 small ventral.
# (name, x, y, facing, size); z surface is resolved from the deck / hull rings.
SOCKETS = [
    ("med_dorsal_fore", 0.0, 44.0, 1, "medium"),
    ("med_dorsal_aft", 0.0, -84.0, 1, "medium"),
    ("small_port_fore", -7.0, 24.0, 1, "small"),
    ("small_star_fore", 7.0, 24.0, 1, "small"),
    ("small_port_mid", -5.5, 62.0, 1, "small"),
    ("small_star_mid", 5.5, 62.0, 1, "small"),
    ("small_port_aft", -5.5, -104.0, 1, "small"),
    ("small_star_aft", 5.5, -104.0, 1, "small"),
    ("small_port_ventral", -8.5, -52.0, -1, "small"),
    ("small_star_ventral", 8.5, -52.0, -1, "small"),
]


def hull_section(half_w, top, bottom):
    """Eight-point hull section: tall slanted flanks, short bottom bevel, flat belly."""
    return [
        (half_w, -bottom * 0.78),
        (half_w * 0.94, top * 0.55),
        (half_w * 0.50, top),
        (-half_w * 0.50, top),
        (-half_w * 0.94, top * 0.55),
        (-half_w, -bottom * 0.78),
        (-half_w * 0.55, -bottom),
        (half_w * 0.55, -bottom),
    ]


def deck_section(half_w, top, bottom):
    """Eight-point deck section: wide flat top, chamfered shoulders, tapered belly."""
    return [
        (half_w, -bottom * 0.45),
        (half_w, top * 0.62),
        (half_w * 0.86, top),
        (-half_w * 0.86, top),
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


def loft_y(rings, material, profile=kit.section8, bevel=0.3, name="body"):
    """Eight-point loft along Y.  Each ring is (y, cx, half_w, z_top, z_bot)."""
    sections = []
    for y, cx, hw, zt, zb in rings:
        cz = (zt + zb) * 0.5
        t = (zt - zb) * 0.5
        pts = [(cx + x, cz + z) for x, z in profile(hw, t, t)]
        sections.append((y, pts))
    return Part(name, kit.loft(sections), material, bevel)


def strake_section(hull_hw, z_top, z_bot, side):
    """Eight-point belly-side armour belt: vertical outer face, chamfered keel."""
    cz = (z_top + z_bot) * 0.5
    t = (z_top - z_bot) * 0.5
    hw = hull_hw
    out = hw + 0.55
    pts = [
        (out, cz - 0.14 * t),
        (out, cz - 0.80 * t),
        (0.86 * hw, cz - 0.90 * t),
        (0.72 * hw, cz - 0.94 * t),
        (0.60 * hw, cz - 0.88 * t),
        (0.58 * hw, cz - 0.52 * t),
        (0.58 * hw, cz - 0.20 * t),
        (0.78 * hw, cz - 0.12 * t),
    ]
    return [(side * x, z) for x, z in pts]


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
    """Linearly interpolate a ring field (2 = half_w, 3 = z_top, 4 = z_bot) at y."""
    for i in range(len(rings) - 1):
        y0, y1 = rings[i][0], rings[i + 1][0]
        if y0 >= y >= y1:
            t = (y0 - y) / (y0 - y1)
            return rings[i][index] + (rings[i + 1][index] - rings[i][index]) * t
    raise ValueError("y %.2f outside ring span" % y)


def deck_top(y):
    return _ring_value(DECK_RINGS, y, 3)


def citadel_top(rings, y):
    return _ring_value(rings, y, 3)


def socket_surface(y, facing):
    if facing > 0:
        return _ring_value(DECK_RINGS, y, 3)
    return _ring_value(HULL_RINGS, y, 4)


def slab(cx, y0, y1, half_w, z_top, depth, material,
         profile=kit.section_spar, bevel=0.15, name="slab"):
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


def nozzle_parts(tag, x, z, y_attach, y_lip, r_throat, r_lip, segments):
    parts = []
    wall_t, wall_l = 1.1, 0.9
    parts.append(nozzle_shell(x, z, y_attach, y_lip, r_throat, r_lip,
                              wall_t, wall_l, segments, tag + "_shell"))
    y_plug = y_lip + 3.4
    t = (y_plug - y_attach) / (y_lip - y_attach)
    r_tunnel = ((r_throat - wall_t)
                + ((r_lip - wall_l) - (r_throat - wall_t)) * t)
    r_plug = r_tunnel + 0.15
    parts.append(Part(tag + "_plug",
                      kit.bell(x, z, y_attach + 0.6, y_plug,
                               r_plug, r_plug, segments), PANEL, 0.0))
    y0, y1 = y_lip - 0.45, y_lip + 0.55
    r_out = r_lip + 0.55
    parts.append(Part(tag + "_lip",
                      kit.annulus(x, z, y0, y1, r_out, r_lip - 0.15, segments),
                      LIGHT, 0.0))
    parts.append(Part(tag + "_rim",
                      kit.annulus(x, z, y0 + 0.01, y0 + 0.08,
                                  r_out + 0.08, r_out - 0.02, segments),
                      ACCENT, 0.0))
    return parts


def hull_module():
    parts = []
    parts.append(loft_y(HULL_RINGS, HULL, hull_section, 0.45, "hull_main"))
    parts.append(loft_y(KEEL_RINGS, LIGHT, kit.section_spar, 0.3, "keel_blade"))
    parts.append(loft_y(DECK_RINGS, HULL, deck_section, 0.4, "dorsal_deck"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        sections = []
        for y in (84.0, 48.0, 12.0, -24.0, -64.0, -98.0, -126.0):
            hw = _ring_value(HULL_RINGS, y, 2)
            zt = _ring_value(HULL_RINGS, y, 3)
            zb = _ring_value(HULL_RINGS, y, 4)
            sections.append((y, strake_section(hw, zt, zb, side)))
        parts.append(Part("belly_strake_" + tag, kit.loft(sections), LIGHT, 0.25))
    return parts


def bow_module():
    parts = []
    parts.append(loft_y(CROWN_RINGS, HULL, deck_section, 0.35, "bow_crown"))
    parts.append(loft_y([
        (104.0, 0.0, 5.4, 9.1, 7.3),
        (96.0, 0.0, 5.9, 10.0, 8.2),
        (88.0, 0.0, 6.4, 10.9, 9.1),
    ], ACCENT, deck_section, 0.15, "bow_visor"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(CHEEK_RINGS, side), LIGHT,
                            kit.section_spar, 0.28, "bow_cheek_" + tag))
        parts.append(loft_y(mirrored(CHEEK_STRIP_RINGS, side), ACCENT,
                            kit.section_spar, 0.0, "bow_strip_" + tag))
    return parts


def flank_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(BLADE_RINGS, side), HULL,
                            blade_section, 0.4, "flank_blade_" + tag))
        parts.append(loft_y(mirrored(BLADE_PLATE_RINGS, side), LIGHT,
                            blade_section, 0.3, "flank_plate_" + tag))
        parts.append(loft_y(mirrored(BLADE_STRIP_RINGS, side), ACCENT,
                            kit.section_spar, 0.0, "flank_strip_" + tag))
        parts.append(loft_y(mirrored(SKIRT_RINGS, side), PANEL,
                            kit.section_spar, 0.25, "flank_skirt_" + tag))
    return parts


def citadel_module():
    parts = []
    parts.append(loft_y(CITADEL_BASE_RINGS, HULL, deck_section, 0.4,
                        "bridge_base"))
    parts.append(loft_y(CITADEL_LIGHT_RINGS, LIGHT, deck_section, 0.32,
                        "bridge_light"))
    parts.append(loft_y(CITADEL_PANEL_RINGS, PANEL, deck_section, 0.28,
                        "bridge_panel"))
    parts.append(loft_y(CITADEL_CAP_RINGS, LIGHT, deck_section, 0.24,
                        "bridge_cap"))
    parts.append(sm.window((-4.8, 4.2, 16.62), (4.8, 4.2, 16.62),
                           half_w=0.5, half_t=0.55, material=ACCENT,
                           name="bridge_brow_visor"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 8.7, 14.6, -58.0, -14.0, 1.7, 2.4, 2.6,
                              LIGHT, kit.section_spar, 0.25,
                              "bridge_sponson_" + tag))
        parts.append(loft_y([
            (-52.0, side * 10.45, 0.5, 16.4, 15.0),
            (-30.0, side * 10.45, 0.5, 16.5, 15.1),
            (-20.0, side * 10.45, 0.5, 16.4, 15.0),
        ], ACCENT, kit.section_spar, 0.0, "bridge_sponson_slit_" + tag))
        parts.append(sm.oct_disc(side * 4.3, -22.0, 17.82, 18.18, 1.0,
                                 PANEL, "bridge_roof_vent_" + tag))
        parts.append(loft_y([
            (-28.0, side * 2.9, 0.4, 18.4, 17.7),
            (-38.0, side * 2.9, 0.4, 18.46, 17.75),
            (-48.0, side * 2.9, 0.4, 18.38, 17.7),
        ], LIGHT, kit.section_spar, 0.0, "bridge_sensor_blade_" + tag))
    parts.append(sm.oct_disc(0.0, -36.0, 18.26, 18.44, 2.2, PANEL,
                             "bridge_sensor_base"))
    parts.append(sm.oct_disc(0.0, -36.0, 18.40, 18.52, 1.3, LIGHT,
                             "bridge_sensor_dish"))
    return parts


def deck_detail_module():
    parts = []
    channel_top = deck_top(33.0) + 0.55
    parts.append(slab(0.0, 30.0, 37.0, 2.4, channel_top, 1.8, PANEL,
                      profile=kit.section_spar, bevel=0.12,
                      name="fore_channel"))
    parts.append(slab(0.0, 31.5, 35.5, 0.6, channel_top + 0.32, 0.5, ACCENT,
                      profile=kit.section_spar, bevel=0.0,
                      name="fore_channel_slit"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(slab(side * 7.0, 50.5, 55.5, 1.9, deck_top(53.0) + 0.75,
                          1.8, LIGHT, profile=deck_section, bevel=0.2,
                          name="fore_hatch_" + tag))
        parts.append(slab(side * 6.4, -98.0, -93.0, 1.8,
                          deck_top(-95.5) + 0.75, 1.8, LIGHT,
                          profile=deck_section, bevel=0.2,
                          name="aft_hatch_" + tag))
        parts.append(loft_y([
            (70.0, side * 6.8, 0.45, deck_top(70.0) + 0.4,
             deck_top(70.0) - 0.6),
            (79.0, side * 6.4, 0.45, deck_top(79.0) + 0.4,
             deck_top(79.0) - 0.6),
        ], ACCENT, kit.section_spar, 0.0, "fore_deck_seam_" + tag))
    parts.append(slab(0.0, -77.5, -73.0, 2.2, deck_top(-75.0) + 0.7, 1.8,
                      PANEL, profile=kit.section_spar, bevel=0.15,
                      name="rear_deck_vent"))
    return parts


def aft_module():
    parts = []
    parts.append(loft_y([
        (-116.0, 0.0, 18.0, 12.4, -8.6),
        (-132.0, 0.0, 18.2, 11.6, -8.2),
        (-144.0, 0.0, 15.0, 9.6, -7.2),
    ], PANEL, kit.section8, 0.35, "engine_block"))

    parts += nozzle_parts("nozzle_center", 0.0, -0.8,
                          -136.0, -149.5, 4.8, 7.0, 12)
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts += nozzle_parts("nozzle_" + tag, side * 13.2, -0.6,
                              -136.0, -149.2, 3.3, 4.8, 8)

    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(FIN_RINGS, side), LIGHT,
                            kit.section_spar, 0.0, "aft_fin_" + tag))
    parts.append(loft_y([
        (-112.0, 0.0, 3.6, 16.8, 11.2),
        (-118.0, 0.0, 3.2, 16.7, 10.8),
        (-123.0, 0.0, 2.4, 16.2, 10.4),
    ], LIGHT, deck_section, 0.28, "aft_reactor_cap"))
    return parts


def socket_module():
    parts = []
    for i, (name, x, y, facing, size) in enumerate(SOCKETS):
        r_out, r_in, r_cap = SOCKET_SPEC[size]
        zs = socket_surface(y, facing)
        base = zs - facing * 1.4
        top = zs + facing * 1.3
        z0, z1 = min(base, top), max(base, top)
        parts.append(ring_z(x, y, z0, z1, r_out, r_in, LIGHT, 8,
                            "socket_%d_ring" % i))
        c_in = zs - facing * 0.5
        c_out = zs + facing * 0.6
        c0, c1 = min(c_in, c_out), max(c_in, c_out)
        parts.append(Part("socket_%d_cap" % i,
                          kit.disc(x, y, c0, c1, r_cap, 8), PANEL, 0.0))
    return parts


def all_modules():
    return [
        ("hull", hull_module()),
        ("bow", bow_module()),
        ("flank", flank_module()),
        ("citadel", citadel_module()),
        ("deck_detail", deck_detail_module()),
        ("aft", aft_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Destroyer" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in SHIP_PALETTE.items()}
