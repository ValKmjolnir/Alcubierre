"""Station v4 modules: faceted habitat ring around an angular core.

Long axis along Blender Y, bow docking harbour at +Y, Z up, X right.  Ten
functional modules: core, ring, dock, berth, reactor, radiator, cargo, sensor,
crane, keel.  Every shell uses 8-point kit sections; ring sweeps use 16
stations.  Add-ons either sink into a parent or stand proud, so no two visible
faces share a plane.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

RING_SEGS = 16
RING_STEP = 360.0 / RING_SEGS
RING_R_IN = 4.50
RING_R_OUT = 6.15
RING_Y0 = -2.90
RING_Y1 = 0.30
RING_POD_ANGLES = (0.0, 60.0, 120.0, 180.0, 240.0, 300.0)


def block(cx, cz, y0, y1, half_w, top, bottom, material, bevel=0.02,
          name="block"):
    return sm.block(cx, cz, y0, y1, half_w, top, bottom, material,
                    bevel=bevel, name=name)


def strut(name, p0, p1, s0, s1, material, bevel=0.0, fn=kit.section_spar):
    return Part(name, kit.strut(p0, p1, s0, s1, fn), material, bevel)


def ring_section(w, h, flat=0.86):
    return [
        (w * flat, -h), (w, -h * 0.48), (w, h * 0.48), (w * flat, h),
        (-w * flat, h), (-w, h * 0.48), (-w, -h * 0.48), (-w * flat, -h),
    ]


def ring_tube(segments, r_in, r_out, y0, y1, material, bevel=0.0,
              name="ring"):
    rc = (r_in + r_out) * 0.5
    w = (r_out - r_in) * 0.5
    yc = (y0 + y1) * 0.5
    h = (y1 - y0) * 0.5
    profile = ring_section(w, h)
    verts = []
    for i in range(segments):
        a = 2.0 * math.pi * i / segments
        ca, sa = math.cos(a), math.sin(a)
        for dr, dy in profile:
            r = rc + dr
            verts.append((r * ca, yc + dy, r * sa))
    faces = []
    n = len(profile)
    for i in range(segments):
        a0 = i * n
        a1 = ((i + 1) % segments) * n
        for k in range(n):
            k2 = (k + 1) % n
            faces.append((a0 + k, a0 + k2, a1 + k2, a1 + k))
    return Part(name, (verts, faces), material, bevel)


def ring_bay(a0, a1, r_in, r_out, y0, y1, material, bevel=0.0,
             pinch=0.88, taper=0.14, name="bay"):
    rc = (r_in + r_out) * 0.5
    w = (r_out - r_in) * 0.5
    yc = (y0 + y1) * 0.5
    h = (y1 - y0) * 0.5
    profile = ring_section(w, h)
    span = a1 - a0
    stations = ((a0, pinch), (a0 + span * taper, 1.0),
                (a1 - span * taper, 1.0), (a1, pinch))
    rings = []
    for a_deg, s in stations:
        a = math.radians(a_deg)
        ca, sa = math.cos(a), math.sin(a)
        rings.append([((rc + dr * s) * ca, yc + dy * s, (rc + dr * s) * sa)
                      for dr, dy in profile])
    verts = [v for ring in rings for v in ring]
    return Part(name, (verts, kit._loft_faces(len(rings), len(profile))),
                material, bevel)


def polar_box(a_deg, r0, r1, y0, y1, half_deg, material, bevel=0.0,
              name="bar"):
    pts = []
    for da, r in ((-half_deg, r0), (half_deg, r0), (half_deg, r1),
                  (-half_deg, r1)):
        a = math.radians(a_deg + da)
        pts.append((r * math.cos(a), r * math.sin(a)))
    return Part(name, kit.loft([(y0, pts), (y1, pts)]), material, bevel)


def disc_y(cx, cz, y0, y1, radius, segments=16, material=PANEL, bevel=0.0,
           name="disc"):
    pts = []
    for i in range(segments):
        a = 2.0 * math.pi * i / segments
        pts.append((cx + radius * math.cos(a), cz + radius * math.sin(a)))
    return Part(name, kit.loft([(y0, pts), (y1, pts)]), material, bevel)


def rotate_part(part, deg, suffix):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    verts = [(x * c + z * s, y, -x * s + z * c) for x, y, z in part.verts]
    return Part(part.name + "_" + suffix, (verts, part.faces),
                part.material, part.bevel)


# ---------------------------------------------------------------- core ----

def core_module():
    parts = [
        sm.hull([
            (-8.80, 2.05, 1.90, 2.00),
            (-7.00, 2.65, 2.35, 2.45),
            (-4.60, 2.85, 2.55, 2.60),
            (-1.30, 2.90, 2.60, 2.60),
            (1.60, 2.95, 2.65, 2.65),
            (4.60, 3.00, 2.70, 2.70),
            (6.80, 2.75, 2.45, 2.50),
            (7.85, 2.45, 2.15, 2.20),
        ], bevel=0.025, name="core_hull"),
        sm.belt(-7.00, -6.55, 2.68, 2.37, 2.47, over=1.06,
                material=LIGHT, name="core_belt_aft2"),
        sm.belt(-4.70, -4.25, 2.82, 2.52, 2.57, over=1.06,
                material=PANEL, name="core_belt_aft"),
        sm.belt(1.94, 2.38, 2.92, 2.62, 2.62, over=1.055,
                material=LIGHT, name="core_belt_fore"),
    ]
    parts += [
        block(0.0, 3.30, 1.30, 6.20, 2.05, 1.00, 0.90, LIGHT,
              bevel=0.03, name="cmd_citadel_0"),
        block(0.15, 4.30, 2.10, 5.65, 1.35, 0.62, 0.55, PANEL,
              name="cmd_citadel_1"),
        block(-0.20, 4.95, 2.90, 4.95, 0.86, 0.42, 0.36, LIGHT,
              name="cmd_citadel_2"),
        block(-0.05, 5.52, 3.35, 4.45, 0.48, 0.28, 0.24, PANEL,
              bevel=0.015, name="cmd_citadel_3"),
        block(2.30, 3.35, 1.90, 5.80, 0.65, 0.62, 0.72, PANEL,
              bevel=0.0, name="cmd_shoulder_p"),
        block(-2.30, 3.35, 1.90, 5.80, 0.65, 0.62, 0.72, PANEL,
              bevel=0.0, name="cmd_shoulder_s"),
    ]
    parts += [
        block(0.0, 3.55, 6.05, 6.36, 1.52, 0.14, 0.12, ACCENT,
              bevel=0.0, name="cmd_visor_low"),
        block(0.15, 4.42, 5.50, 5.80, 0.92, 0.11, 0.10, ACCENT,
              bevel=0.0, name="cmd_visor_high"),
        block(-0.20, 5.14, 4.88, 5.14, 0.55, 0.09, 0.08, ACCENT,
              bevel=0.0, name="cmd_visor_cap"),
        block(2.94, 3.52, 2.30, 5.30, 0.10, 0.15, 0.14, ACCENT,
              bevel=0.0, name="cmd_side_window_p"),
        block(-2.94, 3.52, 2.30, 5.30, 0.10, 0.15, 0.14, ACCENT,
              bevel=0.0, name="cmd_side_window_s"),
        block(1.72, 4.33, 1.80, 5.70, 0.13, 0.09, 0.11, ACCENT,
              bevel=0.0, name="cmd_roof_strip_p"),
        block(-1.72, 4.33, 1.80, 5.70, 0.13, 0.09, 0.11, ACCENT,
              bevel=0.0, name="cmd_roof_strip_s"),
    ]
    parts += [
        block(-2.86, 0.55, 2.60, 6.50, 0.56, 0.80, 0.75, HULL,
              name="core_casemate_port"),
        block(-3.12, 0.80, 3.05, 6.05, 0.40, 0.42, 0.38, LIGHT,
              name="core_casemate_cap_port"),
        block(-3.54, 0.80, 3.30, 5.80, 0.11, 0.11, 0.10, ACCENT,
              bevel=0.0, name="core_casemate_slit_port"),
    ]
    for side, tag in ((1.0, "p"), (-1.0, "s")):
        parts += [
            block(2.78 * side, 1.38, -4.15, -0.85, 0.45, 0.78, 0.70,
                  HULL, bevel=0.0, name="core_flank_armor_" + tag),
            block(3.02 * side, 1.62, -3.85, -1.15, 0.34, 0.36, 0.32,
                  LIGHT, bevel=0.0, name="core_flank_cap_" + tag),
            block(3.34 * side, 1.62, -3.60, -1.40, 0.09, 0.09, 0.09,
                  ACCENT, bevel=0.0, name="core_flank_slit_" + tag),
            block(2.62 * side, -1.35, 0.40, 4.80, 0.45, 0.62, 0.58,
                  PANEL, bevel=0.0, name="core_lower_pod_" + tag),
            block(2.94 * side, -1.35, 0.85, 4.35, 0.30, 0.44, 0.40,
                  LIGHT, bevel=0.0, name="core_lower_cap_" + tag),
        ]
    parts += [
        block(0.0, 2.80, -6.60, 0.80, 1.05, 0.62, 0.55, PANEL,
              bevel=0.0, name="core_dorsal_spine"),
        block(0.0, 3.25, -6.00, 0.20, 0.72, 0.36, 0.32, LIGHT,
              bevel=0.0, name="core_dorsal_cap"),
        block(0.0, 3.62, -5.60, -4.40, 0.46, 0.08, 0.08, ACCENT,
              bevel=0.0, name="core_dorsal_slit_a"),
        block(0.0, 3.62, -3.60, -2.40, 0.46, 0.08, 0.08, ACCENT,
              bevel=0.0, name="core_dorsal_slit_b"),
        block(0.0, 3.62, -1.60, -0.40, 0.46, 0.08, 0.08, ACCENT,
              bevel=0.0, name="core_dorsal_slit_c"),
    ]
    return parts


# ---------------------------------------------------------------- ring ----

def _ring_pod_parts():
    return [
        block(6.55, 0.0, -2.85, 0.25, 0.72, 1.05, 0.95, HULL,
              bevel=0.025, name="ring_pod_base"),
        block(6.78, 0.0, -2.35, -0.25, 0.52, 0.78, 0.72, LIGHT,
              bevel=0.0, name="ring_pod_cap"),
        block(6.72, 0.0, 0.20, 0.48, 0.56, 0.72, 0.68, PANEL,
              bevel=0.0, name="ring_pod_face_f"),
        block(6.72, 0.0, -3.10, -2.80, 0.56, 0.72, 0.68, PANEL,
              bevel=0.0, name="ring_pod_face_b"),
        block(6.78, 0.0, 0.44, 0.64, 0.34, 0.16, 0.14, ACCENT,
              bevel=0.0, name="ring_pod_slit_f"),
        block(6.78, 0.0, -3.24, -3.04, 0.34, 0.16, 0.14, ACCENT,
              bevel=0.0, name="ring_pod_slit_b"),
    ]


def _ring_spoke_parts():
    return [
        block(3.65, 0.0, -2.45, -0.15, 1.25, 0.55, 0.52, HULL,
              name="ring_spoke_arm"),
        block(3.65, 0.0, -2.10, -0.50, 1.30, 0.62, 0.60, LIGHT,
              bevel=0.0, name="ring_spoke_rib"),
        sm.window((2.95, -1.30, 0.62), (4.35, -1.30, 0.62),
                  half_w=0.06, half_t=0.10, material=ACCENT,
                  name="ring_spoke_slit"),
    ]


def ring_module():
    parts = []
    parts.append(ring_tube(RING_SEGS, 4.28, 4.72, -2.50, -0.10, PANEL,
                           name="ring_inner_drum"))
    parts.append(ring_tube(RING_SEGS, 4.10, 4.42, -2.15, -0.45, LIGHT,
                           name="ring_inner_rail"))
    parts.append(ring_tube(RING_SEGS, 4.58, 5.85, -2.42, -0.08, PANEL,
                           name="ring_groove_drum"))

    gap = 2.6
    half = (RING_STEP - gap) * 0.5
    for k in range(RING_SEGS):
        c = k * RING_STEP
        shift = 0.028 if k % 2 else 0.0
        parts.append(ring_bay(c - half, c + half, RING_R_IN, RING_R_OUT,
                              RING_Y0 + shift, RING_Y1 + shift, HULL,
                              bevel=0.025, name="ring_shell_%02d" % k))
        plate_mat = PANEL if k % 2 == 0 else LIGHT
        parts.append(ring_bay(c - 7.8, c + 7.8, 4.65, 5.80,
                              0.24, 0.56, plate_mat, pinch=0.985, taper=0.01,
                              name="ring_plate_f_%02d" % k))
        parts.append(ring_bay(c - 7.8, c + 7.8, 4.65, 5.80,
                              -3.14, -2.84, plate_mat, pinch=0.985, taper=0.01,
                              name="ring_plate_b_%02d" % k))
        if k % 2 == 0:
            parts.append(polar_box(c, 5.00, 5.55, 0.50, 0.72, 1.8, ACCENT,
                                   name="ring_accent_f_%02d" % k))
            parts.append(polar_box(c, 5.00, 5.55, -3.30, -3.08, 1.8, ACCENT,
                                   name="ring_accent_b_%02d" % k))

    for i, deg in enumerate(RING_POD_ANGLES):
        for part in _ring_pod_parts():
            parts.append(rotate_part(part, deg, "r%d" % i))

    for i, deg in enumerate((0.0, 90.0, 180.0, 270.0)):
        for part in _ring_spoke_parts():
            parts.append(rotate_part(part, deg, "c%d" % i))

    for i, deg in enumerate((45.0, 135.0, 225.0, 315.0)):
        part = block(3.55, 0.0, -1.80, -0.80, 1.25, 0.24, 0.24, PANEL,
                     bevel=0.0, name="ring_spoke_diag")
        parts.append(rotate_part(part, deg, "d%d" % i))
    return parts


# ---------------------------------------------------------------- dock ----

def _dock_jaw_parts():
    return [
        block(2.92, 0.0, 11.65, 12.90, 0.40, 0.60, 0.56, HULL,
              name="jaw_root"),
        block(3.06, 0.0, 12.70, 13.40, 0.28, 0.40, 0.36, LIGHT,
              name="jaw_arm"),
        block(2.66, 0.0, 13.10, 13.72, 0.36, 0.28, 0.26, PANEL,
              bevel=0.0, name="jaw_claw"),
        block(2.90, 0.0, 13.44, 13.78, 0.13, 0.14, 0.12, ACCENT,
              bevel=0.0, name="jaw_beacon"),
    ]


def _dock_rail_parts():
    parts = [
        block(3.04, 0.0, 12.05, 13.05, 0.46, 0.34, 0.30, PANEL,
              name="rail_base"),
        block(3.34, 0.0, 12.80, 14.25, 0.28, 0.20, 0.18, LIGHT,
              name="rail_beam"),
        block(3.40, 0.0, 14.05, 14.48, 0.16, 0.13, 0.11, ACCENT,
              bevel=0.0, name="rail_tip"),
    ]
    for i, (y0, y1) in enumerate(((12.95, 13.18), (13.36, 13.59),
                                   (13.77, 14.00))):
        parts.append(block(3.01, 0.0, y0, y1, 0.09, 0.09, 0.08, ACCENT,
                           bevel=0.0, name="rail_lamp_%d" % i))
    return parts


def dock_module():
    parts = [
        disc_y(0.0, 0.0, 8.20, 8.62, 2.15, 16, PANEL, 0.02,
               name="dock_back_wall"),
        Part("dock_back_ring",
             kit.annulus(0.0, 0.0, 8.58, 8.78, 0.92, 0.68, 16), ACCENT, 0.0),
        disc_y(0.0, 0.0, 8.58, 8.90, 0.46, 8, LIGHT, 0.015,
               name="dock_back_hub"),
        ring_tube(RING_SEGS, 1.90, 2.72, 7.60, 11.40, PANEL,
                  name="dock_drum"),
        ring_tube(RING_SEGS, 1.70, 1.95, 9.00, 9.42, LIGHT,
                  name="dock_rib_aft"),
        ring_tube(RING_SEGS, 1.70, 1.95, 10.72, 11.12, LIGHT,
                  name="dock_rib_fore"),
        ring_tube(RING_SEGS, 2.90, 3.20, 10.60, 11.50, HULL,
                  name="dock_collar_step"),
        ring_tube(RING_SEGS, 1.90, 3.05, 11.20, 12.55, LIGHT, bevel=0.02,
                  name="dock_collar"),
    ]
    for i in range(4):
        a = math.radians(45.0 + 90.0 * i)
        c, s = math.cos(a), math.sin(a)
        parts.append(Part("dock_back_bar_%d" % i,
                          kit.strut((0.86 * c, 8.72, 0.86 * s),
                                    (1.62 * c, 8.72, 1.62 * s),
                                    (0.14, 0.11, 0.11),
                                    (0.10, 0.09, 0.09),
                                    kit.section_spar), ACCENT, 0.0))
    for i in range(4):
        a = 90.0 * i
        parts.append(polar_box(a, 1.73, 1.94, 9.55, 10.65, 3.2, ACCENT,
                               name="dock_guide_inner_%d" % i))
        parts.append(polar_box(a, 1.78, 1.95, 11.52, 12.28, 3.4, ACCENT,
                               name="dock_guide_lip_%d" % i))
    for i in range(8):
        parts.append(polar_box(22.5 + 45.0 * i, 2.42, 2.86, 12.50, 12.82,
                               3.2, ACCENT, name="dock_beacon_%d" % i))
    for i in range(8):
        deg = 45.0 * i
        cap_mat = LIGHT if i % 2 == 0 else PANEL
        armor = [
            block(2.72, 0.0, 8.55, 11.15, 0.42, 0.72, 0.72, HULL,
                  name="dock_armor"),
            block(2.80, 0.0, 9.15, 10.55, 0.36, 0.46, 0.44, cap_mat,
                  bevel=0.0, name="dock_armor_cap"),
            block(3.00, 0.0, 9.45, 10.25, 0.20, 0.18, 0.16, ACCENT,
                  bevel=0.0, name="dock_armor_slit"),
        ]
        for part in armor:
            parts.append(rotate_part(part, deg, "a%d" % i))
    shoulder = [
        block(2.55, 0.0, 7.55, 8.95, 0.48, 0.68, 0.68, HULL,
              bevel=0.0, name="dock_shoulder"),
        block(2.62, 0.0, 7.95, 8.65, 0.38, 0.44, 0.40, PANEL,
              bevel=0.0, name="dock_shoulder_cap"),
    ]
    for i, deg in enumerate((45.0, 135.0, 225.0, 315.0)):
        for part in shoulder:
            parts.append(rotate_part(part, deg, "s%d" % i))
    for i, deg in enumerate((45.0, 135.0, 225.0, 315.0)):
        for part in _dock_jaw_parts():
            parts.append(rotate_part(part, deg, "j%d" % i))
    for i, deg in enumerate((0.0, 180.0)):
        for part in _dock_rail_parts():
            parts.append(rotate_part(part, deg, "g%d" % i))
    return parts


# --------------------------------------------------------------- berth ----

def berth_module():
    parts = [
        block(6.45, 0.22, 3.25, 7.35, 3.55, 0.36, 0.34, HULL,
              bevel=0.03, name="berth_deck"),
        block(7.05, 0.70, 3.75, 6.85, 2.55, 0.16, 0.20, LIGHT,
              bevel=0.0, name="berth_pad"),
        block(6.20, 0.88, 4.20, 6.40, 0.10, 0.07, 0.08, ACCENT,
              bevel=0.0, name="berth_guide_a"),
        block(7.95, 0.88, 4.20, 6.40, 0.10, 0.07, 0.08, ACCENT,
              bevel=0.0, name="berth_guide_b"),
        block(7.10, 0.90, 5.25, 5.45, 1.60, 0.07, 0.08, ACCENT,
              bevel=0.0, name="berth_guide_cross"),
        block(9.25, 1.05, 4.40, 6.40, 0.62, 0.62, 0.55, PANEL,
              name="berth_cab"),
        block(9.25, 1.48, 4.65, 6.15, 0.46, 0.28, 0.24, LIGHT,
              bevel=0.0, name="berth_cab_roof"),
        block(9.86, 1.22, 4.62, 6.18, 0.07, 0.13, 0.12, ACCENT,
              bevel=0.0, name="berth_cab_window"),
        block(3.85, 1.10, 4.50, 6.10, 1.05, 0.42, 0.34, LIGHT,
              bevel=0.0, name="berth_gangway"),
        block(3.93, 1.56, 4.75, 5.85, 0.78, 0.07, 0.06, ACCENT,
              bevel=0.0, name="berth_gangway_slit"),
        block(6.80, -0.36, 4.00, 6.80, 1.90, 0.30, 0.26, PANEL,
              bevel=0.0, name="berth_keel"),
        block(2.72, 0.22, 6.35, 7.25, 0.42, 0.42, 0.40, HULL,
              bevel=0.0, name="berth_root"),
    ]
    parts.append(strut("berth_strut_aft",
                       (2.45, 4.30, -1.75), (7.40, 4.30, -0.35),
                       (0.34, 0.36, 0.32), (0.26, 0.28, 0.24), PANEL,
                       bevel=0.012))
    parts.append(strut("berth_strut_fore",
                       (2.45, 6.60, -1.75), (7.80, 6.60, -0.35),
                       (0.34, 0.36, 0.32), (0.26, 0.28, 0.24), PANEL,
                       bevel=0.012))
    for tag, ay in (("aft", 3.80), ("fore", 6.95)):
        parts += [
            block(9.20, 0.78, ay - 0.35, ay + 0.35, 0.62, 0.30, 0.26,
                  PANEL, bevel=0.0, name="berth_clamp_foot_" + tag),
            strut("berth_clamp_post_" + tag,
                  (9.20, ay, 0.60), (9.20, ay, 2.62),
                  (0.46, 0.46, 0.44), (0.38, 0.38, 0.36), HULL),
            strut("berth_clamp_boom_" + tag,
                  (9.20, ay, 2.58), (6.10, ay, 2.58),
                  (0.38, 0.38, 0.36), (0.26, 0.28, 0.26), LIGHT),
            strut("berth_clamp_finger_" + tag,
                  (6.20, ay, 2.54), (6.20, ay, 1.85),
                  (0.24, 0.24, 0.22), (0.16, 0.18, 0.16), PANEL),
        ]
    for xi, x in enumerate((4.95, 8.35)):
        for yi, yc in enumerate((3.62, 6.98)):
            parts.append(block(x, 1.02, yc - 0.20, yc + 0.20, 0.16,
                               0.30, 0.30, LIGHT, bevel=0.012,
                               name="berth_post_%d_%d" % (xi, yi)))
            parts.append(block(x, 1.38, yc - 0.11, yc + 0.11, 0.10,
                               0.10, 0.10, ACCENT, bevel=0.0,
                               name="berth_post_tip_%d_%d" % (xi, yi)))
    return parts


# ------------------------------------------------------------- reactor ----

def reactor_module():
    parts = [
        sm.hull([
            (-12.40, 1.90, 1.70, 1.80),
            (-11.40, 2.50, 2.20, 2.30),
            (-10.00, 2.80, 2.50, 2.60),
            (-8.30, 2.35, 2.10, 2.20),
        ], bevel=0.025, name="reactor_hull"),
        sm.belt(-9.00, -8.55, 2.45, 2.20, 2.30, over=1.06,
                material=PANEL, name="reactor_belt"),
        block(0.0, 3.05, -12.00, -9.20, 2.00, 0.72, 0.65, LIGHT,
              bevel=0.025, name="reactor_deck_0"),
        block(0.30, 3.80, -11.40, -9.80, 1.25, 0.48, 0.45, PANEL,
              name="reactor_deck_1"),
        block(-0.20, 4.35, -11.00, -10.20, 0.72, 0.32, 0.28, LIGHT,
              bevel=0.0, name="reactor_deck_2"),
        block(0.0, 3.80, -11.78, -11.52, 1.42, 0.10, 0.08, ACCENT,
              bevel=0.0, name="reactor_deck_slit"),
        block(0.0, 0.10, -13.05, -12.35, 1.85, 1.50, 1.40, PANEL,
              bevel=0.03, name="reactor_tail_block"),
    ]
    for i, cx in enumerate((-1.15, 0.0, 1.15)):
        y0 = -12.80 - 0.04 * i
        y1 = -13.42 - 0.04 * i
        parts.append(Part("thruster_bell_%d" % i,
                          kit.bell(cx, 0.10, y0, y1, 0.40, 0.66, 12),
                          PANEL, 0.0))
        parts.append(disc_y(cx, 0.10, y1 + 0.04, y1 - 0.04, 0.42, 12,
                            ACCENT, 0.0, name="thruster_glow_%d" % i))
    for side, tag in ((1.0, "p"), (-1.0, "s")):
        parts += [
            block(3.10 * side, 0.10, -11.90, -9.40, 0.72, 1.05, 1.00,
                  HULL, name="reactor_tank_" + tag),
            block(3.38 * side, 0.35, -11.55, -9.75, 0.52, 0.62, 0.58,
                  LIGHT, bevel=0.0, name="reactor_tank_cap_" + tag),
            block(3.82 * side, 0.35, -11.20, -10.10, 0.10, 0.14, 0.13,
                  ACCENT, bevel=0.0, name="reactor_tank_slit_" + tag),
        ]
    return parts


# ------------------------------------------------------------ radiator ----

def _radiator_bank_parts():
    parts = [
        block(3.05, 0.72, -9.45, -4.55, 0.46, 0.34, 0.34, PANEL,
              bevel=0.0, name="rad_base"),
        block(7.95, 0.86, -9.40, -4.60, 0.14, 0.24, 0.22, LIGHT,
              bevel=0.0, name="rad_tip_rail"),
        block(7.92, 1.14, -9.00, -4.90, 0.10, 0.07, 0.09, ACCENT,
              bevel=0.0, name="rad_tip_slit"),
    ]
    for i, yc in enumerate((-8.95, -8.05, -7.15, -6.25, -5.35)):
        inlay_mat = LIGHT if i % 2 == 0 else PANEL
        parts += [
            block(5.60, 0.86, yc - 0.36, yc + 0.36, 2.30, 0.10, 0.10,
                  PANEL, bevel=0.012, name="rad_vane_%d" % i),
            block(5.60, 0.86, yc - 0.26, yc + 0.26, 2.02, 0.14, 0.13,
                  inlay_mat, bevel=0.0, name="rad_vane_inlay_%d" % i),
        ]
    return parts


def radiator_module():
    parts = []
    for i, deg in enumerate((0.0, 180.0)):
        for part in _radiator_bank_parts():
            parts.append(rotate_part(part, deg, "r%d" % i))
    return parts


# --------------------------------------------------------------- cargo ----

def cargo_module():
    parts = [
        block(-5.25, -2.55, -9.20, -4.65, 2.80, 0.26, 0.30, HULL,
              bevel=0.03, name="cargo_pallet"),
    ]
    for xi, x in enumerate((-7.05, -4.75)):
        for yi, yc in enumerate((-8.55, -7.05)):
            mat = (HULL, LIGHT, PANEL)[(xi + yi) % 3]
            parts.append(block(x, -1.62, yc - 0.64, yc + 0.64, 0.98,
                               0.62, 0.58, mat, bevel=0.02,
                               name="cargo_box_%d_%d" % (xi, yi)))
            parts.append(block(x, -0.96, yc - 0.48, yc + 0.48, 0.72,
                               0.10, 0.10, LIGHT if (xi + yi) % 2 else PANEL,
                               bevel=0.0, name="cargo_strap_%d_%d" % (xi, yi)))
    for xi, x in enumerate((-7.05, -4.75)):
        parts.append(block(x, -0.45, -8.46, -7.14, 0.88, 0.52, 0.48,
                           PANEL if xi == 0 else HULL, bevel=0.0,
                           name="cargo_top_%d" % xi))
        parts.append(block(x, 0.12, -8.06, -7.54, 0.60, 0.09, 0.09,
                           ACCENT if xi == 0 else LIGHT, bevel=0.0,
                           name="cargo_top_strap_%d" % xi))
    for xi, x in enumerate((-7.00, -4.75)):
        parts.append(Part("fuel_tank_%d" % xi,
                          kit.disc(x, -5.35, -2.40, -0.70, 0.62, 12),
                          PANEL, 0.015))
        parts.append(Part("fuel_tank_cap_%d" % xi,
                          kit.disc(x, -5.35, -0.75, -0.58, 0.46, 12),
                          LIGHT, 0.0))
        parts.append(Part("fuel_tank_vent_%d" % xi,
                          kit.disc(x, -5.35, -0.60, -0.48, 0.22, 8),
                          ACCENT, 0.0))
    return parts


# -------------------------------------------------------------- sensor ----

def sensor_module():
    parts = [
        block(-3.55, 2.30, 1.86, 6.20, 1.15, 0.78, 0.68, HULL,
              bevel=0.03, name="sensor_root"),
        block(-3.55, 2.92, 2.35, 5.75, 0.85, 0.26, 0.22, LIGHT,
              name="sensor_root_cap"),
        block(-6.35, 2.45, 2.90, 5.40, 2.10, 0.42, 0.38, HULL,
              bevel=0.025, name="sensor_arm"),
        block(-6.35, 2.80, 3.30, 5.00, 1.75, 0.16, 0.14, LIGHT,
              name="sensor_arm_panel"),
        block(-6.35, 2.98, 3.55, 4.75, 1.20, 0.08, 0.08, ACCENT,
              bevel=0.0, name="sensor_arm_slit"),
        block(-6.35, 2.00, 3.20, 5.10, 1.40, 0.12, 0.14, PANEL,
              bevel=0.0, name="sensor_arm_rib"),
        block(-9.25, 2.35, 2.35, 5.85, 1.00, 1.30, 1.20, HULL,
              bevel=0.03, name="sensor_pod"),
        block(-9.25, 3.95, 2.85, 5.35, 0.82, 0.52, 0.46, LIGHT,
              bevel=0.025, name="sensor_tower_0"),
        block(-9.20, 4.63, 3.25, 4.95, 0.56, 0.36, 0.32, PANEL,
              name="sensor_tower_1"),
        block(-9.25, 5.12, 3.50, 4.70, 0.34, 0.24, 0.20, LIGHT,
              bevel=0.0, name="sensor_tower_2"),
        block(-9.25, 4.02, 5.32, 5.54, 0.62, 0.12, 0.11, ACCENT,
              bevel=0.0, name="sensor_tower_window"),
        block(-9.25, 2.90, 5.78, 6.02, 0.55, 0.14, 0.13, ACCENT,
              bevel=0.0, name="sensor_pod_slit"),
    ]
    parts.append(Part("sensor_dish_big",
                      kit.bell(-9.25, 2.75, 5.72, 6.55, 0.30, 0.86, 12),
                      LIGHT, 0.0))
    parts.append(block(-9.25, 2.75, 6.52, 6.86, 0.16, 0.16, 0.14, PANEL,
                       bevel=0.0, name="sensor_dish_feed"))
    parts.append(block(-9.25, 2.75, 6.84, 6.98, 0.09, 0.09, 0.08, ACCENT,
                       bevel=0.0, name="sensor_dish_tip"))
    parts.append(block(-6.50, 3.20, 4.55, 4.95, 0.30, 0.42, 0.38, PANEL,
                       bevel=0.0, name="sensor_dish_mount"))
    parts.append(Part("sensor_dish_mid",
                      kit.bell(-6.50, 3.05, 4.85, 5.35, 0.20, 0.52, 12),
                      LIGHT, 0.0))
    parts.append(block(-6.50, 3.05, 5.32, 5.56, 0.11, 0.11, 0.10, ACCENT,
                       bevel=0.0, name="sensor_dish_mid_tip"))
    parts += [
        strut("sensor_mast", (-9.25, 4.10, 5.30), (-9.45, 4.10, 8.15),
              (0.16, 0.16, 0.15), (0.08, 0.08, 0.08), LIGHT),
        strut("sensor_crossbar", (-9.42, 3.35, 7.00), (-9.42, 4.85, 7.00),
              (0.09, 0.08, 0.08), (0.09, 0.08, 0.08), PANEL),
        block(-9.45, 8.16, 3.96, 4.24, 0.13, 0.18, 0.16, ACCENT,
              bevel=0.0, name="sensor_mast_beacon"),
        block(-9.42, 7.035, 3.25, 3.45, 0.13, 0.10, 0.09, ACCENT,
              bevel=0.0, name="sensor_bar_beacon_a"),
        block(-9.42, 7.035, 4.75, 4.95, 0.13, 0.10, 0.09, ACCENT,
              bevel=0.0, name="sensor_bar_beacon_b"),
        strut("sensor_rod_a", (-10.05, 3.30, 4.40), (-10.18, 3.15, 6.85),
              (0.07, 0.07, 0.07), (0.04, 0.04, 0.04), LIGHT),
        strut("sensor_rod_b", (-8.50, 4.90, 4.40), (-8.35, 5.05, 6.30),
              (0.07, 0.07, 0.07), (0.04, 0.04, 0.04), PANEL),
    ]
    return parts


# --------------------------------------------------------------- crane ----

def crane_module():
    parts = [
        block(7.42, 0.0, -2.05, -0.45, 0.55, 0.90, 0.85, HULL,
              bevel=0.025, name="crane_mount"),
        block(7.80, 0.0, -1.85, -0.65, 0.32, 0.62, 0.58, LIGHT,
              bevel=0.0, name="crane_mount_cap"),
        strut("crane_boom", (7.85, -1.25, 0.15), (10.35, 0.75, 0.80),
              (0.42, 0.55, 0.46), (0.26, 0.32, 0.28), HULL, bevel=0.02),
        strut("crane_piston", (7.95, -1.35, 0.95), (10.10, 0.35, 1.22),
              (0.13, 0.16, 0.15), (0.09, 0.11, 0.10), LIGHT),
        block(10.30, 0.80, 0.55, 1.85, 0.50, 0.62, 0.56, PANEL,
              bevel=0.025, name="crane_head"),
        block(10.30, 1.30, 0.80, 1.60, 0.36, 0.26, 0.22, LIGHT,
              bevel=0.0, name="crane_head_cap"),
        block(10.30, 0.80, 1.80, 2.02, 0.38, 0.14, 0.13, ACCENT,
              bevel=0.0, name="crane_head_slit"),
        strut("crane_hanger_a", (10.20, 0.85, 0.34), (10.20, 0.85, -1.12),
              (0.20, 0.20, 0.18), (0.16, 0.16, 0.15), LIGHT),
        strut("crane_hanger_b", (10.20, 1.55, 0.34), (10.20, 1.55, -1.12),
              (0.20, 0.20, 0.18), (0.16, 0.16, 0.15), PANEL),
        block(9.75, -1.32, 0.45, 1.95, 0.72, 0.24, 0.22, HULL,
              bevel=0.02, name="crane_cradle"),
        block(9.75, -1.12, 0.72, 1.68, 0.54, 0.12, 0.12, LIGHT,
              bevel=0.012, name="crane_cradle_pad"),
        block(9.02, -0.82, 0.60, 0.95, 0.26, 0.38, 0.34, PANEL,
              bevel=0.0, name="crane_finger_a"),
        block(9.02, -0.82, 1.45, 1.80, 0.26, 0.38, 0.34, PANEL,
              bevel=0.0, name="crane_finger_b"),
        block(9.02, -1.32, 1.05, 1.40, 0.08, 0.12, 0.12, ACCENT,
              bevel=0.0, name="crane_cradle_slit"),
    ]
    return parts


# ---------------------------------------------------------------- keel ----

def keel_module():
    parts = [
        block(0.0, -2.80, -7.20, 6.20, 1.12, 0.60, 0.70, PANEL,
              bevel=0.025, name="keel_housing"),
        block(0.0, -3.72, -5.40, 2.00, 0.50, 0.34, 0.46, HULL,
              name="keel_blade"),
        block(0.0, -3.55, -6.60, -5.45, 0.62, 0.32, 0.40, PANEL,
              bevel=0.0, name="keel_tail"),
        Part("keel_hatch",
             kit.disc(0.0, 0.60, -4.50, -4.10, 0.74, 12), PANEL, 0.012),
        Part("keel_hatch_glow",
             kit.disc(0.0, 0.60, -4.58, -4.46, 0.36, 12), ACCENT, 0.0),
    ]
    for tag, cx, y0, y1 in (("aft_port", -1.55, -5.80, -2.90),
                             ("fore_star", 1.55, 1.20, 4.10)):
        parts += [
            block(cx, -3.20, y0, y1, 0.70, 0.55, 0.58, HULL,
                  name="keel_pod_" + tag),
            block(cx, -3.75, y0 + 0.35, y1 - 0.35, 0.52, 0.22, 0.24,
                  LIGHT, bevel=0.0, name="keel_pod_cap_" + tag),
            block(cx, -3.99, y0 + 0.65, y1 - 0.65, 0.26, 0.07, 0.08,
                  ACCENT, bevel=0.0, name="keel_pod_slit_" + tag),
        ]
    return parts


def all_modules():
    return [
        ("core", core_module()),
        ("ring", ring_module()),
        ("dock", dock_module()),
        ("berth", berth_module()),
        ("reactor", reactor_module()),
        ("radiator", radiator_module()),
        ("cargo", cargo_module()),
        ("sensor", sensor_module()),
        ("crane", crane_module()),
        ("keel", keel_module()),
    ]


MODULE_INFO = {
    "name": "hub",
    "title": "habitat-ring hub",
    "part_prefix": "",
    "transform": {
        "flip_y": False,
        "centre": True,
        "offset": (10.0, 0.0, 0.0),
    },
    "anchor": (10.0, 0.0, 0.0),
    "connections": [
        "forward main docking harbour at +Y (local +Y)",
        "starboard lateral berth at +X (local +X)",
        "link platform coupling cuff on the -X flank",
        "hab quarter east bridge into the bow dock drum at world x 3.8..7.8, y 8.5..10.1",
    ],
    "description": "right-hand parallel hull along Y: habitat-ring hub with forward docking harbour, side berth, reactor, radiator/cargo/sensor/crane/keel clusters.",
    "sub_notes": {
        "core": "command citadel: stepped four-tier tower on the core hull, orange visor/window bands, shoulder blocks, port casemate, flank armour and dorsal spine.",
        "ring": "16-bay faceted habitat/commercial ring: grooved armour shells, raised panel plates and orange bars on both faces, inner drum/rail, six ring pods on short spokes and four diagonal bracing spokes.",
        "dock": "bow docking harbour at +Y: 16-sided collar (o.d. 6.1) with a deep recessed dark basin, lit inner ribs, orange guide strips, target-marked back wall, eight collar beacons, eight drum armour blocks, four forward jaws and two long approach rails with channel lamps.",
        "berth": "starboard lateral docking berth: cantilevered deck with raised pad, orange T guide, control cab, boarding gangway, two C-clamp arms and four corner beacon posts (open berth between the clamps).",
        "reactor": "aft reactor engineering block: lofted housing, stepped reactor deck with orange slit, twin side coolant housings and three 12-sided thruster bells with orange glow discs.",
        "radiator": "port and starboard radiator banks: five framed twin-layer vanes per side on a base beam with an outer tip rail and orange tip strip.",
        "cargo": "port-aft cargo/fuel cluster: pallet rack, four base containers, two stacked containers, straps and two 12-sided vertical fuel tanks with caps and orange vents.",
        "sensor": "port forward sensor/comm wing: root fairing, cantilever arm, stepped comm tower with two faceted dishes, tall mast with crossbar, beacons and two antenna rods.",
        "crane": "starboard mid maintenance crane hung off the ring pod: boom and piston, head block, two hangers and an open cradle with clamp fingers and orange guide strip.",
        "keel": "ventral keel/support housing: deep keel blade with down-facing hatch and glow, tail block, and two offset support pods with caps and orange slits.",
    },
}
