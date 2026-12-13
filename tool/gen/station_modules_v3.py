"""station v3: dumbbell body, bold outriggers.

Forward and aft blocks are horizontal frustums; a narrow neck joins them, so
the main silhouette is a dumbbell rather than a ship hull.  Both end faces
carry large octagonal docking collars.  The port wing, starboard boom and
radiator banks are deliberately oversized.  All sections are 8-point; circular
parts use at most 8 segments.  Coplanar add-on faces are checked by the builder.
"""

import math

import kit

import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

BELT = sm.belt
BLOCK = sm.block
BEAM = sm.beam
HULL_LOFT = sm.hull
OCT_RING = sm.oct_ring
OCT_DISC = sm.oct_disc
MAST = sm.mast
WINDOW = sm.window


def forward_module():
    parts = []
    parts.append(HULL_LOFT([
        (3.20, 2.40, 2.30, 2.50),
        (4.50, 3.00, 2.80, 3.00),
        (6.40, 3.80, 3.30, 3.50),
        (8.60, 4.40, 3.80, 4.00),
        (10.40, 4.40, 3.80, 4.00),
    ], name="front_block"))
    parts.append(BELT(9.92, 10.30, 4.40, 3.80, 4.00, over=1.035,
                      material=LIGHT, name="front_face_belt"))

    parts += [
        sm.block(0.0, 4.30, 5.10, 9.30, 2.60, 0.95, 0.85, LIGHT,
                 name="front_citadel_0"),
        sm.block(0.20, 5.10, 6.00, 8.70, 1.70, 0.65, 0.55, PANEL,
                 name="front_citadel_1"),
        sm.block(-0.40, 5.75, 6.80, 7.90, 0.95, 0.45, 0.38, LIGHT,
                 name="front_citadel_2"),
        sm.block(2.70, 3.55, 4.80, 8.80, 0.85, 0.70, 0.60, PANEL,
                 name="front_citadel_side_p"),
        sm.block(-2.70, 3.55, 4.80, 8.80, 0.85, 0.70, 0.60, PANEL,
                 name="front_citadel_side_s"),
        sm.block(4.55, 0.20, 5.00, 9.60, 0.95, 1.45, 1.25, HULL,
                 name="front_casemate_p"),
        sm.block(-4.55, 0.20, 5.00, 9.60, 0.95, 1.45, 1.25, HULL,
                 name="front_casemate_s"),
        sm.block(4.62, 1.55, 5.45, 9.10, 0.72, 0.55, 0.48, LIGHT,
                 name="front_casemate_cap_p"),
        sm.block(-4.62, 1.55, 5.45, 9.10, 0.72, 0.55, 0.48, LIGHT,
                 name="front_casemate_cap_s"),
        sm.block(0.0, -3.95, 4.00, 9.00, 1.25, 0.80, 0.80, PANEL,
                 name="front_ventral_block"),
    ]

    parts += OCT_RING(0.0, 0.0, 10.35, 11.05, 3.20, 2.55,
                      material=PANEL, rim=ACCENT, segments=8, name="front_dock")
    for i in range(4):
        a = math.pi * 0.5 * i + math.pi * 0.25
        c, s = math.cos(a), math.sin(a)
        parts.append(sm.Part("front_dock_jaw_%d" % i,
                             kit.strut((2.70 * c, 10.70, 2.70 * s),
                                       (4.05 * c, 10.70, 4.05 * s),
                                       (0.55, 0.60, 0.60),
                                       (0.34, 0.38, 0.38),
                                       kit.section_spar), LIGHT, 0.015))
    for i in range(4):
        a = math.pi * 0.5 * i
        c, s = math.cos(a), math.sin(a)
        parts.append(sm.Part("front_dock_strut_%d" % i,
                             kit.strut((1.85 * c, 10.70, 1.85 * s),
                                       (2.70 * c, 10.70, 2.70 * s),
                                       (0.22, 0.22, 0.22),
                                       (0.16, 0.16, 0.16),
                                       kit.section_spar), HULL, 0.0))
    for i, (x, z) in enumerate(((3.85, 0.0), (-3.85, 0.0),
                                 (0.0, 3.55), (0.0, -3.52))):
        parts.append(sm.block(x, z, 10.20, 10.85, 0.55, 0.50, 0.45,
                              PANEL, name="front_face_armor_%d" % i))

    parts.append(sm.block(0.0, 6.35, 6.20, 7.60, 0.85, 0.35, 0.30, PANEL,
                          name="front_sensor_base"))
    parts.append(OCT_DISC(0.0, 6.90, 6.36, 6.54, 0.85, name="front_dish"))
    parts.append(MAST((0.55, 7.80, 6.10), (0.80, 9.60, 7.10), 0.08,
                      LIGHT, "front_mast_a"))
    parts.append(MAST((-1.20, 6.20, 6.05), (-1.45, 7.60, 7.20), 0.07,
                      PANEL, "front_mast_b"))

    parts.append(WINDOW((-2.30, 9.35, 4.75), (2.30, 9.35, 4.75),
                        half_w=0.06, half_t=0.18, name="front_visor"))
    for side in (-1.0, 1.0):
        parts.append(WINDOW((side * 5.60, 5.50, 0.95),
                            (side * 5.60, 9.30, 0.95),
                            half_w=0.055, half_t=0.22,
                            name="front_casemate_window_%d" % side))
    return parts


