"""Faceted cruiser module vocabulary: broad-shouldered hull with twin-segment bow.

Design statement -- broad, layered, resolute.  A wide-shouldered armoured hull
steps from a twin-segment wedge bow through a flush three-tier command deck to
an aft reactor block carried on four octagonal bells.  Functional story: flank
bastions mount the medium sockets inside raised octagonal collars, stepped
deck tiers house the command glazing and sensor dish, swept flank blades shade
the aft radiator banks, and four recessed bells power the hull.  Forbidden:
plain cuboids, smooth tubes, bridge towers or vertical spikes.  Visual beat:
an orange citadel visor, restrained flank light slits and orange bell rims
against steel-blue plates and near-black recesses.

All cross-sections are eight-point kit lofts (section8 / section_spar).
Circular forms use at most eight segments (collars, discs and bells).
Add-on blocks sink into their parent or stand proud; the builder checks each
pair of parts for coplanar overlap.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

CRUISER_PALETTE = {
    HULL: ((0.12, 0.22, 0.46), 0.62),
    PANEL: ((0.06, 0.09, 0.15), 0.75),
    LIGHT: ((0.36, 0.48, 0.66), 0.55),
    ACCENT: ((1.00, 0.52, 0.20), 0.35),
}

# Main hull stations: (y, half_w, top, bottom), eight-point section8.
HULL_MAIN = [
    (248.0, 3.0, 3.0, 3.0),
    (226.0, 9.0, 8.0, 7.0),
    (186.0, 16.0, 13.0, 11.0),
    (130.0, 24.0, 18.0, 15.0),
    (62.0, 33.0, 23.0, 19.0),
    (0.0, 41.0, 27.0, 22.0),
    (-70.0, 46.0, 29.0, 23.0),
    (-135.0, 46.0, 28.0, 23.0),
    (-185.0, 41.0, 25.0, 21.0),
    (-212.0, 37.0, 22.0, 19.0),
]

# Bow deck stations: (y, half_w, top) in section8; bottom is carried hidden.
BOW_DECK = [
    (247.0, 1.6, 3.2),
    (230.0, 4.6, 8.8),
    (204.0, 8.0, 13.2),
    (166.0, 12.5, 17.8),
    (132.0, 16.0, 21.2),
    (108.0, 17.5, 22.0),
]

# Flank bastion stations: (y, cx, half_w, top, bottom) in section8.
SHOULDER = [
    (8.0, 35.0, 9.0, 23.0, 18.0),
    (-16.0, 38.5, 13.0, 29.0, 20.0),
    (-52.0, 39.5, 15.0, 30.0, 21.0),
    (-96.0, 39.5, 15.0, 30.0, 21.0),
    (-124.0, 38.0, 13.0, 27.5, 19.5),
    (-142.0, 34.5, 8.5, 21.0, 16.0),
]

SHOULDER_CX = 39.5
SHOULDER_TOP = 30.0
SHOULDER_PLATE_X = 52.4

MOUNT_RADII = {
    "medium": (8.6, 6.35, 6.05),
    "small": (5.0, 3.65, 3.45),
}
MOUNT_DEPTH = {
    "medium": (4.5, 1.6, 0.4, 0.65),
    "small": (3.5, 1.3, 0.3, 0.55),
}


def _lerp_row(table, y):
    for i in range(len(table) - 1):
        y0, y1 = table[i][0], table[i + 1][0]
        if y0 >= y >= y1:
            t = (y0 - y) / (y0 - y1)
            return tuple(table[i][k] + (table[i + 1][k] - table[i][k]) * t
                         for k in range(1, len(table[i])))
    row = table[0] if y > table[0][0] else table[-1]
    return tuple(row[1:])


def hull_half(y):
    return _lerp_row(HULL_MAIN, y)[0]


def hull_top(y):
    return _lerp_row(HULL_MAIN, y)[1]


def hull_bottom(y):
    return _lerp_row(HULL_MAIN, y)[2]


def deck_top(y):
    return _lerp_row(BOW_DECK, y)[1]


def shoulder_params(y):
    cx, hw, top, bottom = _lerp_row(SHOULDER, y)
    return cx, hw, top, bottom


def shoulder_top(y):
    return shoulder_params(y)[2]


SOCKETS = [
    ("s0_med_up_port_aft", -SHOULDER_CX, -68.0, SHOULDER_TOP, 1, "medium"),
    ("s1_med_up_star_aft", SHOULDER_CX, -68.0, SHOULDER_TOP, 1, "medium"),
    ("s2_med_up_port_deck", -11.0, -160.0, hull_top(-160.0), 1, "medium"),
    ("s3_med_up_star_deck", 11.0, -160.0, hull_top(-160.0), 1, "medium"),
    ("s4_med_down_port", -13.5, -45.0, -hull_bottom(-45.0), -1, "medium"),
    ("s5_med_down_star", 13.5, -45.0, -hull_bottom(-45.0), -1, "medium"),
    ("s6_small_up_bow", 0.0, 158.0, deck_top(158.0), 1, "small"),
    ("s7_small_up_prow", 0.0, 188.0, deck_top(188.0), 1, "small"),
    ("s8_small_up_port", -shoulder_params(-36.0)[0], -36.0,
     shoulder_top(-36.0), 1, "small"),
    ("s9_small_up_star", shoulder_params(-36.0)[0], -36.0,
     shoulder_top(-36.0), 1, "small"),
    ("s10_small_down_fore_port", -7.5, 96.0, -hull_bottom(96.0), -1, "small"),
    ("s11_small_down_fore_star", 7.5, 96.0, -hull_bottom(96.0), -1, "small"),
]


def loft8(rings, material, profile=kit.section_spar, chamfer=0.12, name="body"):
    """Eight-point loft along Y.  Each ring is (y, cx, cz, half_w, top, bottom)."""
    sections = []
    for y, cx, cz, hw, top, bottom in rings:
        pts = [(cx + x, cz + z) for x, z in profile(hw, top, bottom)]
        sections.append((y, pts))
    return Part(name, kit.loft(sections), material, chamfer)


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
    y0 = y_lip - 0.6
    y1 = y_lip + 0.8
    r_out = r_lip + 0.7
    parts.append(Part(tag + "_lip",
                      kit.annulus(x, z, y0, y1, r_out, r_lip - 0.15, segments),
                      LIGHT, 0.0))
    parts.append(Part(tag + "_rim",
                      kit.annulus(x, z, y0 + 0.04, y0 + 0.16,
                                  r_out + 0.08, r_out - 0.02, segments),
                      ACCENT, 0.0))
    return parts


def hull_module():
    parts = []
    main = [(y, 0.0, 0.0, hw, top, bottom)
            for y, hw, top, bottom in HULL_MAIN]
    parts.append(loft8(main, HULL, profile=kit.section8, chamfer=0.26,
                       name="hull_main"))

    parts.append(loft8([
        (-202.0, 0.0, -19.0, 2.2, 2.8, 2.8),
        (-156.0, 0.0, -21.0, 3.0, 3.5, 3.5),
        (-62.0, 0.0, -22.0, 3.4, 3.9, 3.9),
        (0.0, 0.0, -21.0, 3.0, 3.7, 3.7),
        (50.0, 0.0, -18.0, 2.0, 3.0, 3.0),
    ], PANEL, chamfer=0.1, name="keel"))

    deck = [(y, 0.0, 0.0, hw, top, 12.0) for y, hw, top in BOW_DECK]
    parts.append(loft8(deck, HULL, profile=kit.section8, chamfer=0.16,
                       name="bow_deck"))

    parts.append(loft8([
        (-172.0, 0.0, 22.0, 9.5, 8.5, 8.0),
        (-184.0, 0.0, 22.0, 12.5, 10.0, 8.5),
        (-206.0, 0.0, 22.0, 10.5, 8.5, 8.0),
    ], HULL, profile=kit.section8, chamfer=0.14, name="aft_housing"))
    return parts


def bow_module():
    parts = []
    cheek = [
        (90.0, 27.5, 7.5, 3.2, 6.5, 6.0),
        (130.0, 21.5, 8.0, 3.0, 5.8, 5.5),
        (170.0, 17.0, 7.0, 2.6, 5.0, 4.8),
        (200.0, 12.5, 6.0, 2.0, 4.2, 4.0),
        (222.0, 7.8, 4.5, 1.4, 3.0, 2.8),
    ]
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        rings = [(y, side * cx, cz, hw, top, bottom)
                 for y, cx, cz, hw, top, bottom in cheek]
        parts.append(loft8(rings, LIGHT, chamfer=0.1,
                           name="bow_cheek_" + tag))
        parts.append(sm.window((side * 30.1, 92.0, 8.5),
                               (side * 24.4, 128.0, 9.6),
                               half_w=0.7, half_t=1.1, material=ACCENT,
                               name="bow_brow_" + tag))
    parts.append(sm.block(0.0, 16.9, 169.0, 175.0, 4.0, 0.8, 1.2,
                          ACCENT, kit.section_spar, 0.0, "bow_visor"))
    return parts


def shoulder_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        rings = [(y, side * cx, 0.0, hw, top, bottom)
                 for y, cx, hw, top, bottom in SHOULDER]
        parts.append(loft8(rings, HULL, profile=kit.section8, chamfer=0.24,
                           name="shoulder_body_" + tag))
        parts.append(sm.block(side * SHOULDER_PLATE_X, 4.0, -112.0, -12.0,
                              3.2, 14.0, 15.0, LIGHT,
                              bevel=0.1, name="shoulder_plate_" + tag))
        parts.append(sm.window((side * 55.3, -92.0, 4.0),
                               (side * 55.3, -36.0, 4.0),
                               half_w=0.9, half_t=1.3, material=ACCENT,
                               name="shoulder_slit_" + tag))
        parts.append(sm.block(side * SHOULDER_CX, 29.5, -28.0, -14.0,
                              9.5, 3.6, 3.4, PANEL,
                              bevel=0.1, name="shoulder_cap_" + tag))
        plate_rings = []
        for y, cz, top, bottom, hw in (
                (16.0, 2.0, 10.0, 11.0, 2.6),
                (40.0, 2.0, 10.6, 11.2, 2.6),
                (68.0, 2.0, 9.6, 10.6, 2.4),
                (86.0, 1.5, 7.6, 8.4, 1.8)):
            plate_rings.append((y, side * (hull_half(y) - 0.2), cz, hw,
                                top, bottom))
        parts.append(loft8(plate_rings, LIGHT, chamfer=0.1,
                           name="fore_plate_" + tag))
        rib_rings = []
        for y, cz, top, bottom, hw in (
                (26.0, 2.0, 5.0, 5.4, 1.2),
                (48.0, 2.0, 5.2, 5.4, 1.2),
                (70.0, 2.0, 4.6, 5.0, 1.1)):
            rib_rings.append((y, side * (hull_half(y) + 1.6), cz, hw,
                              top, bottom))
        parts.append(loft8(rib_rings, PANEL, chamfer=0.06,
                           name="fore_rib_" + tag))
    return parts


def command_module():
    parts = []
    parts.append(loft8([
        (54.0, 0.0, 23.5, 10.5, 4.6, 6.0),
        (14.0, 0.0, 26.5, 14.5, 6.0, 6.5),
        (-40.0, 0.0, 27.5, 16.0, 6.4, 6.5),
        (-96.0, 0.0, 27.5, 15.5, 6.4, 6.5),
        (-146.0, 0.0, 26.0, 11.5, 5.6, 6.5),
    ], HULL, profile=kit.section8, chamfer=0.22, name="mid_deck"))

    parts.append(loft8([
        (18.0, 0.0, 31.5, 7.6, 4.4, 5.0),
        (-6.0, 0.0, 32.0, 9.6, 4.8, 5.0),
        (-46.0, 0.0, 32.0, 9.6, 4.8, 5.0),
        (-72.0, 0.0, 31.0, 7.4, 4.0, 5.0),
    ], LIGHT, profile=kit.section8, chamfer=0.16, name="citadel_1"))

    parts.append(loft8([
        (-18.0, 0.0, 33.5, 5.0, 3.6, 4.0),
        (-30.0, 0.0, 35.0, 6.4, 4.4, 4.0),
        (-56.0, 0.0, 35.0, 6.4, 4.4, 4.0),
        (-68.0, 0.0, 34.0, 4.8, 3.4, 4.0),
    ], PANEL, profile=kit.section8, chamfer=0.14, name="citadel_2"))

    parts.append(loft8([
        (-28.0, 0.0, 39.0, 2.6, 1.6, 2.0),
        (-36.0, 0.0, 39.2, 3.6, 1.8, 2.0),
        (-52.0, 0.0, 39.2, 3.6, 1.8, 2.0),
        (-60.0, 0.0, 39.0, 2.4, 1.4, 2.0),
    ], LIGHT, profile=kit.section8, chamfer=0.1, name="spine_cap"))

    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 11.3, 32.5, -52.0, -8.0, 2.4, 3.8, 4.0,
                              PANEL, bevel=0.12,
                              name="citadel_side_" + tag))
        parts.append(sm.window((side * 13.7, -46.0, 33.8),
                               (side * 13.7, -14.0, 33.8),
                               half_w=0.6, half_t=0.8, material=ACCENT,
                               name="citadel_slit_" + tag))

    parts.append(sm.block(0.0, 34.2, 16.8, 19.4, 4.6, 1.0, 1.0,
                          ACCENT, kit.section_spar, 0.0, "citadel_visor"))

    parts.append(sm.oct_disc(3.0, 38.0, 28.6, 30.2, 2.7, PANEL,
                             "sensor_base"))
    parts.append(sm.oct_disc(3.0, 38.0, 29.9, 31.0, 2.0, LIGHT,
                             "sensor_dish"))
    return parts


def aft_module():
    parts = []
    parts.append(loft8([
        (-190.0, 0.0, 0.0, 33.0, 21.0, 18.0),
        (-212.0, 0.0, 0.0, 35.0, 22.0, 19.0),
        (-236.0, 0.0, 0.0, 33.0, 20.5, 18.0),
        (-243.0, 0.0, 0.0, 28.0, 17.0, 15.0),
    ], PANEL, profile=kit.section8, chamfer=0.16, name="engine_block"))

    parts.append(sm.block(0.0, 30.5, -200.0, -182.0, 6.5, 2.6, 3.0,
                          PANEL, bevel=0.1, name="aft_cap"))
    parts.append(sm.block(0.0, 33.0, -196.0, -186.0, 1.8, 0.7, 0.7,
                          ACCENT, kit.section_spar, 0.0, "aft_slit"))

    parts += nozzle_parts("nozzle_port", -14.0, 0.0, -236.0, -252.0,
                          7.4, 10.2, 8)
    parts += nozzle_parts("nozzle_star", 14.0, 0.0, -236.0, -252.0,
                          7.4, 10.2, 8)

    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft8([
            (-186.0, side * 30.0, -1.0, 6.0, 9.5, 8.5),
            (-204.0, side * 32.0, -1.0, 8.0, 12.0, 11.0),
            (-228.0, side * 32.0, -1.0, 8.0, 12.0, 11.0),
            (-238.0, side * 31.0, -1.0, 6.0, 9.0, 8.0),
        ], HULL, profile=kit.section8, chamfer=0.18,
            name="engine_pod_" + tag))
        parts += nozzle_parts("nozzle_pod_" + tag, side * 31.5, -1.0,
                              -234.0, -251.0, 4.9, 6.8, 8)
        parts.append(loft8([
            (-88.0, side * 42.0, 27.0, 2.0, 9.0, 7.5),
            (-118.0, side * 45.0, 28.0, 2.2, 11.0, 7.5),
            (-148.0, side * 48.5, 28.5, 2.0, 10.0, 7.0),
            (-174.0, side * 50.5, 27.5, 1.6, 7.5, 5.5),
            (-194.0, side * 50.0, 25.5, 1.0, 4.0, 2.8),
        ], LIGHT, profile=kit.section8, chamfer=0.06,
            name="flank_blade_" + tag))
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
        ("shoulder", shoulder_module()),
        ("command", command_module()),
        ("aft", aft_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Cruiser" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in CRUISER_PALETTE.items()}
