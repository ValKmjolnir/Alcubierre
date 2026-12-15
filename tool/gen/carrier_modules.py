"""Carrier module vocabulary: 2000 m armoured flight-deck carrier.

Design statement -- broad, flat, deliberate.  A wide faceted flight deck spans
two deep hangar sponsons, a low stepped island pair rides the deck, and four
octagonal exhaust bells line the stern under flank radiator banks, so the
silhouette reads as a flat-top capital ship from every angle.  Functional
story: the deck carries twelve empty weapon sockets (four large up, two large
down, four small up, two small down), orange seam strips frame the landing
lanes, and both flanks open into recessed hangar mouths with bright lips,
vertical ribs and orange light bars.  Forbidden: plain cuboids, smooth tubes,
vertical command towers, vertical masts or spikes on the spine.  Visual
events: the twin orange deck lanes, the glowing hangar mouths on both flanks,
the low off-centre island pair with thin swept sensor blades, and the four
orange-rimmed stern bells.

Authored in Blender's frame -- bow +Y, up +Z (metres).  Every section is one
of kit's 8-point profiles (section8 / section_spar / the eight-point deck
section below); circular forms use 8 segments.  Add-on blocks sink into their
parent or stand proud, so no two parts share a coplanar overlapping face.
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

# Main hull core: (y, cx, half_w, z_top, z_bot), bow +Y, stern -Y (metres).
HULL_RINGS = [
    (985.0, 0.0, 14.0, 36.0, 8.0),
    (930.0, 0.0, 42.0, 36.0, 4.0),
    (840.0, 0.0, 74.0, 38.0, -6.0),
    (700.0, 0.0, 110.0, 40.0, -16.0),
    (500.0, 0.0, 140.0, 42.0, -28.0),
    (250.0, 0.0, 158.0, 44.0, -40.0),
    (0.0, 0.0, 166.0, 46.0, -48.0),
    (-300.0, 0.0, 166.0, 46.0, -48.0),
    (-600.0, 0.0, 158.0, 44.0, -46.0),
    (-800.0, 0.0, 142.0, 38.0, -38.0),
    (-900.0, 0.0, 114.0, 30.0, -26.0),
    (-945.0, 0.0, 86.0, 22.0, -18.0),
]

# Wide faceted flight deck: (y, cx, half_w, z_top, z_bot).
DECK_RINGS = [
    (1000.0, 0.0, 40.0, 48.0, 34.0),
    (930.0, 0.0, 128.0, 62.0, 26.0),
    (780.0, 0.0, 192.0, 72.0, 22.0),
    (560.0, 0.0, 220.0, 77.0, 18.0),
    (150.0, 0.0, 224.0, 79.0, 16.0),
    (-250.0, 0.0, 224.0, 79.0, 16.0),
    (-560.0, 0.0, 214.0, 75.0, 18.0),
    (-780.0, 0.0, 188.0, 69.0, 22.0),
    (-890.0, 0.0, 152.0, 60.0, 28.0),
]

# Ventral keel blade, embedded into the hull belly.
KEEL_RINGS = [
    (660.0, 0.0, 10.0, -14.0, -30.0),
    (480.0, 0.0, 18.0, -23.0, -48.0),
    (200.0, 0.0, 26.0, -36.0, -70.0),
    (-150.0, 0.0, 28.0, -42.0, -82.0),
    (-450.0, 0.0, 26.0, -40.0, -76.0),
    (-700.0, 0.0, 20.0, -34.0, -62.0),
    (-860.0, 0.0, 12.0, -28.0, -46.0),
]

HANGAR_RIBS = (256.0, 80.0, -96.0, -272.0, -450.0)
HANGAR_BAYS = ((238.0, 98.0), (62.0, -78.0), (-114.0, -254.0),
               (-290.0, -432.0))
HANGAR_STRIP_ROWS = ((19.0, 15.0), (-17.0, -21.0))

RAD_VANES = ((-33.0, LIGHT), (-18.0, PANEL), (-3.0, LIGHT), (12.0, PANEL))

NOZZLES = (
    ("nozzle_port_out", -108.0, -8.0),
    ("nozzle_port_in", -36.0, -8.0),
    ("nozzle_star_in", 36.0, -8.0),
    ("nozzle_star_out", 108.0, -8.0),
)
NOZZLE_Y_ATTACH = -920.0
NOZZLE_Y_LIP = -998.8
NOZZLE_R_THROAT = 20.0
NOZZLE_R_LIP = 28.5

VENTRAL_PAD_BOTTOM = -68.0

SOCKET_SPEC = {
    "large": (36.0, 27.0, 22.0),
    "small": (20.0, 15.0, 12.0),
}

# Empty weapon sockets: 0-3 large up, 4-5 large down, 6-9 small up,
# 10-11 small down.  (name, x, y, facing, size); z is the mounting surface.
SOCKETS = [
    ("large_port_fore", -110.0, 540.0, 1, "large"),
    ("large_star_fore", 100.0, 290.0, 1, "large"),
    ("large_port_aft", -124.0, -250.0, 1, "large"),
    ("large_star_aft", 116.0, -240.0, 1, "large"),
    ("large_port_ventral", -88.0, -40.0, -1, "large"),
    ("large_star_ventral", 88.0, -40.0, -1, "large"),
    ("small_port_fore", -120.0, 720.0, 1, "small"),
    ("small_star_fore", 120.0, 720.0, 1, "small"),
    ("small_port_aft", -108.0, -650.0, 1, "small"),
    ("small_star_aft", 108.0, -650.0, 1, "small"),
    ("small_port_ventral_fore", -56.0, 430.0, -1, "small"),
    ("small_star_ventral_aft", 56.0, -560.0, -1, "small"),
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
            return rings[i][index] + (rings[i + 1][index] - rings[i][index]) * t
    raise ValueError("y %.2f outside ring span" % y)


def deck_top(y):
    return _ring_value(DECK_RINGS, y, 3)


def deck_half(y):
    return _ring_value(DECK_RINGS, y, 2)


def hull_bottom(y):
    return _ring_value(HULL_RINGS, y, 4)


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


def nozzle_parts(tag, x, z):
    parts = []
    wall_t, wall_l = 2.6, 2.4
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
                      kit.bell(x, z, y_attach + 1.5, y_plug,
                               r_plug, r_plug, 8), PANEL, 0.0))
    y0, y1 = y_lip - 1.2, y_lip + 1.4
    r_out = r_lip + 1.5
    parts.append(Part(tag + "_lip",
                      kit.annulus(x, z, y0, y1, r_out, r_lip - 0.3, 8),
                      LIGHT, 0.0))
    parts.append(Part(tag + "_rim",
                      kit.annulus(x, z, y0 + 0.1, y0 + 0.45,
                                  r_out + 0.3, r_out - 0.1, 8),
                      ACCENT, 0.0))
    return parts


def hull_module():
    parts = []
    parts.append(loft_y(HULL_RINGS, HULL, kit.section8, 1.5, "hull_core"))
    parts.append(loft_y(KEEL_RINGS, PANEL, kit.section_spar, 0.8,
                        "keel_blade"))
    parts.append(loft_y(DECK_RINGS, HULL, deck_section, 1.4, "deck_flight"))
    return parts


def deck_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        stations = (640.0, 400.0, 120.0, -180.0, -420.0, -580.0, -700.0)
        rings = []
        for y in stations:
            cx = side * (0.88 * deck_half(y) - 24.0)
            zt = deck_top(y) + 2.8
            zb = deck_top(y) - 7.0
            rings.append((y, cx, 13.0, zt, zb))
        parts.append(loft_y(rings, LIGHT, kit.section_spar, 0.7,
                            "deck_strake_" + tag))

        seam = []
        for y in (680.0, 250.0, -200.0, -620.0):
            seam.append((y, side * 29.0, 3.4,
                         deck_top(y) + 1.8, deck_top(y) - 2.2))
        parts.append(loft_y(seam, ACCENT, kit.section_spar, 0.0,
                            "deck_seam_" + tag))

    for y, half_x, tag in ((625.0, 118.0, "fore"), (-560.0, 112.0, "aft")):
        z = deck_top(y) + 1.0
        parts.append(spar((-half_x, y, z), (half_x, y, z),
                          (3.0, 2.4, 1.4), (3.0, 2.4, 1.4), ACCENT,
                          name="deck_seam_cross_" + tag))

    for tag, cx, half_w, ys in (("fore", 82.0, 40.0, (470.0, 410.0, 350.0)),
                                 ("aft", -78.0, 38.0, (-360.0, -420.0, -480.0))):
        rings = [(y, cx, half_w, deck_top(y) + 1.5, deck_top(y) - 3.5)
                 for y in ys]
        parts.append(loft_y(rings, PANEL, deck_section, 0.5,
                            "deck_elev_" + tag))

    bow_rings = [(985.0, 22.0), (940.0, 40.0), (895.0, 52.0)]
    parts.append(loft_y([
        (y, 0.0, hw, deck_top(y) + 1.6, deck_top(y) - 5.0)
        for y, hw in bow_rings
    ], LIGHT, deck_section, 0.5, "deck_bow_plate"))
    return parts


def island_module():
    parts = []
    parts.append(sm.block(104.0, 86.0, -140.0, 200.0, 48.0, 18.0, 16.0,
                          HULL, kit.section_spar, 1.2, "island_main_base"))
    parts.append(sm.block(110.0, 100.0, -90.0, 150.0, 34.0, 20.0, 6.0,
                          LIGHT, kit.section_spar, 1.0, "island_main_tier2"))
    parts.append(sm.block(114.0, 118.0, -40.0, 95.0, 22.0, 14.0, 6.0,
                          PANEL, kit.section_spar, 0.8, "island_main_tier3"))
    parts.append(spar((88.0, 150.5, 107.0), (132.0, 150.5, 107.0),
                      (2.8, 3.8, 3.8), (2.8, 3.8, 3.8), ACCENT,
                      name="island_main_visor"))
    parts.append(spar((144.6, -70.0, 104.0), (144.6, 120.0, 104.0),
                      (2.4, 2.6, 2.6), (2.4, 2.6, 2.6), ACCENT,
                      name="island_main_strip"))

    parts.append(sm.block(-130.0, 82.0, -110.0, 40.0, 26.0, 16.0, 12.0,
                          HULL, kit.section_spar, 1.0, "island_sec_base"))
    parts.append(sm.block(-132.0, 98.0, -80.0, 0.0, 18.0, 18.0, 6.0,
                          LIGHT, kit.section_spar, 0.8, "island_sec_tier2"))
    parts.append(spar((-150.6, -65.0, 102.0), (-150.6, -15.0, 102.0),
                      (2.0, 2.2, 2.2), (2.0, 2.2, 2.2), ACCENT,
                      name="island_sec_strip"))

    parts.append(loft_y([
        (92.0, 114.0, 2.0, 134.0, 126.0),
        (45.0, 114.0, 2.8, 140.0, 126.0),
        (0.0, 114.0, 2.5, 138.0, 126.0),
        (-36.0, 114.0, 1.8, 135.0, 128.0),
    ], LIGHT, kit.section_spar, 0.3, "island_sensor_blade_main"))
    parts.append(loft_y([
        (-8.0, -132.0, 1.6, 121.0, 112.0),
        (-30.0, -132.0, 2.2, 125.0, 112.0),
        (-55.0, -132.0, 1.8, 123.0, 113.0),
        (-74.0, -132.0, 1.2, 120.0, 114.0),
    ], PANEL, kit.section_spar, 0.3, "island_sensor_blade_sec"))
    return parts


def hangar_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 160.0, -4.0, -500.0, 300.0, 34.0,
                              56.0, 64.0, HULL, kit.section8, 1.1,
                              "hangar_body_" + tag))
        parts.append(sm.block(side * 194.5, -4.0, -456.0, 256.0, 4.0,
                              27.0, 27.0, PANEL, kit.section_spar, 0.0,
                              "hangar_mouth_" + tag))
        parts.append(sm.block(side * 196.5, 31.0, -462.0, 262.0, 8.5,
                              10.0, 10.0, LIGHT, kit.section_spar, 0.6,
                              "hangar_lip_top_" + tag))
        parts.append(sm.block(side * 196.5, -35.0, -462.0, 262.0, 8.5,
                              10.0, 10.0, LIGHT, kit.section_spar, 0.6,
                              "hangar_lip_bot_" + tag))
        for i, yc in enumerate(HANGAR_RIBS):
            parts.append(sm.block(side * 199.0, -6.0, yc - 8.0, yc + 8.0,
                                  7.0, 40.0, 40.0, LIGHT,
                                  kit.section_spar, 0.45,
                                  "hangar_rib_%s_%d" % (tag, i)))
        for bi, (y0, y1) in enumerate(HANGAR_BAYS):
            for ri, (zt, zb) in enumerate(HANGAR_STRIP_ROWS):
                parts.append(loft_y([
                    (y0, side * 199.9, 2.3, zt, zb),
                    (y1, side * 199.9, 2.3, zt, zb),
                ], ACCENT, kit.section_spar, 0.0,
                    "hangar_light_%s_%d_%d" % (tag, bi, ri)))
    return parts


def radiator_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 152.0, -10.0, -850.0, -520.0, 10.0,
                              26.0, 26.0, PANEL, kit.section_spar, 0.6,
                              "rad_root_" + tag))
        for i, (zc, mat) in enumerate(RAD_VANES):
            rings = [
                (-544.0, side * 186.0, 30.0, zc + 4.8, zc - 4.8),
                (-710.0, side * 188.0, 30.0, zc + 4.8, zc - 4.8),
                (-846.0, side * 184.0, 26.0, zc + 4.4, zc - 4.4),
            ]
            parts.append(loft_y(rings, mat, kit.section_spar, 0.3,
                                "rad_vane_%s_%d" % (tag, i)))
        parts.append(sm.block(side * 219.0, -9.0, -548.0, -532.0, 5.0,
                              29.0, 29.0, LIGHT, kit.section_spar, 0.4,
                              "rad_post_fore_" + tag))
        parts.append(sm.block(side * 219.0, -9.0, -852.0, -836.0, 5.0,
                              29.0, 29.0, LIGHT, kit.section_spar, 0.4,
                              "rad_post_aft_" + tag))
        parts.append(sm.block(side * 219.0, 18.0, -840.0, -550.0, 5.0,
                              4.0, 4.0, LIGHT, kit.section_spar, 0.4,
                              "rad_bar_top_" + tag))
        parts.append(sm.block(side * 219.0, -36.0, -840.0, -550.0, 5.0,
                              4.0, 4.0, LIGHT, kit.section_spar, 0.4,
                              "rad_bar_bot_" + tag))
        parts.append(loft_y([
            (-600.0, side * 224.0, 2.5, 21.0, 15.0),
            (-700.0, side * 224.0, 2.5, 21.0, 15.0),
        ], ACCENT, kit.section_spar, 0.0, "rad_accent_" + tag))
    return parts


def engine_module():
    parts = []
    parts.append(loft_y([
        (-760.0, 0.0, 132.0, 30.0, -44.0),
        (-850.0, 0.0, 146.0, 26.0, -48.0),
        (-930.0, 0.0, 138.0, 22.0, -44.0),
        (-965.0, 0.0, 118.0, 14.0, -38.0),
    ], PANEL, kit.section8, 1.2, "engine_block"))
    parts.append(sm.block(0.0, 31.0, -835.0, -772.0, 42.0, 7.0, 7.0,
                          LIGHT, kit.section_spar, 0.6, "reactor_cap"))
    for tag, x, z in NOZZLES:
        parts += nozzle_parts(tag, x, z)
    return parts


def socket_surface(x, y, facing, cls):
    if facing > 0:
        return deck_top(y)
    if cls == "large":
        return VENTRAL_PAD_BOTTOM
    return hull_bottom(y)


def socket_module():
    parts = []
    for i, (name, x, y, facing, cls) in enumerate(SOCKETS):
        r_out, r_in, r_cap = SOCKET_SPEC[cls]
        zs = socket_surface(x, y, facing, cls)
        base = zs - facing * 4.5
        top = zs + facing * 3.5
        z0, z1 = min(base, top), max(base, top)
        parts.append(ring_z(x, y, z0, z1, r_out, r_in, LIGHT, 8,
                            "socket_%d_ring" % i))
        c_in = zs - facing * 1.8
        c_out = zs + facing * 1.6
        c0, c1 = min(c_in, c_out), max(c_in, c_out)
        parts.append(Part("socket_%d_cap" % i,
                          kit.disc(x, y, c0, c1, r_cap, 8), PANEL, 0.0))
    return parts


def ventral_pads_module():
    parts = []
    for side, tag in ((1.0, "star"), (-1.0, "port")):
        parts.append(sm.block(side * 88.0, -50.0, -130.0, 70.0, 68.0,
                              22.0, 18.0, HULL, kit.section8, 0.9,
                              "ventral_pad_" + tag))
    return parts


def all_modules():
    return [
        ("hull", hull_module()),
        ("deck", deck_module()),
        ("islands", island_module()),
        ("hangars", hangar_module()),
        ("radiators", radiator_module()),
        ("engines", engine_module()),
        ("ventral", ventral_pads_module()),
        ("sockets", socket_module()),
    ]


def make_materials():
    return {key: kit.material("Carrier" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in CARRIER_PALETTE.items()}