def spine_module():
    parts = []
    parts.append(HULL_LOFT([
        (-4.40, 2.10, 2.00, 2.10),
        (-2.00, 1.60, 1.50, 1.60),
        (1.20, 1.60, 1.50, 1.60),
        (3.40, 2.10, 2.00, 2.10),
    ], name="neck"))
    parts.append(BELT(-4.62, -4.28, 2.10, 2.00, 2.10, over=1.16,
                      material=LIGHT, name="neck_belt_aft"))
    parts.append(BELT(3.22, 3.56, 2.10, 2.00, 2.10, over=1.16,
                      material=LIGHT, name="neck_belt_fore"))
    parts.append(sm.block(0.0, 1.55, -4.10, 3.10, 0.85, 0.60, 0.55, PANEL,
                          name="neck_spine"))
    for side in (-1.0, 1.0):
        parts.append(sm.block(side * 2.00, 0.10, -3.80, 2.80, 0.60, 1.05, 0.95,
                              HULL, name="neck_armor_%d" % side))
        parts.append(sm.block(side * 2.02, 1.20, -3.40, 2.40, 0.48, 0.42, 0.36,
                              LIGHT, name="neck_armor_cap_%d" % side))
        parts.append(WINDOW((side * 2.66, -3.20, 0.85),
                            (side * 2.66, 2.20, 0.85),
                            half_w=0.04, half_t=0.16,
                            name="neck_window_%d" % side))
    parts.append(sm.block(0.0, -2.85, -4.10, 3.10, 1.10, 0.65, 0.75, PANEL,
                          name="neck_keel"))
    for i, (x, y, z, ln, hw) in enumerate(((1.25, -2.60, 1.65, 1.30, 0.44),
                                            (-1.30, 0.40, 1.65, 1.20, 0.42),
                                            (1.10, 2.10, -1.45, 1.10, 0.38),
                                            (-1.15, -3.20, -1.40, 1.00, 0.36))):
        parts.append(sm.block(x, z, y - ln * 0.5, y + ln * 0.5, hw,
                              hw * 0.8, hw * 0.7, LIGHT if i % 2 == 0 else PANEL,
                              name="neck_pod_%d" % i))
    return parts


