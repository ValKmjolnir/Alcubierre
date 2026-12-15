"""Faceted corvette module vocabulary: compact low talon hull with swept wings.

Design statement -- compact, low, layered.  A 150 m low-profile lozenge hull
carries a flush prow beak, a wide flat armour deck, a broad low stepped
command block with a low orange visor, two short swept wing blades with tip
fins, and a six-bell octagonal stern group beneath a flush light engine cap.
Functional story: the prow beak and cheek strakes shield the bow, the wide
command block houses glazing and a low sensor dish without a tower, the deck
shoulders carry four empty weapon sockets flanking the block, two ventral
sockets sit either side of the keel blade, and the aft flanks shed heat
through stacked radiator vanes.  Forbidden: plain cuboids, smooth tubes,
vertical bridge towers, humps or a scaled-down destroyer wedge.  Visual event:
the orange prow band, bridge visor and wing-edge strips against layered
steel-blue plates and dark recesses.

All cross-sections are eight-point lofts (kit section8 / section_spar plus the
local hull_section and deck_section below).  Circular forms use eight segments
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

SHIP_PALETTE = {
    HULL: ((0.12, 0.22, 0.46), 0.62),
    PANEL: ((0.06, 0.09, 0.15), 0.75),
    LIGHT: ((0.36, 0.48, 0.66), 0.55),
    ACCENT: ((1.00, 0.52, 0.20), 0.35),
}

# Main hull stations: (y, cx, half_w, z_top, z_bot), local hull_section.
HULL_RINGS = [
    (68.0, 0.0, 2.2, 2.0, -1.6),
    (58.0, 0.0, 5.2, 4.2, -3.4),
    (44.0, 0.0, 8.6, 6.2, -4.6),
    (26.0, 0.0, 11.4, 7.8, -5.8),
    (6.0, 0.0, 14.2, 8.8, -6.8),
    (-16.0, 0.0, 15.4, 9.2, -7.4),
    (-38.0, 0.0, 15.4, 9.2, -7.6),
    (-54.0, 0.0, 14.0, 8.8, -7.2),
    (-64.0, 0.0, 11.4, 7.4, -6.2),
]

# Ventral keel blade: (y, cx, half_w, z_top, z_bot), section_spar.
KEEL_RINGS = [
    (58.0, 0.0, 0.9, -2.8, -4.4),
    (44.0, 0.0, 1.0, -4.0, -5.9),
    (26.0, 0.0, 1.8, -5.2, -7.8),
    (4.0, 0.0, 2.2, -6.2, -9.4),
    (-24.0, 0.0, 2.2, -6.8, -10.2),
    (-48.0, 0.0, 1.9, -6.6, -9.6),
    (-62.0, 0.0, 1.2, -6.0, -8.2),
]

# Wide low dorsal armour deck: (y, cx, half_w, z_top, z_bot), deck_section.
DECK_RINGS = [
    (42.0, 0.0, 4.6, 7.6, 4.0),
    (32.0, 0.0, 7.8, 8.9, 4.8),
    (18.0, 0.0, 10.8, 10.1, 5.6),
    (4.0, 0.0, 12.4, 10.6, 6.2),
    (-20.0, 0.0, 12.8, 10.6, 6.2),
    (-40.0, 0.0, 12.2, 10.2, 6.0),
    (-56.0, 0.0, 7.6, 9.2, 5.4),
]

# Low flush prow beak: (y, cx, half_w, z_top, z_bot), deck_section.
PROW_RINGS = [
    (75.0, 0.0, 1.2, 2.4, 0.4),
    (68.0, 0.0, 3.2, 3.5, 0.8),
    (58.0, 0.0, 5.4, 5.3, 1.6),
    (48.0, 0.0, 7.0, 7.2, 2.8),
    (40.0, 0.0, 7.4, 7.9, 4.0),
]

# Prow spine ridge: (y, cx, half_w, z_top, z_bot), section_spar.
PROW_SPINE = [
    (70.0, 0.0, 0.8, 3.3, 2.0),
    (62.0, 0.0, 1.3, 5.0, 3.2),
    (54.0, 0.0, 1.8, 6.6, 4.4),
    (46.0, 0.0, 2.2, 7.9, 5.6),
    (41.0, 0.0, 2.2, 8.5, 6.4),
]

# Orange visor band wrapping the forward crown slope.
PROW_VISOR = [
    (62.0, 0.0, 5.05, 4.9, 2.4),
    (57.0, 0.0, 5.9, 6.4, 2.8),
]

# Bow cheek strake per side (mirrored on -X), section_spar.
CHEEK_RINGS = [
    (54.0, 6.5, 1.1, 3.2, -2.4),
    (44.0, 9.3, 1.4, 3.8, -3.0),
    (32.0, 11.4, 1.5, 4.0, -3.4),
    (20.0, 13.3, 1.3, 3.6, -3.2),
]

CHEEK_STRIP = [
    (50.0, 9.15, 0.35, 1.5, 0.2),
    (38.0, 11.58, 0.35, 1.6, 0.3),
    (28.0, 13.53, 0.35, 1.5, 0.3),
]

# Flush wide command block tiers: (y, cx, half_w, z_top, z_bot).
CITADEL1 = [
    (22.0, 0.0, 4.4, 10.4, 9.2),
    (17.0, 0.0, 6.6, 11.4, 9.4),
    (8.0, 0.0, 8.0, 11.8, 9.4),
    (-4.0, 0.0, 8.0, 11.8, 9.4),
    (-12.0, 0.0, 5.8, 10.9, 9.4),
]

CITADEL2 = [
    (17.0, 0.0, 2.4, 11.7, 10.0),
    (12.0, 0.0, 4.0, 12.0, 10.0),
    (2.0, 0.0, 5.0, 12.3, 10.0),
    (-8.0, 0.0, 4.2, 11.8, 10.0),
]

CITADEL3 = [
    (5.0, 0.0, 1.6, 12.3, 11.2),
    (1.0, 0.0, 2.6, 12.7, 11.2),
    (-6.0, 0.0, 2.0, 12.4, 11.2),
]

# Low aft deck sensor rail per side (mirrored on -X), section_spar.
SENSOR_BLADE = [
    (-44.0, 6.2, 0.50, 10.6, 9.6),
    (-48.0, 6.0, 0.55, 11.0, 9.4),
    (-52.0, 5.6, 0.42, 10.8, 9.1),
]

WING_VENT = [
    (-20.0, 14.0, 0.80, 3.62, 3.1),
    (-30.0, 15.5, 0.90, 3.28, 2.75),
    (-39.0, 16.9, 0.70, 2.82, 2.32),
]

# Swept wing blade per side (mirrored on -X): (y, cx, half_w, z_top, z_bot).
WING_RINGS = [
    (-12.0, 12.6, 2.2, 2.8, -1.6),
    (-24.0, 14.0, 3.2, 2.6, -1.5),
    (-36.0, 16.0, 3.2, 2.2, -1.3),
    (-46.0, 17.6, 2.6, 1.8, -1.1),
    (-54.0, 18.4, 1.3, 1.4, -0.8),
]

WING_PLATE = [
    (-16.0, 13.3, 1.8, 3.45, 1.4),
    (-27.0, 15.0, 2.4, 3.15, 1.2),
    (-38.0, 16.7, 2.2, 2.65, 1.0),
    (-46.0, 17.8, 1.6, 2.2, 0.9),
]

WING_STRIP = [
    (-20.0, 16.4, 0.35, 2.2, 1.1),
    (-32.0, 18.4, 0.35, 2.0, 1.0),
    (-42.0, 19.5, 0.35, 1.7, 0.8),
    (-50.0, 19.9, 0.30, 1.4, 0.7),
]

TIP_FIN = [
    (-40.0, 18.2, 0.55, 3.2, 0.0),
    (-46.0, 18.4, 0.65, 6.4, 0.8),
    (-52.0, 18.3, 0.60, 8.2, 1.2),
    (-56.0, 18.1, 0.40, 7.0, 2.2),
]

TIP_CAP = [
    (-47.0, 18.38, 0.42, 6.85, 6.1),
    (-52.0, 18.30, 0.42, 8.45, 7.7),
]

ROOT_BELT = [
    (-10.0, 15.0, 1.1, 4.2, 1.6),
    (-22.0, 15.6, 1.2, 4.6, 1.6),
    (-34.0, 15.9, 1.1, 4.0, 1.4),
]

# Low stern engine cuff: (y, cx, half_w, z_top, z_bot), hull_section.
ENGINE_RINGS = [
    (-50.0, 0.0, 13.4, 8.4, -7.2),
    (-62.0, 0.0, 14.8, 8.4, -7.6),
    (-70.0, 0.0, 13.6, 7.4, -6.8),
]

# Flush light engine cap: (y, cx, half_w, z_top, z_bot), deck_section.
ENGINE_CAP = [
    (-53.0, 0.0, 7.4, 8.9, 7.0),
    (-62.0, 0.0, 7.2, 8.9, 7.0),
    (-68.0, 0.0, 5.8, 8.2, 6.4),
]

# Exhaust bells: (tag, x, z, y_attach, y_lip, r_throat, r_lip, segments).
BELLS = [
    ("nozzle_upper_port", -4.8, 4.0, -66.0, -74.45, 2.4, 3.2, 8),
    ("nozzle_upper_star", 4.8, 4.0, -66.0, -74.45, 2.4, 3.2, 8),
    ("nozzle_lower_port", -4.8, -4.0, -66.0, -74.45, 2.4, 3.2, 8),
    ("nozzle_lower_star", 4.8, -4.0, -66.0, -74.45, 2.4, 3.2, 8),
    ("nozzle_out_port", -11.0, -0.2, -66.0, -72.4, 1.7, 2.3, 8),
    ("nozzle_out_star", 11.0, -0.2, -66.0, -72.4, 1.7, 2.3, 8),
]

VANE_ROWS = (-5.4, -0.8, 3.8)

SOCKET_R_OUT = 3.0
SOCKET_R_IN = 2.2
SOCKET_R_CAP = 2.0
SOCKET_R_BASE = 3.5

# Empty weapon sockets: 0-4 dorsal, 5-6 ventral.  (name, x, y, facing).
SOCKETS = [
    ("s0_up_bow", 0.0, 30.0, 1),
    ("s1_up_port_mid", -5.5, -16.0, 1),
    ("s2_up_star_mid", 5.5, -16.0, 1),
    ("s3_up_port_aft", -5.4, -40.0, 1),
    ("s4_up_star_aft", 5.4, -40.0, 1),
    ("s5_down_port", -6.4, -8.0, -1),
    ("s6_down_star", 6.4, -8.0, -1),
]


def hull_section(half_w, top, bottom):
    """Eight-point hull section: chamfered crown, vertical flank, wide flat belly."""
    return [
        (half_w, -bottom * 0.42),
        (half_w * 0.92, top * 0.55),
        (half_w * 0.50, top),
        (-half_w * 0.50, top),
        (-half_w * 0.92, top * 0.55),
        (-half_w, -bottom * 0.42),
        (-half_w * 0.72, -bottom),
        (half_w * 0.72, -bottom),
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


def _ring_value(rings, y, index):
    """Linearly interpolate a ring field at y (tables run bow to stern)."""
    for i in range(len(rings) - 1):
        y0, y1 = rings[i][0], rings[i + 1][0]
        if y0 >= y >= y1:
            t = (y0 - y) / (y0 - y1)
            return rings[i][index] + (rings[i + 1][index] - rings[i][index]) * t
    row = rings[0] if y > rings[0][0] else rings[-1]
    return row[index]


def loft_y(rings, material, profile=kit.section8, bevel=0.2, name="body"):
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
    wall_t = round(r_lip * 0.15, 2)
    wall_l = round(r_lip * 0.13, 2)
    parts.append(nozzle_shell(x, z, y_attach, y_lip, r_throat, r_lip,
                              wall_t, wall_l, segments, tag + "_shell"))
    depth = r_lip * 0.55
    y_plug = y_lip + depth
    t = (y_plug - y_attach) / (y_lip - y_attach)
    r_tunnel = ((r_throat - wall_t)
                + ((r_lip - wall_l) - (r_throat - wall_t)) * t)
    r_plug = r_tunnel + 0.15
    parts.append(Part(tag + "_plug",
                      kit.bell(x, z, y_attach + 0.8, y_plug,
                               r_plug, r_plug, segments), PANEL, 0.0))
    y0 = y_lip - 0.55
    y1 = y_lip + 0.75
    r_out = r_lip + 0.55
    parts.append(Part(tag + "_lip",
                      kit.annulus(x, z, y0, y1, r_out, r_lip - 0.15, segments),
                      LIGHT, 0.0))
    parts.append(Part(tag + "_rim",
                      kit.annulus(x, z, y0 + 0.03, y0 + 0.1,
                                  r_out + 0.06, r_out - 0.02, segments),
                      ACCENT, 0.0))
    return parts


def socket_surface(y, facing):
    if facing > 0:
        return _ring_value(DECK_RINGS, y, 3)
    return _ring_value(HULL_RINGS, y, 4)


def hull_module():
    parts = []
    parts.append(loft_y(HULL_RINGS, HULL, hull_section, 0.22, "hull_main"))
    parts.append(loft_y(KEEL_RINGS, PANEL, kit.section_spar, 0.18,
                        "keel_blade"))
    parts.append(loft_y(DECK_RINGS, HULL, deck_section, 0.18, "dorsal_deck"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 9.15, 10.85, -8.0, 10.0, 0.9, 0.35, 0.7,
                              LIGHT, kit.section_spar, 0.08,
                              "deck_plate_" + tag))
        parts.append(sm.block(side * 9.1, 11.05, -6.5, 7.2, 0.5, 0.35, 0.25,
                              PANEL, kit.section_spar, 0.0,
                              "deck_slot_" + tag))
        parts.append(loft_y(mirrored(SENSOR_BLADE, side), LIGHT,
                            kit.section_spar, 0.08, "aft_blade_" + tag))
    parts.append(sm.block(0.0, 10.45, -34.0, -27.0, 3.8, 0.4, 0.75,
                          LIGHT, kit.section_spar, 0.1, "deck_hatch"))
    return parts


def bow_module():
    parts = []
    parts.append(loft_y(PROW_RINGS, HULL, deck_section, 0.16, "prow_crown"))
    parts.append(loft_y(PROW_SPINE, LIGHT, kit.section_spar, 0.1, "prow_spine"))
    parts.append(loft_y(PROW_VISOR, ACCENT, deck_section, 0.08, "prow_visor"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(CHEEK_RINGS, side), LIGHT,
                            kit.section_spar, 0.14, "bow_cheek_" + tag))
        parts.append(loft_y(mirrored(CHEEK_STRIP, side), ACCENT,
                            kit.section_spar, 0.0, "bow_strip_" + tag))
    return parts


def command_module():
    parts = []
    parts.append(loft_y(CITADEL1, HULL, deck_section, 0.16, "citadel_tier1"))
    parts.append(loft_y(CITADEL2, LIGHT, kit.section8, 0.14, "citadel_tier2"))
    parts.append(loft_y(CITADEL3, PANEL, kit.section8, 0.1, "citadel_tier3"))
    parts.append(sm.block(0.0, 11.5, 15.5, 17.35, 3.2, 0.55, 0.55,
                          ACCENT, kit.section_spar, 0.0, "bridge_visor"))
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.window((side * 7.98, -2.0, 10.6),
                               (side * 7.98, 6.0, 10.6),
                               half_w=0.22, half_t=0.35, material=ACCENT,
                               name="sponson_slit_" + tag))
    parts.append(sm.oct_disc(0.0, -2.0, 12.3, 12.95, 1.25, PANEL,
                             "sensor_base"))
    parts.append(sm.oct_disc(0.0, -2.0, 12.9, 13.15, 0.85, LIGHT,
                             "sensor_dish"))
    return parts


def wing_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft_y(mirrored(WING_RINGS, side), HULL,
                            kit.section_spar, 0.16, "wing_blade_" + tag))
        parts.append(loft_y(mirrored(WING_PLATE, side), LIGHT,
                            kit.section_spar, 0.12, "wing_plate_" + tag))
        parts.append(loft_y(mirrored(WING_STRIP, side), ACCENT,
                            kit.section_spar, 0.0, "wing_strip_" + tag))
        parts.append(loft_y(mirrored(TIP_FIN, side), LIGHT,
                            kit.section_spar, 0.1, "tip_fin_" + tag))
        parts.append(loft_y(mirrored(TIP_CAP, side), ACCENT,
                            kit.section_spar, 0.0, "tip_cap_" + tag))
        parts.append(loft_y(mirrored(ROOT_BELT, side), PANEL,
                            kit.section_spar, 0.1, "root_belt_" + tag))
        parts.append(loft_y(mirrored(WING_VENT, side), PANEL,
                            kit.section_spar, 0.06, "wing_vent_" + tag))
    return parts


def aft_module():
    parts = []
    parts.append(loft_y(ENGINE_RINGS, PANEL, hull_section, 0.18,
                        "engine_cuff"))
    parts.append(loft_y(ENGINE_CAP, LIGHT, deck_section, 0.1, "engine_cap"))
    parts.append(sm.block(0.0, 9.0, -64.0, -58.5, 2.6, 0.3, 0.5,
                          ACCENT, kit.section_spar, 0.0, "engine_slit"))
    for tag, x, z, y_attach, y_lip, r_throat, r_lip, segments in BELLS:
        parts += nozzle_parts(tag, x, z, y_attach, y_lip,
                              r_throat, r_lip, segments)
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        for i, zc in enumerate(VANE_ROWS):
            rings = [
                (-58.0, side * 16.1, 1.8, zc + 0.26, zc - 0.26),
                (-60.5, side * 16.2, 2.25, zc + 0.36, zc - 0.36),
                (-64.5, side * 16.2, 2.25, zc + 0.36, zc - 0.36),
                (-67.0, side * 16.1, 1.8, zc + 0.26, zc - 0.26),
            ]
            mat = LIGHT if i >= 1 else PANEL
            parts.append(loft_y(rings, mat, kit.section_spar, 0.12,
                                "rad_vane_%s_%d" % (tag, i)))
    return parts


def socket_module():
    parts = []
    for i, (name, x, y, facing) in enumerate(SOCKETS):
        zs = socket_surface(y, facing)
        b_a = min(zs - facing * 0.9, zs + facing * 0.35)
        b_b = max(zs - facing * 0.9, zs + facing * 0.35)
        parts.append(Part("socket_%d_base" % i,
                          kit.disc(x, y, b_a, b_b, SOCKET_R_BASE, 8),
                          PANEL, 0.0))
        r_a = min(zs - facing * 1.1, zs + facing * 1.15)
        r_b = max(zs - facing * 1.1, zs + facing * 1.15)
        parts.append(ring_z(x, y, r_a, r_b, SOCKET_R_OUT, SOCKET_R_IN,
                            LIGHT, 8, "socket_%d_ring" % i))
        c_a = min(zs - facing * 0.6, zs + facing * 0.55)
        c_b = max(zs - facing * 0.6, zs + facing * 0.55)
        parts.append(Part("socket_%d_cap" % i,
                          kit.disc(x, y, c_a, c_b, SOCKET_R_CAP, 8),
                          PANEL, 0.0))
    return parts


def all_modules():
    return [
        ("hull", hull_module()),
        ("bow", bow_module()),
        ("command", command_module()),
        ("wing", wing_module()),
        ("aft", aft_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Ship" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in SHIP_PALETTE.items()}
