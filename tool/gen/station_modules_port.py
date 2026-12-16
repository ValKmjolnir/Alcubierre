"""Station main module: capital ship port (port).

An outboard, open-space mooring pier for capital ships (supercarrier / titan
class).  Unlike the small-ship harbour collars and clamp berths built into the
two hulls, capital ships can be longer than the station itself, so the berth
here is an open anchorage off the station: a long mooring spine with mooring
arms and fender pads along one side, fuel/cargo umbilical arms, a boarding
tower, transfer gantry and approach guidance.  The outboard side, top and
both ends of the berthed hull stay completely open; nothing forms an
enclosing hoop or frame around the ship.

The module is keyed into the outer flank of the hub bow dock drum on the
station's starboard quarter and runs outward along +X, clear of the +Y bow
harbour and its approach lane and clear of the starboard lateral small-ship
berth.  Authored in world station coordinates; the registry places it with
zero offset.  Every shell uses 8-point sections, round elements use at most
8 sides, and add-on blocks either sink into their parent or stand proud.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

SPINE_Y = 10.0
MOORING_X = (31.0, 42.5, 54.0, 65.5, 77.0, 88.5)
UTILITY_X = (36.75, 48.25, 71.25, 82.75)
BOARDING_X = 59.75
SPINE_NODES = (28.6, 31.0, 36.75, 42.5, 48.25, 54.0, 59.75, 65.5, 71.25,
               77.0, 82.75, 88.5, 91.3)


def xblock(x0, x1, cy, cz, half_w, top, bottom, material, bevel=0.02,
           name="port_block"):
    length = x1 - x0
    verts, faces = kit.pod(0.0, 0.0, -length * 0.5, length * 0.5,
                           half_w, top, bottom, end_scale=0.94, pinch=0.04,
                           profile=kit.section_spar)
    base_x = (x0 + x1) * 0.5
    verts = [(ly + base_x, lx + cy, lz + cz) for lx, ly, lz in verts]
    return Part(name, (verts, faces), material, bevel)


def z_drum(cx, cy, z0, z1, r0, r1, material, segments=8, bevel=0.0,
           name="port_drum"):
    verts = []
    for z, r in ((z0, r0), (z1, r1)):
        for i in range(segments):
            a = 2.0 * math.pi * i / segments
            verts.append((cx + r * math.cos(a), cy + r * math.sin(a), z))
    return Part(name, (verts, kit._loft_faces(2, segments)), material, bevel)


def strut(name, p0, p1, s0, s1, material, bevel=0.0):
    return Part(name, kit.strut(p0, p1, s0, s1, kit.section_spar),
                material, bevel)


def window_x(y_face, x0, x1, z, half_t=0.12, name="port_window"):
    return sm.window((x0, y_face, z), (x1, y_face, z),
                     half_w=0.04, half_t=half_t, name=name)


def window_y(x_face, y0, y1, z, half_t=0.12, name="port_window"):
    return sm.window((x_face, y0, z), (x_face, y1, z),
                     half_w=0.04, half_t=half_t, name=name)


def y_plug(name, x, z, y0, y1, radius, material):
    return Part(name, kit.bell(x, z, y0, y1, radius, radius, 8),
                material, 0.0)


def y_ring(name, x, z, y0, y1, r_out, r_in, material):
    return Part(name, kit.annulus(x, z, y0, y1, r_out, r_in, 8),
                material, 0.0)


# --------------------------------------------------------------- bridge --

def bridge_module():
    """Access bridge from the hub bow dock drum out to the pier head."""
    parts = []
    parts.append(xblock(12.05, 21.60, 9.40, -0.64, 0.82, 0.78, 0.80, HULL,
                        bevel=0.03, name="bridge_corridor"))
    parts.append(xblock(13.70, 21.20, 9.40, 0.28, 0.60, 0.26, 0.24, LIGHT,
                        bevel=0.02, name="bridge_roof"))
    for i, (x0, x1) in enumerate(((14.20, 15.40), (15.80, 17.00),
                                  (17.40, 18.60), (19.00, 20.20))):
        parts.append(xblock(x0, x1, 9.40, 0.555, 0.06, 0.04, 0.055,
                            ACCENT, bevel=0.0, name="bridge_roof_dash_%d" % i))
    for side, y in ((-1.0, 8.58), (1.0, 10.22)):
        parts.append(window_x(y, 13.40, 20.40, -0.35, half_t=0.11,
                              name="bridge_side_strip_%d" % side))
    parts.append(sm.beam([(12.15, 9.40, -1.90), (14.60, 9.40, -1.28)],
                         0.20, 0.18, 0.16, [1.0, 0.80], PANEL,
                         bevel=0.0, name="bridge_under_strut"))
    return parts


# ----------------------------------------------------------------- head --

def service_tank(cx, cy, body_mat, cap_mat, tag):
    parts = [
        z_drum(cx, cy, 1.22, 2.55, 0.40, 0.40, body_mat,
               name="head_tank_%s" % tag),
        z_drum(cx, cy, 2.50, 2.85, 0.40, 0.24, cap_mat,
               name="head_tank_cap_%s" % tag),
        z_drum(cx, cy, 2.82, 2.98, 0.24, 0.12, ACCENT,
               name="head_tank_vent_%s" % tag),
        z_drum(cx, cy, 1.62, 1.82, 0.44, 0.44, PANEL,
               name="head_tank_band_%s" % tag),
    ]
    return parts


def head_module():
    """Pier head: stepped terminal deck, control tower, gantry and tanks."""
    parts = []
    parts.append(xblock(21.00, 27.80, 10.00, -0.15, 2.45, 1.05, 1.35, HULL,
                        bevel=0.045, name="head_hull"))
    parts.append(xblock(21.60, 27.20, 10.00, 0.95, 1.95, 0.42, 0.32, LIGHT,
                        bevel=0.03, name="head_deck"))
    parts.append(xblock(21.65, 27.15, 7.57, -0.32, 0.09, 0.62, 0.70,
                        PANEL, bevel=0.015, name="head_belt_in"))
    parts.append(xblock(21.65, 27.15, 12.43, -0.32, 0.09, 0.62, 0.70,
                        PANEL, bevel=0.015, name="head_belt_out"))
    parts.append(xblock(22.00, 27.00, 10.00, -1.62, 1.75, 0.22, 0.26,
                        PANEL, bevel=0.02, name="head_keel"))

    parts.append(sm.block(22.45, 2.00, 7.95, 9.25, 1.35, 0.95, 1.20,
                          HULL, bevel=0.03, name="head_tower_0"))
    parts.append(sm.block(22.55, 2.95, 8.20, 9.00, 1.05, 0.55, 0.50,
                          LIGHT, bevel=0.02, name="head_tower_1"))
    parts.append(sm.block(22.60, 3.42, 8.38, 8.82, 0.72, 0.32, 0.28,
                          PANEL, bevel=0.015, name="head_tower_2"))
    parts.append(sm.oct_disc(22.10, 8.60, 3.45, 3.82, 0.36, LIGHT,
                             name="head_dish"))
    parts.append(sm.mast((22.95, 8.55, 3.62), (23.10, 8.50, 4.60), 0.055,
                         PANEL, "head_mast"))
    parts.append(sm.mast((21.70, 8.30, 3.35), (21.62, 8.15, 4.05), 0.045,
                         LIGHT, "head_mast_b"))
    parts.append(window_x(9.25, 21.35, 23.55, 2.35, half_t=0.13,
                          name="head_visor_0"))
    parts.append(window_x(9.00, 21.75, 23.35, 3.05, half_t=0.11,
                          name="head_visor_1"))
    parts.append(window_x(8.82, 22.05, 23.15, 3.45, half_t=0.09,
                          name="head_visor_2"))
    parts.append(window_y(23.80, 8.05, 8.95, 2.25, half_t=0.12,
                          name="head_side_win_0"))
    parts.append(window_y(23.60, 8.32, 8.88, 3.05, half_t=0.11,
                          name="head_side_win_1"))

    for tag, y0, y1 in (("a", 8.20, 8.52), ("b", 11.40, 11.72)):
        parts.append(sm.block(26.10, 2.25, y0, y1, 0.34, 1.05, 1.05,
                              HULL, bevel=0.025,
                              name="head_gantry_post_" + tag))
    parts.append(sm.block(26.10, 3.38, 7.86, 12.00, 0.30, 0.24, 0.22,
                          LIGHT, bevel=0.02, name="head_gantry_beam"))
    parts.append(sm.block(26.10, 3.62, 11.70, 11.92, 0.16, 0.05, 0.05,
                          ACCENT, bevel=0.0, name="head_gantry_tip"))
    parts.append(sm.block(26.10, 3.08, 9.70, 10.40, 0.42, 0.34, 0.34,
                          PANEL, bevel=0.0, name="head_gantry_trolley"))
    parts.append(sm.mast((26.10, 10.05, 2.80), (26.10, 10.05, 2.12), 0.08,
                         PANEL, "head_gantry_cable"))
    parts.append(sm.block(26.10, 1.92, 9.72, 10.38, 0.44, 0.26, 0.24,
                          LIGHT, bevel=0.02, name="head_gantry_cradle"))
    parts.append(sm.block(26.10, 1.64, 9.86, 10.24, 0.22, 0.07, 0.06,
                          ACCENT, bevel=0.0, name="head_gantry_marker"))

    parts += service_tank(24.45, 11.35, LIGHT, HULL, "a")
    parts += service_tank(24.45, 10.35, PANEL, HULL, "b")

    parts.append(xblock(24.92, 26.80, 10.05, 1.385, 0.075, 0.04, 0.055,
                        ACCENT, bevel=0.0, name="head_guide_long"))
    parts.append(sm.block(25.55, 1.377, 8.95, 11.20, 0.075, 0.04, 0.055,
                          ACCENT, bevel=0.0, name="head_guide_cross"))

    for i, (x, y) in enumerate(((21.95, 11.55), (24.30, 8.45),
                                (26.95, 8.90), (26.95, 11.30))):
        parts.append(sm.block(x, 1.72, y - 0.13, y + 0.13, 0.13, 0.33, 0.40,
                              LIGHT, bevel=0.0,
                              name="head_post_%d" % i))
        parts.append(sm.block(x, 2.08, y - 0.09, y + 0.09, 0.09, 0.10, 0.08,
                              ACCENT, bevel=0.0,
                              name="head_post_tip_%d" % i))
    return parts


# ---------------------------------------------------------------- spine --

def spine_module():
    """Long mooring spine: stepped girder, top deck, open under-truss."""
    parts = []
    parts.append(xblock(24.40, 92.40, SPINE_Y, 0.00, 0.85, 0.75, 0.85,
                        HULL, bevel=0.035, name="spine_girder"))
    parts.append(xblock(26.90, 91.60, SPINE_Y, 0.78, 0.66, 0.14, 0.20,
                        LIGHT, bevel=0.02, name="spine_deck"))
    parts.append(xblock(26.60, 91.40, SPINE_Y, -1.45, 0.30, 0.22, 0.26,
                        PANEL, bevel=0.0, name="spine_lower_chord"))

    for i, x in enumerate(SPINE_NODES):
        parts.append(sm.beam([(x, SPINE_Y, -0.82), (x, SPINE_Y, -1.28)],
                             0.12, 0.12, 0.10, [1.0, 1.0], PANEL,
                             bevel=0.0, name="spine_hanger_%d" % i))
    for i in range(len(SPINE_NODES) - 1):
        x0, x1 = SPINE_NODES[i], SPINE_NODES[i + 1]
        if i % 2 == 0:
            pts = [(x0, SPINE_Y, -0.82), (x1, SPINE_Y, -1.28)]
            hw, tp, bt = 0.110, 0.110, 0.090
        else:
            pts = [(x0, SPINE_Y, -1.28), (x1, SPINE_Y, -0.82)]
            hw, tp, bt = 0.096, 0.102, 0.084
        parts.append(sm.beam(pts, hw, tp, bt, [1.0, 1.0], PANEL,
                             bevel=0.0, name="spine_diag_%d" % i))

    for i, x in enumerate((28.6, 91.3)):
        parts.append(xblock(x - 0.34, x + 0.34, SPINE_Y, -0.02, 1.02, 0.72,
                            0.95, LIGHT if i == 0 else PANEL, bevel=0.0,
                            name="spine_end_collar_%d" % i))
    return parts


# -------------------------------------------------------------- mooring --

def mooring_module():
    """Six mooring stations: arms, big fender pads, warning bars, beacons."""
    parts = []
    for i, x in enumerate(MOORING_X):
        pad_mat = PANEL if i % 2 == 0 else HULL
        parts.append(xblock(x - 0.78, x + 0.78, SPINE_Y, -0.04, 1.26, 0.80,
                            1.05, HULL, bevel=0.03,
                            name="moor_node_%d" % i))
        parts.append(xblock(x - 0.45, x + 0.45, 11.02, 0.74, 0.16, 0.11,
                            0.11, LIGHT, bevel=0.015,
                            name="moor_shoulder_%d" % i))
        parts.append(sm.block(x, 0.08, 11.20, 11.31, 0.14, 0.44, 0.44,
                              ACCENT, bevel=0.0,
                              name="moor_index_%d" % i))
        parts.append(sm.block(x, 0.00, 10.95, 12.72, 0.52, 0.46, 0.44,
                              LIGHT, bevel=0.025,
                              name="moor_arm_%d" % i))
        parts.append(sm.beam([(x, 11.05, -0.98), (x, 12.40, -0.28)],
                             0.17, 0.16, 0.14, [1.0, 0.80], PANEL,
                             bevel=0.0, name="moor_brace_lo_%d" % i))
        parts.append(sm.beam([(x, 11.08, 0.66), (x, 12.48, 0.37)],
                             0.13, 0.12, 0.11, [1.0, 0.75], PANEL,
                             bevel=0.0, name="moor_brace_hi_%d" % i))
        parts.append(sm.block(x, 0.00, 12.60, 13.10, 0.92, 1.55, 1.55,
                              pad_mat, bevel=0.025,
                              name="moor_pad_%d" % i))
        parts.append(sm.block(x, 1.60, 12.68, 13.02, 0.80, 0.16, 0.12,
                              LIGHT, bevel=0.0,
                              name="moor_pad_cap_top_%d" % i))
        parts.append(sm.block(x, -1.60, 12.68, 13.02, 0.80, 0.12, 0.16,
                              LIGHT, bevel=0.0,
                              name="moor_pad_cap_bot_%d" % i))
        parts.append(sm.block(x, 0.90, 13.04, 13.16, 0.56, 0.13, 0.12,
                              ACCENT, bevel=0.0,
                              name="moor_warn_hi_%d" % i))
        parts.append(sm.block(x, -0.92, 13.04, 13.16, 0.56, 0.13, 0.12,
                              ACCENT, bevel=0.0,
                              name="moor_warn_lo_%d" % i))
        parts.append(sm.block(x, 1.47, 10.85, 11.11, 0.12, 0.78, 0.80,
                              LIGHT, bevel=0.0,
                              name="moor_mast_%d" % i))
        parts.append(sm.block(x, 2.31, 10.88, 11.08, 0.10, 0.12, 0.10,
                              ACCENT, bevel=0.0,
                              name="moor_beacon_%d" % i))
    return parts


# ------------------------------------------------------------ utilities --

def utilities_module():
    """Four umbilical stations: bent fuel/cargo arms with coupling rings."""
    parts = []
    for i, x in enumerate(UTILITY_X):
        node_mat = PANEL if i % 2 == 0 else HULL
        parts.append(xblock(x - 0.62, x + 0.62, SPINE_Y, -0.03, 1.14, 0.72,
                            0.98, node_mat, bevel=0.025,
                            name="util_node_%d" % i))
        parts.append(xblock(x - 0.36, x + 0.36, 11.06, 0.54, 0.14, 0.11,
                            0.11, LIGHT, bevel=0.015,
                            name="util_plate_%d" % i))
        parts.append(sm.beam([(x, 10.72, 0.52), (x, 11.78, 1.62),
                              (x, 12.82, 1.32)],
                             0.19, 0.17, 0.15, [1.0, 0.85, 0.68], LIGHT,
                             bevel=0.0, name="util_arm_hi_%d" % i))
        parts.append(sm.block(x, 1.34, 12.74, 12.98, 0.40, 0.38, 0.36,
                              PANEL, bevel=0.015,
                              name="util_head_hi_%d" % i))
        parts.append(y_ring("util_ring_hi_%d" % i, x, 1.34, 12.92, 13.14,
                            0.37, 0.23, ACCENT))
        parts.append(y_plug("util_plug_hi_%d" % i, x, 1.34, 12.90, 13.06,
                            0.18, PANEL))
        parts.append(sm.block(x, -0.88, 10.95, 12.80, 0.26, 0.30, 0.26,
                              HULL, bevel=0.02,
                              name="util_arm_lo_%d" % i))
        parts.append(sm.block(x, -0.88, 12.72, 12.98, 0.32, 0.30, 0.28,
                              PANEL, bevel=0.015,
                              name="util_head_lo_%d" % i))
        parts.append(y_ring("util_ring_lo_%d" % i, x, -0.88, 12.92, 13.10,
                            0.28, 0.20, ACCENT))
        parts.append(y_plug("util_plug_lo_%d" % i, x, -0.88, 12.90, 13.06,
                            0.15, PANEL))
    return parts


# ------------------------------------------------------------- boarding --

def boarding_module():
    """Boarding tower with an enclosed gangway to a capital-ship airlock."""
    x = BOARDING_X
    parts = []
    parts.append(xblock(x - 0.95, x + 0.95, SPINE_Y, -0.04, 1.32, 0.76,
                        1.02, HULL, bevel=0.03, name="board_base"))
    parts.append(xblock(x - 0.55, x + 0.55, 11.10, 0.70, 0.18, 0.11, 0.11,
                        LIGHT, bevel=0.015, name="board_base_cap"))
    parts.append(sm.block(x, 1.72, 9.70, 11.02, 0.60, 1.25, 1.05,
                          HULL, bevel=0.03, name="board_tower_0"))
    parts.append(sm.block(x, 2.95, 9.85, 10.86, 0.48, 0.58, 0.52,
                          LIGHT, bevel=0.02, name="board_tower_1"))
    parts.append(sm.block(x, 3.45, 10.02, 10.68, 0.34, 0.26, 0.22,
                          PANEL, bevel=0.015, name="board_tower_2"))
    parts.append(sm.oct_disc(x - 0.12, 10.32, 3.42, 3.80, 0.32, LIGHT,
                             name="board_dish"))
    parts.append(sm.mast((x + 0.22, 10.36, 3.58), (x + 0.30, 10.46, 4.55),
                         0.055, PANEL, "board_mast"))
    parts.append(window_x(11.02, x - 0.45, x + 0.45, 2.35, half_t=0.13,
                          name="board_visor_0"))
    parts.append(window_x(10.86, x - 0.34, x + 0.34, 3.10, half_t=0.10,
                          name="board_visor_1"))
    for side, xf in ((-1.0, x - 0.60), (1.0, x + 0.60)):
        parts.append(window_y(xf, 9.92, 10.82, 2.25, half_t=0.12,
                              name="board_side_win_%d" % side))
    parts.append(sm.block(x, 1.55, 10.90, 13.12, 0.40, 0.50, 0.44,
                          LIGHT, bevel=0.025, name="board_gangway"))
    parts.append(sm.block(x, 2.08, 11.15, 12.92, 0.32, 0.14, 0.12,
                          PANEL, bevel=0.015, name="board_gangway_roof"))
    for i, y0 in enumerate((11.45, 12.30)):
        parts.append(sm.block(x, 1.57, y0, y0 + 0.14, 0.45, 0.44, 0.42,
                              ACCENT, bevel=0.0,
                              name="board_gangway_band_%d" % i))
    parts.append(sm.block(x, 1.55, 12.95, 13.14, 0.46, 0.56, 0.50,
                          PANEL, bevel=0.02, name="board_airlock"))
    parts.append(window_x(13.14, x - 0.30, x + 0.30, 1.62, half_t=0.10,
                          name="board_airlock_strip"))
    return parts


# -------------------------------------------------------------- guidance --

def guidance_module():
    """Runway guide strip, threshold bars and the far-end approach pylon."""
    parts = []
    parts.append(xblock(27.40, 91.00, 10.50, 0.935, 0.090, 0.04, 0.055,
                        ACCENT, bevel=0.0, name="guide_spine_strip"))
    for i, x0 in enumerate((28.00, 89.85)):
        parts.append(xblock(x0, x0 + 0.22, SPINE_Y, 0.935, 0.55, 0.04, 0.055,
                            ACCENT, bevel=0.0,
                            name="guide_threshold_%d" % i))

    x = 91.02
    parts.append(sm.block(x, 0.60, 9.05, 10.95, 0.52, 1.10, 1.30,
                          HULL, bevel=0.03, name="guide_pylon_base"))
    parts.append(sm.block(x, 2.35, 9.80, 10.20, 0.22, 0.85, 0.90,
                          LIGHT, bevel=0.0, name="guide_pylon_mast"))
    parts.append(sm.block(x, 3.30, 9.84, 10.16, 0.17, 0.14, 0.16,
                          ACCENT, bevel=0.0, name="guide_pylon_lamp"))
    parts.append(sm.block(x, 2.70, 10.10, 10.50, 0.12, 0.12, 0.12,
                          PANEL, bevel=0.0, name="guide_pylon_arm"))
    parts.append(sm.block(x, 2.82, 10.40, 10.56, 0.09, 0.10, 0.08,
                          ACCENT, bevel=0.0, name="guide_pylon_arm_lamp"))
    return parts


def all_modules():
    return [
        ("bridge", bridge_module()),
        ("head", head_module()),
        ("spine", spine_module()),
        ("mooring", mooring_module()),
        ("utilities", utilities_module()),
        ("boarding", boarding_module()),
        ("guidance", guidance_module()),
    ]


MODULE_INFO = {
    "name": "port",
    "title": "capital ship port",
    "part_prefix": "port_",
    "transform": {
        "flip_y": False,
        "centre": False,
        "offset": (0.0, 0.0, 0.0),
    },
    "anchor": (12.60, 9.40, -0.64),
    "connections": [
        "access bridge keyed into the outer flank of the hub bow dock drum at world x 12.05..21.6, y 8.58..10.22, z -1.44..0.14",
        "pier head platform meets the access bridge at x 21.0..21.6 and carries the mooring spine from x 24.4",
    ],
    "description": "outboard open-space capital ship port on the station's starboard quarter: dock-flank access bridge, stepped pier head with control tower/gantry/tanks, 67-unit mooring spine with open under-truss, six mooring stations with fender pads, four umbilical stations, a boarding tower with enclosed gangway, and runway/threshold guidance with a far-end approach pylon.",
    "sub_notes": {
        "bridge": "access bridge from the hub bow dock drum outer flank (x 12.05..21.6) with roof cap, orange roof dashes, orange side strips and an underside strut.",
        "head": "stepped pier head (x 21.0..27.8, y 7.55..12.45): lofted base hull and upper deck, side belts and under keel, three-tier control tower with dish/masts/visors, transfer gantry with beam/trolley/cradle, twin service tanks, orange deck T guide and four corner beacon posts.",
        "spine": "67-unit mooring spine (x 24.4..92.4) on y 10.0: lofted girder, top deck, lower truss chord with 13 hangers and 12 alternating diagonals, end collars.",
        "mooring": "six mooring stations at x 31.0/42.5/54.0/65.5/77.0/88.5 (span 57.5): node block, arm with upper/lower braces, 1.84 x 3.10 fender pad ending at y 13.10 (orange warning bars to y 13.16), shoulder plate, orange index stripe and beacon mast.",
        "utilities": "four umbilical stations at x 36.75/48.25/71.25/82.75: collar node, bent upper cargo arm with 8-sided coupling head/plug/orange ring, lower fuel arm with coupling head/plug/orange ring.",
        "boarding": "central boarding tower at x 59.75 with three tiers, dish/mast, orange visors and side windows, plus an enclosed gangway with roof, two orange bands and an airlock head at y 13.14.",
        "guidance": "spine-top orange runway strip, two threshold bars and the far-end approach pylon (x 91.02) with mast, side arm and orange lamps.",
    },
}