def aft_module():
    parts = []
    parts.append(HULL_LOFT([
        (-10.80, 4.40, 3.80, 4.00),
        (-9.60, 4.40, 3.80, 4.00),
        (-7.20, 3.70, 3.20, 3.50),
        (-5.20, 3.00, 2.80, 3.00),
        (-4.20, 2.40, 2.30, 2.50),
    ], name="aft_block"))
    parts.append(BELT(-10.42, -10.06, 4.40, 3.80, 4.00, over=1.035,
                      material=PANEL, name="aft_face_belt"))

    parts += [
        sm.block(0.0, 4.20, -9.30, -5.70, 2.75, 0.95, 0.85, LIGHT,
                 name="aft_citadel_0"),
        sm.block(0.30, 5.05, -8.80, -6.30, 1.60, 0.60, 0.52, PANEL,
                 name="aft_citadel_1"),
        sm.block(-0.35, 5.70, -8.30, -7.00, 0.90, 0.42, 0.36, LIGHT,
                 name="aft_citadel_2"),
        sm.block(4.55, 0.20, -9.40, -5.20, 0.95, 1.50, 1.30, HULL,
                 name="aft_casemate_p"),
        sm.block(-4.55, 0.20, -9.40, -5.20, 0.95, 1.50, 1.30, HULL,
                 name="aft_casemate_s"),
        sm.block(4.62, 1.58, -9.00, -5.55, 0.72, 0.56, 0.50, LIGHT,
                 name="aft_casemate_cap_p"),
        sm.block(-4.62, 1.58, -9.00, -5.55, 0.72, 0.56, 0.50, LIGHT,
                 name="aft_casemate_cap_s"),
        sm.block(0.0, -4.00, -9.20, -4.80, 1.30, 0.85, 0.85, PANEL,
                 name="aft_ventral_block"),
    ]

    parts += OCT_RING(0.0, 0.0, -11.15, -10.45, 3.00, 2.40,
                      material=PANEL, rim=ACCENT, segments=8, name="aft_dock")
    for i in range(4):
        a = math.pi * 0.5 * i + math.pi * 0.25
        c, s = math.cos(a), math.sin(a)
        parts.append(sm.Part("aft_dock_jaw_%d" % i,
                             kit.strut((2.50 * c, -10.80, 2.50 * s),
                                       (3.85 * c, -10.80, 3.85 * s),
                                       (0.52, 0.56, 0.56),
                                       (0.32, 0.36, 0.36),
                                       kit.section_spar), LIGHT, 0.015))
    for i in range(4):
        a = math.pi * 0.5 * i
        c, s = math.cos(a), math.sin(a)
        parts.append(sm.Part("aft_dock_strut_%d" % i,
                             kit.strut((1.75 * c, -10.80, 1.75 * s),
                                       (2.50 * c, -10.80, 2.50 * s),
                                       (0.22, 0.22, 0.22),
                                       (0.16, 0.16, 0.16),
                                       kit.section_spar), HULL, 0.0))
    for i, (x, z) in enumerate(((3.65, 0.0), (-3.65, 0.0),
                                 (0.0, 3.35), (0.0, -3.35))):
        parts.append(sm.block(x, z, -10.86, -10.28, 0.55, 0.50, 0.45,
                              PANEL, name="aft_face_armor_%d" % i))

    parts.append(sm.block(0.0, 6.05, -8.40, -7.10, 0.80, 0.32, 0.28, PANEL,
                          name="aft_sensor_base"))
    parts.append(OCT_DISC(0.0, -7.75, 6.05, 6.23, 0.75, name="aft_dish"))
    parts.append(MAST((0.65, -6.60, 6.10), (0.90, -8.00, 7.10), 0.075,
                      LIGHT, "aft_mast_a"))
    parts.append(MAST((-1.25, -7.40, 5.90), (-1.50, -8.60, 7.00), 0.065,
                      PANEL, "aft_mast_b"))

    for side in (-1.0, 1.0):
        x0 = side * 4.45
        parts.append(BEAM([(x0, -9.55, 1.10), (x0, -4.70, 1.10)],
                          0.32, 0.34, 0.30, [1.0, 1.0], PANEL,
                          bevel=0.0, name="rad_base_%d" % side))
        for i, y in enumerate((-9.20, -8.20, -7.20, -6.20, -5.20)):
            parts.append(BEAM([(side * 5.10, y, 1.05),
                               (side * 7.30, y - 0.18, 1.35),
                               (side * 9.20, y - 0.30, 1.55)],
                              1.15, 0.20, 0.16, [1.0, 0.85, 0.45],
                              LIGHT if i in (1, 3) else PANEL,
                              bevel=0.0, name="rad_vane_%d_%d" % (side, i)))
        parts.append(BEAM([(side * 9.20, -9.50, 1.55),
                           (side * 9.20, -5.00, 1.55)],
                          0.18, 0.26, 0.22, [1.0, 1.0], LIGHT,
                          bevel=0.0, name="rad_frame_%d" % side))
        parts.append(WINDOW((side * 5.60, -9.10, 0.90),
                            (side * 5.60, -5.40, 0.90),
                            half_w=0.055, half_t=0.22,
                            name="aft_casemate_window_%d" % side))

    parts.append(sm.block(0.0, -3.20, -10.10, -4.60, 1.15, 0.72, 0.82, PANEL,
                          name="aft_keel_housing"))
    parts.append(BEAM([(0.20, -5.00, -3.30), (-0.10, -7.60, -4.55),
                       (-0.30, -10.00, -5.10)],
                      0.42, 0.38, 0.32, [1.0, 0.7, 0.3], HULL,
                      bevel=0.015, name="aft_keel_blade"))
    return parts


