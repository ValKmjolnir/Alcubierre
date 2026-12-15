"""Faceted corvette module vocabulary: layered arrowhead hull with empty sockets.

Design statement -- crisp, layered, purposeful.  Three large armoured volumes
stepped from a chisel bow to a wide powerplant read as one fast escort hull.
Functional story: the bow carries flush command glazing and forward sockets,
the shoulder blocks mount side armour with flush sensor sockets, and the aft
block frames three recessed octagonal exhaust bells and radiator vanes.
Forbidden: plain cuboids, smooth tubes or any vertical command tower.  Visual
beat: orange bow visor and flank strips against stepped steel-blue plates,
with three dark bells ringed in orange at the stern.

All cross-sections are eight-point kit lofts (section8 / section_spar).
Circular forms use at most twelve segments (eight for collars, discs and the
outer bells).  Add-on blocks sink into their parent or stand proud; the builder
checks each pair of parts for coplanar overlap.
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

MOUNT_RADIUS = 2.8

# Empty weapon sockets: (name, x, y, z_surface, facing) -- 0-4 dorsal, 5-6 ventral.
SOCKETS = [
    ("s0_bow", 0.0, 38.0, 8.0, 1),
    ("s1_mid", 0.0, 2.0, 11.8, 1),
    ("s2_aft", 0.0, -40.0, 11.27, 1),
    ("s3_port", -12.6, -6.0, 7.5, 1),
    ("s4_star", 12.6, -6.0, 7.5, 1),
    ("s5_port", -3.4, 34.0, -6.42, -1),
    ("s6_star", 3.4, 34.0, -6.42, -1),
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
    wall_t, wall_l = 0.85, 0.7
    parts.append(nozzle_shell(x, z, y_attach, y_lip, r_throat, r_lip,
                              wall_t, wall_l, segments, tag + "_shell"))
    y_plug = y_lip + 2.9
    t = (y_plug - y_attach) / (y_lip - y_attach)
    r_tunnel = ((r_throat - wall_t)
                + ((r_lip - wall_l) - (r_throat - wall_t)) * t)
    r_plug = r_tunnel + 0.12
    parts.append(Part(tag + "_plug",
                      kit.bell(x, z, y_attach + 0.45, y_plug,
                               r_plug, r_plug, segments), PANEL, 0.0))
    y0, y1 = y_lip - 0.45, y_lip + 0.55
    r_out = r_lip + 0.45
    parts.append(Part(tag + "_lip",
                      kit.annulus(x, z, y0, y1, r_out, r_lip - 0.12, segments),
                      LIGHT, 0.0))
    parts.append(Part(tag + "_rim",
                      kit.annulus(x, z, y0 + 0.01, y0 + 0.08,
                                  r_out + 0.08, r_out - 0.02, segments),
                      ACCENT, 0.0))
    return parts


def hull_module():
    parts = []
    parts.append(loft8([
        (74.5, 0.0, 0.0, 1.4, 1.1, 1.3),
        (65.0, 0.0, 0.0, 4.2, 3.4, 3.2),
        (50.0, 0.0, 0.0, 7.8, 5.6, 5.0),
        (32.0, 0.0, 0.0, 11.6, 7.8, 6.6),
        (8.0, 0.0, 0.0, 15.4, 9.6, 7.9),
        (-18.0, 0.0, 0.0, 17.0, 10.2, 8.6),
        (-44.0, 0.0, 0.0, 16.2, 10.0, 8.8),
        (-60.0, 0.0, 0.0, 13.6, 9.2, 8.6),
        (-69.0, 0.0, 0.0, 11.2, 8.2, 8.0),
    ], HULL, profile=kit.section8, chamfer=0.22, name="hull_main"))

    parts.append(loft8([
        (-56.0, 0.0, -8.2, 1.4, 2.2, 1.4),
        (-44.0, 0.0, -8.2, 2.6, 2.8, 2.0),
        (-20.0, 0.0, -8.2, 3.0, 3.2, 3.0),
        (4.0, 0.0, -8.2, 2.6, 2.8, 2.6),
        (18.0, 0.0, -8.2, 1.4, 1.8, 1.6),
    ], PANEL, chamfer=0.0, name="keel"))

    parts.append(loft8([
        (20.0, 0.0, 0.0, 5.6, 8.8, 7.4),
        (30.0, 0.0, 0.0, 6.0, 8.7, 7.0),
        (44.0, 0.0, 0.0, 5.0, 7.5, 5.6),
        (54.0, 0.0, 0.0, 3.2, 6.6, 5.0),
        (60.0, 0.0, 0.0, 1.8, 5.0, 3.7),
    ], HULL, chamfer=0.0, name="bow_deck"))

    parts.append(loft8([
        (22.0, 0.0, 0.0, 5.6, 9.6, 7.8),
        (8.0, 0.0, 0.0, 7.4, 10.7, 8.6),
        (-12.0, 0.0, 0.0, 7.6, 11.1, 9.0),
        (-26.0, 0.0, 0.0, 6.0, 10.7, 9.0),
    ], HULL, chamfer=0.0, name="mid_deck"))

    parts.append(loft8([
        (14.0, 0.0, 0.0, 4.0, 10.9, 9.7),
        (4.0, 0.0, 0.0, 6.0, 11.8, 10.3),
        (-12.0, 0.0, 0.0, 6.2, 11.9, 10.5),
        (-22.0, 0.0, 0.0, 4.4, 11.2, 10.0),
    ], LIGHT, chamfer=0.0, name="mid_citadel"))

    parts.append(sm.block(0.0, 11.75, -17.0, -7.0, 3.0, 0.75, 0.9,
                          PANEL, kit.section_spar, 0.0, "mid_cap"))

    parts.append(loft8([
        (-28.0, 0.0, 0.0, 5.8, 10.8, 9.2),
        (-42.0, 0.0, 0.0, 6.4, 10.8, 9.3),
        (-56.0, 0.0, 0.0, 5.4, 10.2, 9.0),
        (-64.0, 0.0, 0.0, 4.0, 9.4, 8.4),
    ], HULL, chamfer=0.0, name="aft_deck"))

    parts.append(loft8([
        (-30.0, 0.0, 0.0, 4.6, 11.25, 10.2),
        (-38.0, 0.0, 0.0, 5.8, 11.35, 10.2),
        (-46.0, 0.0, 0.0, 5.0, 11.05, 10.0),
    ], LIGHT, chamfer=0.0, name="aft_plate"))
    return parts


def bow_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft8([
            (32.0, side * 9.6, 2.0, 2.6, 3.2, 3.0),
            (44.0, side * 8.4, 1.6, 2.2, 2.8, 2.6),
            (56.0, side * 6.2, 1.0, 1.6, 2.2, 2.0),
            (62.0, side * 4.4, 0.6, 1.1, 1.5, 1.4),
        ], LIGHT, chamfer=0.0, name="bow_cheek_" + tag))
        parts.append(loft8([
            (38.0, side * 11.15, 1.5, 0.55, 0.9, 0.9),
            (45.0, side * 10.29, 1.5, 0.55, 0.9, 0.9),
        ], ACCENT, chamfer=0.0, name="bow_strip_" + tag))
    parts.append(sm.block(0.0, 6.95, 46.2, 49.2, 2.2, 0.5, 0.6,
                          ACCENT, kit.section_spar, 0.0, "bow_visor"))
    return parts


def shoulder_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft8([
            (26.0, side * 10.8, 1.2, 2.2, 3.2, 3.0),
            (14.0, side * 12.4, 1.5, 4.2, 4.4, 4.0),
            (-4.0, side * 12.6, 1.8, 5.6, 5.0, 4.6),
            (-24.0, side * 12.8, 1.8, 5.7, 5.0, 4.8),
            (-40.0, side * 13.0, 1.4, 4.8, 4.2, 4.2),
            (-48.0, side * 10.2, 1.0, 3.0, 3.4, 3.4),
        ], HULL, chamfer=0.2, name="shoulder_body_" + tag))
        parts.append(loft8([
            (20.0, side * 12.0, 5.8, 2.4, 0.9, 1.5),
            (8.0, side * 12.4, 6.55, 4.4, 0.85, 1.5),
            (-6.0, side * 12.6, 6.65, 5.2, 0.85, 1.5),
            (-26.0, side * 12.6, 6.45, 5.0, 0.85, 1.5),
            (-38.0, side * 12.2, 5.7, 3.2, 0.8, 1.3),
        ], LIGHT, chamfer=0.0, name="shoulder_cap_" + tag))
        parts.append(loft8([
            (8.0, side * 16.93, 2.0, 0.55, 0.9, 0.9),
            (-4.0, side * 18.0, 2.0, 0.55, 0.9, 0.9),
            (-24.0, side * 18.3, 2.0, 0.55, 0.9, 0.9),
            (-36.0, side * 17.78, 2.0, 0.55, 0.9, 0.9),
        ], ACCENT, chamfer=0.0, name="shoulder_strip_" + tag))
        parts.append(loft8([
            (-16.0, side * 12.8, 6.9, 1.6, 0.7, 0.9),
            (-24.0, side * 12.7, 6.6, 1.9, 0.7, 0.9),
            (-31.0, side * 12.4, 6.3, 1.5, 0.6, 0.8),
        ], PANEL, chamfer=0.0, name="shoulder_vent_" + tag))
    return parts


def aft_module():
    parts = []
    parts.append(loft8([
        (-58.0, 0.0, 0.2, 11.4, 7.8, 7.6),
        (-67.0, 0.0, 0.2, 11.5, 7.9, 7.5),
        (-73.0, 0.0, 0.3, 10.6, 6.9, 6.6),
    ], PANEL, chamfer=0.0, name="engine_block"))

    parts += nozzle_parts("nozzle_center", 0.0, 0.3,
                          -69.5, -76.1, 2.9, 4.6, 12)
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts += nozzle_parts("nozzle_" + tag, side * 8.3, 0.3,
                              -69.5, -75.6, 2.0, 3.1, 8)

    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(loft8([
            (-36.0, side * 10.0, 8.6, 0.45, 2.4, 4.0),
            (-46.0, side * 10.4, 9.6, 0.5, 5.2, 4.6),
            (-58.0, side * 10.4, 9.2, 0.5, 4.6, 4.4),
            (-67.0, side * 9.6, 8.2, 0.4, 3.0, 3.6),
        ], LIGHT, chamfer=0.0, name="fin_" + tag))
        parts.append(loft8([
            (-66.0, side * 12.2, 4.0, 2.6, 0.30, 0.30),
            (-58.0, side * 13.2, 4.2, 3.4, 0.32, 0.32),
            (-50.0, side * 13.6, 4.2, 3.0, 0.30, 0.30),
        ], LIGHT, chamfer=0.0, name="rad_upper_" + tag))
        parts.append(loft8([
            (-66.0, side * 12.2, 2.2, 2.4, 0.28, 0.28),
            (-58.0, side * 13.2, 2.2, 3.2, 0.30, 0.30),
            (-50.0, side * 13.6, 2.2, 2.8, 0.28, 0.28),
        ], PANEL, chamfer=0.0, name="rad_lower_" + tag))
    return parts


def socket_module():
    parts = []
    for i, (name, x, y, zs, up) in enumerate(SOCKETS):
        base = zs - up * 1.2
        top = zs + up * 1.25
        z0, z1 = min(base, top), max(base, top)
        parts.append(ring_z(x, y, z0, z1, MOUNT_RADIUS, 2.05, LIGHT,
                          8, "socket_%d_ring" % i))
        c_in = zs - up * 0.45
        c_out = zs + up * 0.55
        c0, c1 = min(c_in, c_out), max(c_in, c_out)
        parts.append(Part("socket_%d_cap" % i,
                          kit.disc(x, y, c0, c1, 1.9, 8), PANEL, 0.0))
    return parts


def all_modules():
    return [
        ("hull", hull_module()),
        ("bow", bow_module()),
        ("shoulder", shoulder_module()),
        ("aft", aft_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Ship" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in SHIP_PALETTE.items()}
