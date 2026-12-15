"""Faceted spear destroyer module vocabulary: long wedge hull with outboard flank blades.

Design statement -- long, lean, predatory.  A single 300 m wedge stages from a
narrow prow and raised armour crown back through a stepped dorsal deck and two
long outboard flank blades to three recessed octagonal bells.  Functional
story: the prow crown carries the orange visor and forward cheek armour, the
stepped dorsal deck hosts ten empty weapon sockets, the flank blades widen the
beam with layered armour and orange light bands, and the stern frames the
engine bells behind low swept sensor blades.  Forbidden: plain cuboids, smooth
tubes, any vertical command tower or simple scaled-up corvette.  Visual event:
the orange prow visor and twin flank light bands against steel-blue plates.

All cross-sections are eight-point lofts (kit section8 / section_spar plus the
eight-point deck and blade sections below).  Circular forms use at most twelve
segments (eight for collars, discs and side bells).  Add-on blocks sink into
their parent or stand proud; the builder checks each pair of parts for coplanar
overlap.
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
HULL_RINGS = [
    (150.0, 0.0, 1.0, 1.2, -1.0),
    (136.0, 0.0, 3.8, 4.6, -3.2),
    (112.0, 0.0, 7.2, 7.4, -5.4),
    (82.0, 0.0, 11.2, 10.6, -8.4),
    (48.0, 0.0, 15.5, 13.2, -10.8),
    (10.0, 0.0, 19.5, 14.8, -12.6),
    (-28.0, 0.0, 22.0, 15.2, -13.4),
    (-64.0, 0.0, 23.0, 14.8, -13.6),
    (-98.0, 0.0, 22.0, 13.6, -13.0),
    (-126.0, 0.0, 18.5, 11.8, -11.2),
    (-140.0, 0.0, 14.5, 9.8, -9.4),
]

# Stepped dorsal deck: flat-topped eight-point plate carrying the sockets.
DECK_RINGS = [
    (86.0, 0.0, 7.0, 13.2, 4.2),
    (52.0, 0.0, 12.5, 14.6, 5.5),
    (12.0, 0.0, 13.0, 16.8, 6.0),
    (-26.0, 0.0, 13.5, 17.2, 6.0),
    (-64.0, 0.0, 12.5, 16.6, 6.0),
    (-100.0, 0.0, 11.0, 15.0, 5.5),
    (-124.0, 0.0, 7.0, 13.0, 5.0),
]

# Raised armoured bow crown: sits on the forward hull and overlaps the deck.
CROWN_RINGS = [
    (142.0, 0.0, 1.6, 4.2, 0.4),
    (126.0, 0.0, 4.2, 8.2, 1.6),
    (106.0, 0.0, 6.6, 12.4, 2.4),
    (82.0, 0.0, 8.2, 16.6, 3.4),
    (62.0, 0.0, 8.0, 19.4, 4.4),
    (48.0, 0.0, 6.0, 18.6, 4.8),
]

# Ventral keel blade.
KEEL_RINGS = [
    (80.0, 0.0, 1.8, -6.5, -9.5),
    (44.0, 0.0, 3.6, -8.5, -14.8),
    (0.0, 0.0, 4.2, -10.5, -18.4),
    (-56.0, 0.0, 4.4, -11.0, -19.2),
    (-104.0, 0.0, 3.6, -10.2, -17.0),
    (-134.0, 0.0, 2.2, -8.8, -13.0),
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
    (64.0, 13.1, 1.3, 5.2, -0.6),
    (30.0, 17.0, 1.3, 5.6, -0.8),
    (-4.0, 20.2, 1.3, 5.2, -1.0),
    (-28.0, 21.9, 1.2, 4.4, -1.2),
]

CHEEK_RINGS = [
    (118.0, 4.9, 2.0, 4.6, -2.0),
    (104.0, 7.4, 2.5, 5.0, -3.2),
    (86.0, 10.2, 3.0, 4.8, -5.0),
    (66.0, 13.4, 3.0, 3.6, -6.0),
]

CHEEK_STRIP_RINGS = [
    (112.0, 8.3, 0.5, 2.0, 0.6),
    (86.0, 13.3, 0.5, 2.2, 0.8),
    (70.0, 15.9, 0.5, 2.0, 0.6),
]

FIN_RINGS = [
    (-64.0, 17.0, 0.8, 16.0, 6.0),
    (-84.0, 18.2, 0.9, 21.0, 6.5),
    (-104.0, 18.2, 0.8, 23.5, 6.0),
    (-122.0, 16.0, 0.6, 21.0, 5.0),
    (-133.0, 13.0, 0.45, 16.0, 4.0),
]

BEACON_RINGS = [
    (-120.0, 16.3, 0.55, 22.6, 20.6),
    (-110.0, 17.2, 0.55, 23.6, 21.6),
    (-102.0, 17.8, 0.5, 24.4, 22.6),
]

SOCKET_SPEC = {
    "small": (3.6, 2.8, 2.5),
    "medium": (5.6, 4.3, 3.9),
}

# Empty weapon sockets: 0-1 medium dorsal, 2-7 small dorsal, 8-9 small ventral.
# (name, x, y, facing, size); z surface is resolved from the deck / hull rings.
SOCKETS = [
    ("med_dorsal_fore", 0.0, 24.0, 1, "medium"),
    ("med_dorsal_aft", 0.0, -48.0, 1, "medium"),
    ("small_port_fore", -7.2, 40.0, 1, "small"),
    ("small_star_fore", 7.2, 40.0, 1, "small"),
    ("small_port_mid", -7.5, -10.0, 1, "small"),
    ("small_star_mid", 7.5, -10.0, 1, "small"),
    ("small_port_aft", -6.0, -86.0, 1, "small"),
    ("small_star_aft", 6.0, -86.0, 1, "small"),
    ("small_port_ventral", -8.8, -56.0, -1, "small"),
    ("small_star_ventral", 8.8, -56.0, -1, "small"),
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
    parts.append(loft_y(HULL_RINGS, HULL, kit.section8, 0.45, "hull_main"))
    parts.append(loft_y(KEEL_RINGS, PANEL, kit.section_spar, 0.3, "keel_blade"))
    parts.append(loft_y(DECK_RINGS, HULL, deck_section, 0.4, "dorsal_deck"))
    parts.append(slab(0.0, 34.0, 46.0, 2.6, 16.0, 2.2, PANEL,
                      profile=kit.section_spar, bevel=0.12,
                      name="deck_channel"))
    parts.append(slab(0.0, -38.0, -18.0, 5.4, 18.0, 2.4, LIGHT,
                      profile=deck_section, bevel=0.2, name="mid_hatch"))
    parts.append(loft_y([
        (-92.0, 0.0, 4.8, 16.0, 12.0),
        (-108.0, 0.0, 5.4, 15.4, 11.0),
        (-123.0, 0.0, 3.6, 14.0, 10.0),
    ], LIGHT, deck_section, 0.3, "aft_reactor_cap"))
    return parts


def bow_module():
    parts = []
    parts.append(loft_y(CROWN_RINGS, HULL, deck_section, 0.35, "bow_crown"))
    parts.append(loft_y([
        (102.0, 0.0, 6.0, 13.85, 11.7),
        (94.0, 0.0, 6.4, 15.25, 13.1),
        (86.0, 0.0, 6.8, 16.65, 14.5),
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


def aft_module():
    parts = []
    parts.append(loft_y([
        (-116.0, 0.0, 18.0, 11.4, -12.0),
        (-132.0, 0.0, 18.2, 10.4, -11.4),
        (-144.0, 0.0, 15.0, 8.2, -9.4),
    ], PANEL, kit.section8, 0.35, "engine_block"))

    parts += nozzle_parts("nozzle_center", 0.0, -0.8,
                          -136.0, -149.5, 4.8, 7.0, 12)
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts += nozzle_parts("nozzle_" + tag, side * 13.2, -0.6,
                              -136.0, -149.2, 3.3, 4.8, 8)

    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(FIN_RINGS, side), LIGHT,
                            kit.section_spar, 0.0, "aft_fin_" + tag))
        parts.append(loft_y(mirrored(BEACON_RINGS, side), ACCENT,
                            kit.section_spar, 0.0, "aft_beacon_" + tag))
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
        ("aft", aft_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Destroyer" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in SHIP_PALETTE.items()}