def outrigger_module():
    parts = []
    parts.append(sm.block(-4.10, 0.75, 5.40, 8.40, 1.15, 1.00, 0.85, HULL,
                          name="wing_root_fairing"))
    parts.append(BEAM([(-4.60, 7.00, 0.65), (-7.10, 6.40, 1.05),
                       (-10.30, 5.40, 1.40)],
                      2.80, 0.50, 0.44, [1.0, 0.82, 0.42], LIGHT,
                      bevel=0.02, name="wing_main"))
    parts.append(BEAM([(-4.90, 9.55, 0.95), (-7.20, 8.95, 1.30),
                       (-10.30, 8.00, 1.60)],
                      0.20, 0.44, 0.40, [1.0, 0.85, 0.5], HULL,
                      bevel=0.0, name="wing_leading_spar"))
    parts.append(BEAM([(-5.40, 6.70, 1.20), (-8.80, 5.85, 1.62)],
                      2.05, 0.28, 0.22, [1.0, 0.55], LIGHT,
                      bevel=0.015, name="wing_raised_panel"))
    for i, (dy, dz, mat) in enumerate(((1.20, 0.52, PANEL),
                                       (-0.30, 0.50, PANEL),
                                       (-1.70, 0.46, PANEL))):
        pts = [(-5.00 + i * 0.35, 7.00 + dy, 0.72 + dz),
               (-7.20 + i * 0.25, 6.40 + dy, 1.08 + dz),
               (-9.90 + i * 0.15, 5.40 + dy, 1.42 + dz)]
        parts.append(BEAM(pts, 0.12, 0.06, 0.05,
                          [1.0, 0.82, 0.42], mat, bevel=0.0,
                          name="wing_strip_%d" % i))
    parts.append(sm.block(-10.55, 1.40, 4.70, 6.40, 0.95, 0.72, 0.60, HULL,
                          name="wing_tip_pod"))
    parts.append(MAST((-10.55, 5.40, 2.12), (-10.65, 5.70, 2.95), 0.05,
                      PANEL, "wing_tip_mast"))

    parts.append(BEAM([(4.35, -6.20, 2.20), (6.80, -7.30, 2.55),
                       (9.30, -8.80, 2.90)],
                      1.30, 0.95, 0.82, [1.0, 0.78, 0.42], HULL,
                      bevel=0.02, name="boom_main"))
    parts.append(BEAM([(9.30, -8.80, 2.90), (9.80, -10.20, 4.55),
                       (9.55, -11.10, 5.45)],
                      0.22, 1.20, 1.00, [1.0, 0.62, 0.30], LIGHT,
                      bevel=0.0, name="boom_fin"))
    parts.append(sm.block(8.65, -1.10, -9.20, -7.30, 1.15, 0.95, 0.82, PANEL,
                          name="boom_pod"))
    parts.append(BEAM([(9.10, -8.10, 2.20), (8.80, -8.10, -0.20)],
                      0.34, 0.34, 0.28, [1.0, 0.82], LIGHT,
                      bevel=0.012, name="boom_pod_pylon"))
    parts.append(sm.block(6.20, 2.55, -7.60, -5.90, 0.80, 0.70, 0.60, LIGHT,
                          name="boom_root_block"))
    return parts


def all_modules():
    return [
        ("forward", forward_module()),
        ("spine", spine_module()),
        ("aft", aft_module()),
        ("outrigger", outrigger_module()),
    ]
