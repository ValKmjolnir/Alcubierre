"""Station v4a module vocabulary: integrated heavy bastion with a deep bow harbour.

The long axis is Blender's Y (+Y = bow / docking entry, Z up, X right).  One
continuous angular bastion runs bow to stern: stepped command citadel forward,
deep recessed docking harbour at the bow, hab/commercial decks amidships,
port cargo/fuel cluster, starboard crane truss, aft engineering/reactor block,
framed radiator fins, starboard-forward sensor tower, port cargo wing, and a
deep ventral keel.  Every shell uses 8-point sections; round forms use at most
16 segments.  Add-on blocks are embedded into their parent or stay proud so
no two visible faces share a plane.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part


def spar_beam(points, half_w, top, bottom, scales, material,
              bevel=0.015, name="beam"):
    """Eight-point spar lofted along a polyline."""
    pts = [tuple(p) for p in points]
    verts = []
    for i, p in enumerate(pts):
        if i == 0:
            t = kit.vec_sub(pts[1], pts[0])
        elif i == len(pts) - 1:
            t = kit.vec_sub(pts[-1], pts[-2])
        else:
            t = kit.vec_sub(pts[i + 1], pts[i - 1])
        t = kit.vec_norm(t)
        side = kit.vec_cross((0.0, 0.0, 1.0), t)
        if math.sqrt(side[0] ** 2 + side[1] ** 2 + side[2] ** 2) < 1e-5:
            side = (1.0, 0.0, 0.0)
        side = kit.vec_norm(side)
        up = kit.vec_norm(kit.vec_cross(t, side))
        s = scales[i]
        for u, v in kit.section_spar(half_w * s, top * s, bottom * s):
            verts.append((
                p[0] + side[0] * u + up[0] * v,
                p[1] + side[1] * u + up[1] * v,
                p[2] + side[2] * u + up[2] * v,
            ))
    return Part(name, (verts, kit._loft_faces(len(pts), 8)), material, bevel)


def spar_strut(p0, p1, s0, s1, material, bevel=0.0, name="strut"):
    return Part(name, kit.strut(p0, p1, s0, s1, kit.section_spar),
                material, bevel)


def rotate_y(part, deg, suffix):
    """Rotate a part around the Y axis and tag its name."""
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    verts = [(x * c + z * s, y, -x * s + z * c) for x, y, z in part.verts]
    return Part(part.name + "_" + suffix, (verts, part.faces),
                part.material, part.bevel)


def z_drum(cx, cy, z0, z1, r0, r1, material, segments=8, bevel=0.0,
           name="drum"):
    """Octagonal frustum around the Z axis: tanks, caps and vent bands."""
    verts = []
    for z, r in ((z0, r0), (z1, r1)):
        for i in range(segments):
            a = 2.0 * math.pi * i / segments
            verts.append((cx + r * math.cos(a), cy + r * math.sin(a), z))
    return Part(name, (verts, kit._loft_faces(2, segments)), material, bevel)


def disc_y(cx, cz, y0, y1, radius, segments=16, material=PANEL, bevel=0.0,
           name="disc"):
    """Prism around the Y axis with a flat face at each end."""
    return Part(name, kit.bell(cx, cz, y0, y1, radius, radius, segments),
                material, bevel)


def core_module():
    """Continuous three-part bastion hull with belts, flank armour and pods."""
    parts = []
    parts.append(sm.hull([
        (4.30, 4.40, 3.45, 3.85),
        (5.60, 4.68, 3.68, 3.96),
        (7.00, 4.82, 3.80, 4.02),
        (7.96, 4.52, 3.62, 3.88),
    ], name="hull_fore"))
    parts.append(sm.hull([
        (-3.85, 4.30, 3.45, 3.90),
        (-1.60, 4.56, 3.68, 4.04),
        (1.50, 4.70, 3.82, 4.08),
        (3.70, 4.50, 3.64, 3.94),
        (4.42, 4.36, 3.44, 3.86),
    ], name="hull_mid"))
    parts.append(sm.hull([
        (-11.72, 4.30, 3.50, 4.00),
        (-9.60, 4.72, 3.86, 4.28),
        (-7.10, 4.82, 3.92, 4.34),
        (-4.60, 4.52, 3.64, 4.02),
        (-3.78, 4.28, 3.42, 3.88),
    ], name="hull_aft"))

    parts.append(sm.belt(3.96, 4.32, 4.44, 3.50, 3.86, over=1.055,
                         material=LIGHT, name="belt_fore"))
    parts.append(sm.belt(-4.20, -3.84, 4.42, 3.52, 3.92, over=1.06,
                         material=PANEL, name="belt_mid"))
    parts.append(sm.belt(-9.88, -9.34, 4.76, 3.90, 4.32, over=1.05,
                         material=LIGHT, name="belt_aft"))

    # Starboard forward flank bay (port side carries the wing fairing).
    parts.append(sm.block(4.56, 0.26, 2.45, 4.90, 0.60, 1.12, 1.02, HULL,
                          name="sb_bay_fore"))
    parts.append(sm.block(4.82, 0.74, 2.86, 4.50, 0.42, 0.46, 0.42, LIGHT,
                          name="sb_bay_fore_cap"))
    parts.append(sm.window((5.20, 3.05, 0.35), (5.20, 4.42, 0.35),
                           half_w=0.05, half_t=0.14,
                           name="sb_bay_fore_slit"))

    # Starboard aft flank bay, ahead of the radiator bank.
    parts.append(sm.block(4.52, 0.16, -5.02, -3.15, 0.56, 1.10, 1.00, HULL,
                          name="sb_bay_aft"))
    parts.append(sm.block(4.76, 0.62, -4.72, -3.45, 0.40, 0.44, 0.40, PANEL,
                          name="sb_bay_aft_cap"))
    parts.append(sm.window((5.16, -4.62, 0.22), (5.16, -3.55, 0.22),
                           half_w=0.05, half_t=0.14,
                           name="sb_bay_aft_slit"))

    # Starboard bow cheek, just behind the side berth.
    parts.append(sm.block(4.56, 0.34, 4.96, 5.62, 0.58, 1.06, 0.98, LIGHT,
                          name="sb_bow_cheek"))
    parts.append(sm.window((5.16, 5.10, 0.38), (5.16, 5.50, 0.38),
                           half_w=0.05, half_t=0.14,
                           name="sb_bow_cheek_slit"))

    # Port flank bays between the cargo cluster and the wing root.
    parts.append(sm.block(-4.54, 0.20, 0.45, 2.65, 0.58, 1.12, 1.02, HULL,
                          name="pt_bay_fore"))
    parts.append(sm.block(-4.80, 0.68, 0.85, 2.25, 0.42, 0.46, 0.42, LIGHT,
                          name="pt_bay_fore_cap"))
    parts.append(sm.window((-5.18, 0.98, 0.28), (-5.18, 2.12, 0.28),
                           half_w=0.05, half_t=0.14,
                           name="pt_bay_fore_slit"))

    parts.append(sm.block(-4.50, 0.18, 2.86, 4.22, 0.52, 0.94, 0.88, PANEL,
                          name="pt_bay_aft"))
    parts.append(sm.block(-4.70, 0.62, 3.08, 4.08, 0.38, 0.40, 0.36, HULL,
                          name="pt_bay_aft_cap"))
    parts.append(sm.window((-5.08, 3.14, 0.26), (-5.08, 4.02, 0.26),
                           half_w=0.05, half_t=0.13,
                           name="pt_bay_aft_slit"))

    # Port dorsal plating filling the gap between the command shoulders.
    parts.append(sm.block(-3.58, 3.40, 3.18, 4.72, 0.50, 0.78, 1.32, LIGHT,
                          name="pt_dorsal_plate"))
    parts.append(sm.block(-3.60, 3.94, 3.38, 4.52, 0.38, 0.36, 0.34, PANEL,
                          name="pt_dorsal_plate_cap"))
    parts.append(sm.window((-3.92, 3.50, 3.96), (-3.92, 4.40, 3.96),
                           half_w=0.05, half_t=0.13,
                           name="pt_dorsal_plate_slit"))

    parts.append(sm.block(-2.95, 3.55, -6.90, -4.10, 0.80, 0.65, 1.25, PANEL,
                          name="pt_aft_dorsal_plate"))
    parts.append(sm.block(-2.95, 3.94, -6.55, -4.45, 0.56, 0.32, 0.30, HULL,
                          name="pt_aft_dorsal_cap"))
    parts.append(sm.window((-2.95, -6.78, 3.82), (-2.95, -4.22, 3.82),
                           half_w=0.06, half_t=0.14,
                           name="pt_aft_dorsal_slit"))

    # Starboard aft dorsal vent block (smaller, keeps the top asymmetric).
    parts.append(sm.block(3.05, 3.62, -6.75, -4.35, 0.68, 0.58, 1.18, HULL,
                          name="sb_aft_dorsal_vent"))
    parts.append(sm.block(3.08, 3.96, -6.45, -4.65, 0.48, 0.28, 0.26, LIGHT,
                          name="sb_aft_dorsal_vent_cap"))

    # Ventral flank cheeks.
    for side, tag in ((1.0, "sb"), (-1.0, "pt")):
        parts.append(sm.block(side * 3.52, -2.92, -2.90, 1.65, 0.52,
                              0.62, 0.62, PANEL,
                              name="ventral_cheek_" + tag))
        parts.append(sm.block(side * 3.60, -2.92, -2.55, 1.30, 0.50,
                              0.44, 0.42, LIGHT,
                              name="ventral_cheek_cap_" + tag))
        parts.append(sm.window((side * 4.11, -2.35, -2.80),
                               (side * 4.11, 1.05, -2.80),
                               half_w=0.04, half_t=0.12,
                               name="ventral_cheek_slit_" + tag))
    return parts


def command_module():
    """Stepped command citadel with orange visors, shoulders and aft tower."""
    parts = []
    parts.append(sm.block(0.0, 4.10, 1.00, 7.35, 3.05, 0.86, 1.05, HULL,
                          name="cmd_tier0"))
    parts.append(sm.block(0.0, 4.98, 2.00, 6.55, 2.18, 0.62, 0.56, LIGHT,
                          name="cmd_tier1"))
    parts.append(sm.block(0.0, 5.72, 2.75, 5.60, 1.45, 0.46, 0.40, PANEL,
                          name="cmd_tier2"))
    parts.append(sm.block(0.0, 6.26, 3.20, 4.85, 0.86, 0.32, 0.28, LIGHT,
                          name="cmd_tier3"))
    parts.append(sm.block(0.0, 4.18, 6.95, 7.90, 2.05, 0.50, 0.46, LIGHT,
                          name="cmd_chin"))
    parts.append(sm.block(0.0, 4.42, 7.10, 7.78, 1.28, 0.30, 0.26, PANEL,
                          name="cmd_chin_cap"))

    parts.append(sm.window((-1.60, 6.56, 5.12), (1.60, 6.56, 5.12),
                           half_w=0.075, half_t=0.19,
                           name="bridge_visor_main"))
    parts.append(sm.window((-1.02, 5.62, 5.82), (1.02, 5.62, 5.82),
                           half_w=0.065, half_t=0.16,
                           name="bridge_visor_upper"))
    for side, tag in ((1.0, "sb"), (-1.0, "pt")):
        parts.append(sm.window((side * 2.20, 2.55, 5.06),
                               (side * 2.20, 5.45, 5.06),
                               half_w=0.05, half_t=0.15,
                               name="bridge_side_visor_" + tag))
        parts.append(sm.window((side * 1.47, 3.15, 5.78),
                               (side * 1.47, 4.55, 5.78),
                               half_w=0.045, half_t=0.12,
                               name="bridge_upper_visor_" + tag))

    for side, tag in ((1.0, "sb"), (-1.0, "pt")):
        for idx, (y0, y1, mat) in enumerate((
                (1.55, 3.05, PANEL), (4.85, 6.85, LIGHT))):
            parts.append(sm.block(side * 3.52, 3.90, y0, y1, 0.50,
                                  0.55, 1.55, mat,
                                  name="cmd_shoulder_%s_%d" % (tag, idx)))
            parts.append(sm.block(side * 3.52, 4.50, y0 + 0.12, y1 - 0.12,
                                  0.38, 0.18, 0.18, HULL,
                                  name="cmd_shoulder_cap_%s_%d" % (tag, idx)))
        parts.append(sm.window((side * 4.04, 1.95, 3.55),
                               (side * 4.04, 2.75, 3.55),
                               half_w=0.045, half_t=0.13,
                               name="cmd_shoulder_slit_a_" + tag))
        parts.append(sm.window((side * 4.04, 5.25, 3.55),
                               (side * 4.04, 6.45, 3.55),
                               half_w=0.045, half_t=0.13,
                               name="cmd_shoulder_slit_b_" + tag))

    parts.append(sm.block(0.55, 5.02, 1.15, 1.90, 0.62, 0.44, 0.40, PANEL,
                          name="cmd_aft_tower"))
    parts.append(sm.block(0.55, 5.34, 1.30, 1.75, 0.40, 0.20, 0.18, LIGHT,
                          name="cmd_aft_tower_cap"))
    parts.append(sm.block(0.55, 5.55, 1.38, 1.68, 0.24, 0.05, 0.07, ACCENT,
                          bevel=0.0, name="cmd_aft_tower_bar"))

    parts.append(sm.block(0.0, 6.57, 3.55, 4.45, 0.45, 0.05, 0.07, ACCENT,
                          bevel=0.0, name="cmd_tier3_bar"))
    parts.append(sm.oct_disc(0.42, 4.02, 6.48, 6.66, 0.46, PANEL,
                             name="cmd_roof_dish"))
    parts.append(sm.mast((0.42, 4.10, 6.62), (0.60, 4.70, 7.58), 0.06,
                         LIGHT, "cmd_roof_mast"))
    return parts


def dock_module():
    """Deep bow harbour at +Y: recessed dark basin, 16-sided collar, claws, guides."""
    parts = []
    # Recessed basin: dark back wall just ahead of the hull cap, then liner.
    parts.append(disc_y(0.0, 0.0, 8.04, 8.34, 2.10, 16, PANEL,
                        name="dock_backwall"))
    parts.append(disc_y(0.0, 0.0, 8.32, 8.64, 0.84, 8, LIGHT,
                        name="dock_back_hub"))
    parts.append(Part("dock_back_ring", kit.annulus(
        0.0, 0.0, 8.30, 8.52, 0.98, 0.78, 16), ACCENT, 0.0))
    for i in range(4):
        bar = sm.block(1.47, 0.0, 8.28, 8.56, 0.42, 0.11, 0.11, ACCENT,
                       bevel=0.0, name="dock_back_bar")
        parts.append(rotate_y(bar, 45.0 + 90.0 * i, "b%d" % i))

    parts.append(Part("dock_sleeve", kit.annulus(
        0.0, 0.0, 7.88, 10.95, 2.96, 2.55, 16), HULL, 0.02))
    parts.append(Part("dock_liner", kit.annulus(
        0.0, 0.0, 8.16, 11.38, 2.59, 1.95, 16), PANEL, 0.02))
    parts.append(Part("dock_collar_flange", kit.annulus(
        0.0, 0.0, 10.92, 11.56, 3.18, 2.82, 16), PANEL, 0.015))
    parts.append(Part("dock_collar", kit.annulus(
        0.0, 0.0, 11.20, 12.18, 3.10, 1.98, 16), LIGHT, 0.02))
    parts.append(Part("dock_mouth_glow", kit.annulus(
        0.0, 0.0, 12.12, 12.28, 2.28, 2.04, 16), ACCENT, 0.0))

    # Eight orange guide strips running along the bore wall.
    for i in range(8):
        strip = sm.block(1.87, 0.0, 9.15, 11.45, 0.10, 0.15, 0.15, ACCENT,
                         bevel=0.0, name="dock_bore_strip")
        parts.append(rotate_y(strip, 45.0 * i, "g%d" % i))

    # Four heavy armour lugs set between claws and guides.
    for i, deg in enumerate((45.0, 135.0, 225.0, 315.0)):
        lug = sm.block(2.85, 0.0, 8.25, 10.86, 0.38, 0.72, 0.72, HULL,
                       name="dock_lug")
        cap = sm.block(2.92, 0.0, 8.65, 10.40, 0.28, 0.46, 0.46,
                       LIGHT if i % 2 == 0 else PANEL, name="dock_lug_cap")
        slit = sm.block(3.16, 0.0, 9.05, 10.05, 0.08, 0.18, 0.18, ACCENT,
                        bevel=0.0, name="dock_lug_slit")
        parts.append(rotate_y(lug, deg, "l%d" % i))
        parts.append(rotate_y(cap, deg, "l%d" % i))
        parts.append(rotate_y(slit, deg, "l%d" % i))

    # Eight orange collar beacons on the front face.
    for i in range(8):
        beacon = sm.block(2.62, 0.0, 12.05, 12.42, 0.20, 0.15, 0.15, ACCENT,
                          bevel=0.0, name="dock_beacon")
        parts.append(rotate_y(beacon, 22.5 + 45.0 * i, "n%d" % i))

    # Six docking claws curl inward over the mouth.
    for i, deg in enumerate((30.0, 90.0, 150.0, 210.0, 270.0, 330.0)):
        claw = [
            sm.block(2.95, 0.0, 10.35, 11.90, 0.40, 0.54, 0.50, HULL,
                     name="dock_claw_root"),
            sm.block(3.16, 0.0, 11.70, 13.05, 0.30, 0.42, 0.38, LIGHT,
                     name="dock_claw_arm"),
            sm.block(2.82, 0.0, 12.92, 13.68, 0.26, 0.32, 0.28, PANEL,
                     name="dock_claw_finger"),
            sm.block(2.70, 0.0, 13.50, 13.80, 0.12, 0.14, 0.14, ACCENT,
                     bevel=0.0, name="dock_claw_tip"),
        ]
        for part in claw:
            parts.append(rotate_y(part, deg, "c%d" % i))

    # Port and starboard approach guides with channel lamps and tip beacons.
    for side, tag in ((1.0, "sb"), (-1.0, "pt")):
        parts.append(sm.block(side * 3.06, 0.0, 10.30, 11.95, 0.52,
                              0.72, 0.66, HULL,
                              name="dock_guide_root_" + tag))
        parts.append(sm.block(side * 3.34, 0.0, 11.80, 13.62, 0.44,
                              0.60, 0.54, HULL,
                              name="dock_guide_wing_" + tag))
        parts.append(sm.block(side * 3.56, 0.0, 13.42, 14.34, 0.20,
                              0.24, 0.20, LIGHT,
                              name="dock_guide_beam_" + tag))
        parts.append(sm.block(side * 3.56, 0.0, 14.24, 14.55, 0.13,
                              0.15, 0.14, ACCENT, bevel=0.0,
                              name="dock_guide_tip_" + tag))
        for i, (y0, y1) in enumerate(((11.98, 12.42), (12.62, 13.06),
                                      (13.26, 13.48))):
            parts.append(sm.block(side * 2.86, 0.0, y0, y1, 0.07,
                                  0.13, 0.13, ACCENT, bevel=0.0,
                                  name="dock_guide_lamp_inner_%s_%d" % (tag, i)))
        for i, (y0, y1) in enumerate(((12.00, 12.44), (12.64, 13.08),
                                      (13.28, 13.50))):
            parts.append(sm.block(side * 3.34, 0.585, y0, y1, 0.22,
                                  0.065, 0.075, ACCENT, bevel=0.0,
                                  name="dock_guide_lamp_top_%s_%d" % (tag, i)))
    return parts


def berth_module():
    """Secondary starboard side berth on the bow quarter: pad, gantry, cab."""
    parts = []
    parts.append(sm.block(5.50, 0.05, 5.85, 8.70, 1.35, 0.36, 0.34, HULL,
                          name="berth_deck"))
    parts.append(sm.block(5.70, 0.49, 6.20, 8.35, 0.95, 0.15, 0.17, LIGHT,
                          name="berth_pad"))
    parts.append(sm.block(5.22, 0.635, 6.50, 8.05, 0.10, 0.055, 0.065,
                          ACCENT, bevel=0.0, name="berth_guide_a"))
    parts.append(sm.block(6.18, 0.635, 6.50, 8.05, 0.10, 0.055, 0.065,
                          ACCENT, bevel=0.0, name="berth_guide_b"))
    parts.append(sm.block(5.70, 0.60, 7.12, 7.32, 0.62, 0.06, 0.07,
                          ACCENT, bevel=0.0, name="berth_guide_cross"))

    parts.append(sm.block(6.98, 0.78, 6.45, 8.05, 0.40, 0.56, 0.50, PANEL,
                          name="berth_cab"))
    parts.append(sm.block(6.98, 1.38, 6.65, 7.85, 0.46, 0.16, 0.16, LIGHT,
                          name="berth_cab_roof"))
    parts.append(sm.window((7.40, 6.70, 0.86), (7.40, 7.80, 0.86),
                           half_w=0.05, half_t=0.12,
                           name="berth_cab_visor"))

    for tag, (y0, y1) in (("aft", (6.05, 6.35)), ("fore", (8.30, 8.65))):
        parts.append(sm.block(6.42, 1.25, y0, y1, 0.22, 0.62, 0.90, LIGHT,
                              name="berth_post_" + tag))
        parts.append(sm.block(5.85, 1.80, y0 + 0.03, y1 - 0.03, 0.58,
                              0.22, 0.22, HULL,
                              name="berth_clamp_arm_" + tag))
        parts.append(sm.block(5.22, 1.80, y0 + 0.07, y1 - 0.07, 0.08,
                              0.12, 0.14, ACCENT, bevel=0.0,
                              name="berth_clamp_tip_" + tag))

    for i, (x, y) in enumerate(((4.98, 6.50), (6.42, 6.50),
                                (4.98, 7.85), (6.42, 7.85))):
        parts.append(sm.block(x, 0.86, y, y + 0.20, 0.14, 0.14, 0.26, LIGHT,
                              name="berth_bollard_%d" % i))
        parts.append(sm.block(x, 1.05, y + 0.02, y + 0.18, 0.10, 0.08, 0.10,
                              ACCENT, bevel=0.0,
                              name="berth_bollard_tip_%d" % i))
    return parts


def hab_module():
    """Habitation and commercial decks amidships: stacked galleries and atriums."""
    parts = []
    parts.append(sm.block(0.0, 4.05, -3.90, 0.65, 2.35, 0.68, 0.85, HULL,
                          name="hab_base"))
    parts.append(sm.block(0.0, 4.86, -3.35, 0.20, 1.60, 0.52, 0.48, LIGHT,
                          name="hab_upper"))
    parts.append(sm.block(-0.15, 5.42, -2.70, -0.25, 0.86, 0.32, 0.30, PANEL,
                          name="hab_roof"))
    parts.append(sm.window((-1.30, -3.88, 4.15), (1.30, -3.88, 4.15),
                           half_w=0.06, half_t=0.17,
                           name="hab_aft_visor"))
    parts.append(sm.window((-1.30, 0.67, 4.18), (1.30, 0.67, 4.18),
                           half_w=0.06, half_t=0.17,
                           name="hab_fore_visor"))

    for side, tag in ((1.0, "sb"), (-1.0, "pt")):
        for i, (y0, y1) in enumerate(((-2.85, -2.15), (-1.75, -1.05),
                                      (-0.65, 0.05))):
            parts.append(sm.window((side * 1.62, y0, 4.96),
                                   (side * 1.62, y1, 4.96),
                                   half_w=0.05, half_t=0.14,
                                   name="hab_upper_win_%s_%d" % (tag, i)))
        for i, (y0, y1) in enumerate(((-3.30, -2.35), (-0.60, 0.30))):
            parts.append(sm.window((side * 2.37, y0, 4.10),
                                   (side * 2.37, y1, 4.10),
                                   half_w=0.05, half_t=0.13,
                                   name="hab_base_win_%s_%d" % (tag, i)))

    parts.append(sm.block(-2.82, 4.20, -3.15, -0.55, 0.67, 0.58, 1.05, PANEL,
                          name="hab_port_annex"))
    parts.append(sm.block(-2.86, 4.86, -2.85, -0.85, 0.44, 0.22, 0.22, LIGHT,
                          name="hab_port_annex_cap"))
    parts.append(sm.window((-3.50, -2.85, 4.10), (-3.50, -0.85, 4.10),
                           half_w=0.045, half_t=0.14,
                           name="hab_port_annex_slit"))

    parts.append(sm.block(2.78, 4.12, -3.00, -1.30, 0.50, 0.40, 0.92, LIGHT,
                          name="hab_sb_gallery"))
    parts.append(sm.window((3.29, -2.75, 3.95), (3.29, -1.55, 3.95),
                           half_w=0.04, half_t=0.12,
                           name="hab_sb_gallery_slit"))

    parts.append(sm.oct_disc(-0.36, -2.15, 5.64, 6.00, 0.52, PANEL,
                             name="hab_atrium_a"))
    parts.append(sm.oct_disc(-0.36, -2.15, 5.96, 6.08, 0.34, ACCENT,
                             name="hab_atrium_a_glass"))
    parts.append(sm.oct_disc(0.30, -1.05, 5.64, 5.90, 0.38, PANEL,
                             name="hab_atrium_b"))
    parts.append(sm.oct_disc(0.30, -1.05, 5.88, 5.97, 0.24, ACCENT,
                             name="hab_atrium_b_glass"))
    parts.append(sm.block(-0.15, 5.76, -0.52, -0.28, 0.70, 0.045, 0.075,
                          ACCENT, bevel=0.0, name="hab_roof_bar"))
    return parts


def cargo_module():
    """Port-side cargo and fuel cluster: pallet, containers, stacked racks, tanks."""
    parts = []
    parts.append(sm.block(-5.45, 0.52, -4.10, 0.12, 1.30, 0.46, 0.46, HULL,
                          name="cargo_pallet"))
    parts.append(sm.block(-6.78, 0.60, -4.05, -0.05, 0.16, 0.38, 0.42, PANEL,
                          name="cargo_skirt"))
    for i, (y0, y1) in enumerate(((-3.72, -2.95), (-2.55, -1.78))):
        parts.append(sm.block(-6.96, 0.58, y0, y1, 0.05, 0.08, 0.08,
                              ACCENT, bevel=0.0,
                              name="cargo_skirt_bar_%d" % i))

    containers = (
        (-5.12, -3.55, -2.65, PANEL, "ca"),
        (-5.12, -2.25, -1.35, LIGHT, "cb"),
        (-6.05, -3.55, -2.65, HULL, "cc"),
        (-6.05, -2.25, -1.35, LIGHT, "cd"),
    )
    for cx, y0, y1, mat, tag in containers:
        parts.append(sm.block(cx, 1.46, y0, y1, 0.42, 0.55, 0.60, mat,
                              name="cargo_container_" + tag))
    parts.append(sm.block(-6.05, 2.52, -3.48, -2.72, 0.38, 0.46, 0.56,
                          LIGHT, name="cargo_stack_a"))
    parts.append(sm.block(-5.12, 2.48, -2.18, -1.42, 0.36, 0.44, 0.54,
                          HULL, name="cargo_stack_b"))
    parts.append(sm.block(-6.05, 3.02, -3.40, -2.80, 0.20, 0.05, 0.07,
                          ACCENT, bevel=0.0, name="cargo_stack_bar_a"))
    parts.append(sm.block(-5.12, 2.96, -2.10, -1.50, 0.18, 0.04, 0.06,
                          ACCENT, bevel=0.0, name="cargo_stack_bar_b"))

    for tag, cx, mat in (("a", -5.05, LIGHT), ("b", -6.18, PANEL)):
        parts.append(z_drum(cx, -0.55, 0.88, 2.60, 0.50, 0.50, mat,
                            name="fuel_tank_" + tag))
        parts.append(z_drum(cx, -0.55, 2.56, 2.94, 0.50, 0.30, HULL,
                            name="fuel_tank_cap_" + tag))
        parts.append(z_drum(cx, -0.55, 2.90, 3.06, 0.30, 0.18, ACCENT,
                            name="fuel_tank_vent_" + tag))
        band_mat = ACCENT if tag == "a" else LIGHT
        parts.append(z_drum(cx, -0.55, 1.50, 1.70, 0.54, 0.54, band_mat,
                            name="fuel_tank_band_" + tag))
    return parts


def reactor_module():
    """Aft reactor/engineering block: stepped deck, coolant housings, thruster bank."""
    parts = []
    parts.append(sm.block(0.0, 4.02, -10.85, -7.15, 2.55, 0.82, 0.95, LIGHT,
                          name="reactor_deck_0"))
    parts.append(sm.block(0.28, 4.92, -10.35, -7.75, 1.62, 0.56, 0.54,
                          PANEL, name="reactor_deck_1"))
    parts.append(sm.block(-0.32, 5.64, -9.82, -8.35, 0.88, 0.34, 0.32,
                          LIGHT, name="reactor_deck_2"))
    parts.append(sm.window((-0.95, -7.72, 5.05), (0.95, -7.72, 5.05),
                           half_w=0.06, half_t=0.16,
                           name="reactor_deck_slit"))
    parts.append(sm.block(-0.32, 6.02, -9.55, -8.65, 0.36, 0.045, 0.065,
                          ACCENT, bevel=0.0, name="reactor_deck_bar"))

    for side, tag in ((1.0, "sb"), (-1.0, "pt")):
        parts.append(sm.block(side * 4.58, 0.65, -10.45, -6.75, 0.72,
                              1.30, 1.45, HULL,
                              name="reactor_side_housing_" + tag))
        parts.append(sm.block(side * 4.92, 1.70, -9.95, -7.25, 0.52,
                              0.48, 0.46,
                              LIGHT if tag == "sb" else PANEL,
                              name="reactor_side_cap_" + tag))
        parts.append(sm.window((side * 5.46, -9.55, 1.72),
                               (side * 5.46, -7.65, 1.72),
                               half_w=0.045, half_t=0.14,
                               name="reactor_side_slit_" + tag))

    # Stern plate over the hull end cap and three 12-sided thruster bells.
    parts.append(sm.block(0.0, 0.15, -11.88, -11.50, 3.55, 3.35, 3.35,
                          PANEL, name="reactor_stern_plate"))
    for i, cx in enumerate((-1.85, 0.0, 1.85)):
        parts.append(Part("reactor_bell_%d" % i, kit.bell(
            cx, 0.20, -11.80, -12.42, 0.42, 0.68, 12), PANEL, 0.015))
        parts.append(Part("reactor_glow_%d" % i, kit.bell(
            cx, 0.20, -12.38, -12.46, 0.40, 0.40, 12), ACCENT, 0.0))

    for side, tag in ((1.0, "sb"), (-1.0, "pt")):
        parts.append(sm.block(side * 3.15, 0.45, -12.15, -11.55, 0.38,
                              0.95, 0.90, HULL,
                              name="reactor_stern_pod_" + tag))
        parts.append(sm.window((side * 3.16, -12.02, 0.72),
                               (side * 3.16, -11.68, 0.72),
                               half_w=0.06, half_t=0.11,
                               name="reactor_stern_pod_slit_" + tag))

    parts.append(sm.block(0.0, 4.20, -11.45, -10.72, 1.75, 0.55, 0.85,
                          PANEL, name="reactor_stern_deck"))
    parts.append(sm.block(0.0, 4.82, -11.30, -10.95, 1.10, 0.25, 0.25,
                          LIGHT, name="reactor_stern_deck_cap"))
    return parts


def radiator_module():
    """Framed radiator fin banks on both aft flanks."""
    parts = []
    for side, tag in ((1.0, "sb"), (-1.0, "pt")):
        parts.append(sm.block(side * 5.48, 0.78, -10.30, -6.80, 0.32,
                              0.30, 0.28, PANEL,
                              name="rad_base_" + tag))
        for i, y in enumerate((-9.95, -9.20, -8.45, -7.70, -6.95)):
            mat = LIGHT if i in (0, 2, 4) else PANEL
            parts.append(spar_beam(
                [(side * 5.45, y, 0.78), (side * 7.05, y - 0.12, 1.16)],
                0.33, 0.26, 0.22, [1.0, 0.72], mat, bevel=0.0,
                name="rad_vane_%s_%d" % (tag, i)))
        parts.append(spar_beam(
            [(side * 7.10, -10.30, 1.18), (side * 7.10, -6.80, 1.18)],
            0.20, 0.22, 0.18, [1.0, 1.0], LIGHT, bevel=0.0,
            name="rad_rail_" + tag))
        parts.append(sm.window((side * 7.32, -9.80, 1.18),
                               (side * 7.32, -7.30, 1.18),
                               half_w=0.045, half_t=0.12,
                               name="rad_rail_slit_" + tag))
    return parts


def sensor_module():
    """Starboard-forward sensor and communication tower with dishes and masts."""
    parts = []
    parts.append(sm.block(3.20, 3.55, 0.70, 3.60, 0.78, 0.85, 1.45, HULL,
                          name="sensor_base"))
    parts.append(sm.block(3.26, 4.64, 1.05, 3.15, 0.58, 0.50, 0.44, LIGHT,
                          name="sensor_tier_1"))
    parts.append(sm.block(3.40, 5.36, 1.45, 2.75, 0.40, 0.34, 0.30, PANEL,
                          name="sensor_tier_2"))

    parts.append(sm.oct_disc(3.40, 2.10, 5.62, 5.82, 0.78, PANEL,
                             name="sensor_dish_main"))
    parts.append(sm.oct_disc(3.40, 2.10, 5.78, 5.90, 0.50, LIGHT,
                             name="sensor_dish_main_inner"))
    parts.append(sm.oct_disc(3.40, 2.10, 5.88, 5.98, 0.22, ACCENT,
                             name="sensor_dish_main_hub"))

    parts.append(sm.block(4.38, 4.62, 1.25, 2.95, 0.44, 0.38, 0.56, PANEL,
                          name="sensor_side_arm"))
    parts.append(sm.oct_disc(4.52, 2.10, 4.92, 5.10, 0.54, LIGHT,
                             name="sensor_dish_side"))
    parts.append(sm.oct_disc(4.52, 2.10, 5.08, 5.18, 0.20, ACCENT,
                             name="sensor_dish_side_hub"))

    parts.append(sm.mast((3.44, 2.35, 5.68), (3.66, 2.86, 8.12), 0.08,
                         LIGHT, "sensor_mast"))
    parts.append(sm.Part("sensor_mast_cross", kit.strut(
        (3.02, 2.78, 7.12), (4.20, 2.84, 7.12),
        (0.07, 0.07, 0.07), (0.06, 0.06, 0.06), kit.section_spar),
        PANEL, 0.0))
    parts.append(sm.mast((3.02, 1.80, 5.15), (2.88, 1.52, 6.72), 0.05,
                         PANEL, "sensor_antenna_a"))
    parts.append(sm.mast((3.86, 2.90, 4.95), (4.10, 3.30, 6.38), 0.05,
                         LIGHT, "sensor_antenna_b"))
    parts.append(sm.block(3.66, 8.18, 2.80, 2.92, 0.11, 0.10, 0.10, ACCENT,
                          bevel=0.0, name="sensor_mast_tip"))
    return parts


def wing_module():
    """Port forward cargo wing: broad swept outrigger, panels, crate and pod."""
    parts = []
    parts.append(sm.block(-4.72, 0.75, 4.62, 8.20, 0.95, 1.08, 0.98, HULL,
                          name="wing_root_fairing"))
    parts.append(sm.block(-4.85, 1.72, 4.95, 7.85, 0.66, 0.42, 0.40, PANEL,
                          name="wing_root_cap"))
    parts.append(sm.window((-5.53, 5.25, 1.72), (-5.53, 7.55, 1.72),
                           half_w=0.045, half_t=0.15,
                           name="wing_root_slit"))

    parts.append(spar_beam(
        [(-5.00, 7.15, 0.85), (-7.35, 6.55, 1.15), (-10.05, 5.62, 1.45)],
        2.65, 0.48, 0.42, [1.0, 0.82, 0.42], HULL, bevel=0.02,
        name="wing_main"))
    parts.append(spar_beam(
        [(-5.20, 9.10, 0.98), (-7.45, 7.90, 1.28), (-9.95, 6.45, 1.58)],
        0.18, 0.40, 0.36, [1.0, 0.85, 0.50], HULL, bevel=0.0,
        name="wing_leading_spar"))
    parts.append(spar_beam(
        [(-5.55, 6.80, 1.36), (-8.70, 5.95, 1.72)],
        1.90, 0.24, 0.20, [1.0, 0.55], LIGHT, bevel=0.015,
        name="wing_raised_panel"))
    parts.append(spar_beam(
        [(-5.55, 6.85, 0.40), (-8.50, 6.05, 0.94)],
        1.80, 0.20, 0.18, [1.0, 0.55], PANEL, bevel=0.012,
        name="wing_lower_panel"))

    for i, oy in enumerate((0.42, 0.0, -0.42)):
        dz = 0.035 * (1 - i)
        parts.append(spar_beam(
            [(-5.85, 6.72 + oy, 1.62 + dz), (-8.55, 6.03 + oy, 1.835 + dz)],
            0.10, 0.05, 0.07, [1.0, 1.0], ACCENT, bevel=0.0,
            name="wing_strip_%d" % i))

    parts.append(sm.block(-10.34, 1.36, 4.95, 6.60, 0.60, 0.70, 0.62, HULL,
                          name="wing_tip_pod"))
    parts.append(sm.block(-10.40, 1.98, 5.15, 6.40, 0.44, 0.34, 0.30, LIGHT,
                          name="wing_tip_cap"))
    parts.append(sm.block(-10.40, 2.35, 5.35, 6.20, 0.26, 0.05, 0.07,
                          ACCENT, bevel=0.0, name="wing_tip_bar"))
    parts.append(sm.mast((-10.40, 5.85, 2.31), (-10.55, 6.15, 3.20), 0.055,
                         LIGHT, "wing_tip_mast"))
    parts.append(sm.window((-10.95, 5.15, 1.50), (-10.95, 6.35, 1.50),
                           half_w=0.045, half_t=0.14,
                           name="wing_tip_slit"))

    parts.append(sm.block(-7.30, 0.45, 5.35, 7.15, 0.68, 0.62, 0.62, PANEL,
                          name="wing_cargo_pod"))
    parts.append(sm.window((-7.99, 5.65, 0.35), (-7.99, 6.85, 0.35),
                           half_w=0.045, half_t=0.13,
                           name="wing_cargo_pod_slit"))
    parts.append(sm.block(-7.30, -0.18, 5.85, 6.65, 0.42, 0.12, 0.12, LIGHT,
                          name="wing_cargo_hatch"))
    parts.append(sm.block(-7.30, -0.32, 6.05, 6.45, 0.20, 0.05, 0.05,
                          ACCENT, bevel=0.0, name="wing_cargo_hatch_bar"))

    parts.append(sm.block(-6.10, 1.95, 5.55, 6.35, 0.40, 0.62, 0.68, LIGHT,
                          name="wing_crate"))
    parts.append(sm.block(-6.10, 2.61, 5.70, 6.20, 0.22, 0.05, 0.07,
                          ACCENT, bevel=0.0, name="wing_crate_bar"))
    return parts


def crane_module():
    """Starboard mid truss crane / shipyard arm with jib and hanging cradle."""
    parts = []
    parts.append(sm.block(4.52, 0.42, -2.65, 1.45, 0.88, 1.08, 0.96, HULL,
                          name="crane_root_fairing"))
    parts.append(sm.block(4.72, 1.20, -2.10, 0.95, 0.60, 0.46, 0.42, PANEL,
                          name="crane_root_cap"))
    parts.append(sm.window((5.34, -1.75, 1.12), (5.34, 0.55, 1.12),
                           half_w=0.045, half_t=0.14,
                           name="crane_root_slit"))

    parts.append(spar_beam(
        [(4.85, 0.25, 0.18), (7.10, -0.65, 1.12)],
        0.20, 0.20, 0.18, [1.0, 0.72], PANEL, bevel=0.0,
        name="truss_lower"))
    parts.append(spar_beam(
        [(4.88, 0.25, 1.42), (7.22, -0.65, 2.55)],
        0.22, 0.20, 0.18, [1.0, 0.70], HULL, bevel=0.012,
        name="truss_upper"))

    for i, t in enumerate((0.15, 0.42, 0.69)):
        lo0 = (4.85 + 2.25 * t, 0.25 - 0.90 * t, 0.18 + 0.94 * t)
        up1 = (4.88 + 2.34 * (t + 0.16), 0.25 - 0.90 * (t + 0.16),
               1.42 + 1.13 * (t + 0.16))
        lo1 = (4.85 + 2.25 * (t + 0.16), 0.25 - 0.90 * (t + 0.16),
               0.18 + 0.94 * (t + 0.16))
        up0 = (4.88 + 2.34 * t, 0.25 - 0.90 * t, 1.42 + 1.13 * t)
        parts.append(spar_strut(lo0, up1, (0.09, 0.09, 0.09),
                                (0.08, 0.08, 0.08),
                                PANEL if i % 2 == 0 else LIGHT,
                                name="truss_brace_a_%d" % i))
        parts.append(spar_strut(lo1, up0, (0.09, 0.09, 0.09),
                                (0.08, 0.08, 0.08),
                                LIGHT if i % 2 == 0 else PANEL,
                                name="truss_brace_b_%d" % i))

    parts.append(sm.block(7.10, 1.12, -0.92, -0.38, 0.32, 0.30, 0.30, PANEL,
                          name="truss_lower_collar"))
    parts.append(spar_strut((7.22, -0.65, 1.35), (7.45, -0.65, 2.45),
                            (0.12, 0.12, 0.12), (0.11, 0.11, 0.11),
                            HULL, name="truss_head_post"))

    parts.append(sm.block(7.52, 2.90, -1.18, -0.12, 0.55, 0.55, 0.50, HULL,
                          name="crane_boom_head"))
    parts.append(sm.block(7.52, 3.42, -0.98, -0.32, 0.38, 0.22, 0.22, LIGHT,
                          name="crane_boom_cap"))
    parts.append(sm.block(7.52, 3.66, -0.82, -0.48, 0.22, 0.04, 0.06,
                          ACCENT, bevel=0.0, name="crane_boom_bar"))
    parts.append(spar_beam(
        [(7.50, -0.70, 3.35), (7.76, -1.32, 4.42)],
        0.18, 0.26, 0.22, [1.0, 0.58], LIGHT, bevel=0.012,
        name="crane_jib"))
    parts.append(sm.block(7.77, 4.60, -1.42, -1.22, 0.12, 0.10, 0.12,
                          ACCENT, bevel=0.0, name="crane_jib_beacon"))
    parts.append(sm.mast((7.68, -1.28, 4.25), (7.45, -1.32, 1.32), 0.07,
                         PANEL, "crane_cable"))

    parts.append(sm.block(7.45, 0.98, -1.62, -1.02, 0.38, 0.36, 0.34, HULL,
                          name="crane_hook_head"))
    parts.append(sm.block(7.45, 1.30, -1.50, -1.14, 0.28, 0.16, 0.18, LIGHT,
                          name="crane_hook_cap"))
    parts.append(sm.block(7.45, 0.98, -1.64, -1.58, 0.22, 0.10, 0.10,
                          ACCENT, bevel=0.0, name="crane_hook_bar"))
    parts.append(spar_beam(
        [(7.45, -1.36, 0.80), (7.78, -1.50, 0.12)],
        0.15, 0.16, 0.14, [1.0, 0.68], LIGHT, bevel=0.0,
        name="crane_finger_a"))
    parts.append(spar_beam(
        [(7.45, -1.36, 0.80), (7.12, -1.52, 0.12)],
        0.15, 0.16, 0.14, [1.0, 0.68], PANEL, bevel=0.0,
        name="crane_finger_b"))
    return parts


def keel_module():
    """Deep ventral keel/support bay: long blade, two support pods, hatch glow."""
    parts = []
    parts.append(sm.block(0.0, -4.35, -10.60, 3.55, 1.05, 0.72, 0.72, PANEL,
                          name="keel_housing"))
    parts.append(spar_beam(
        [(0.25, 3.10, -4.85), (-0.15, -2.40, -5.25), (-0.35, -9.20, -5.70)],
        0.46, 0.40, 0.36, [1.0, 0.82, 0.40], HULL, bevel=0.012,
        name="keel_blade"))

    parts.append(sm.block(1.85, -4.20, -1.80, 0.20, 0.68, 0.58, 0.72, LIGHT,
                          name="keel_pod_sb"))
    parts.append(sm.block(1.88, -4.95, -1.50, -0.15, 0.48, 0.22, 0.22,
                          PANEL, name="keel_pod_sb_cap"))
    parts.append(sm.window((2.55, -1.50, -4.20), (2.55, -0.10, -4.20),
                           half_w=0.04, half_t=0.13,
                           name="keel_pod_sb_slit"))

    parts.append(sm.block(-1.80, -4.10, -7.30, -5.50, 0.64, 0.56, 0.68, PANEL,
                          name="keel_pod_pt"))
    parts.append(sm.block(-1.82, -4.86, -7.00, -5.80, 0.46, 0.21, 0.21,
                          LIGHT, name="keel_pod_pt_cap"))
    parts.append(sm.window((-2.46, -6.90, -4.10), (-2.46, -5.90, -4.10),
                           half_w=0.04, half_t=0.12,
                           name="keel_pod_pt_slit"))

    parts.append(sm.block(0.35, -5.16, -1.45, -0.55, 0.52, 0.15, 0.12, PANEL,
                          name="keel_hatch"))
    parts.append(sm.block(0.35, -5.31, -1.28, -0.72, 0.30, 0.05, 0.05,
                          ACCENT, bevel=0.0, name="keel_hatch_glow"))

    for i, y in enumerate((-8.20, -3.30, 1.20)):
        parts.append(sm.block(0.0, -5.08, y - 0.28, y + 0.28, 0.70, 0.16, 0.16,
                              LIGHT if i == 1 else HULL,
                              name="keel_skid_%d" % i))
    return parts


def all_modules():
    return [
        ("core", core_module()),
        ("command", command_module()),
        ("dock", dock_module()),
        ("berth", berth_module()),
        ("hab", hab_module()),
        ("cargo", cargo_module()),
        ("reactor", reactor_module()),
        ("radiator", radiator_module()),
        ("sensor", sensor_module()),
        ("wing", wing_module()),
        ("crane", crane_module()),
        ("keel", keel_module()),
    ]


MODULE_INFO = {
    "name": "bastion",
    "title": "heavy bastion",
    "part_prefix": "a_",
    "transform": {
        "flip_y": True,
        "centre": True,
        "offset": (-10.0, 0.0, 0.0),
    },
    "anchor": (-10.0, 0.0, 0.0),
    "connections": [
        "aft main docking harbour at -Y after the 180-degree flip (local +Y)",
        "secondary side berth facing -X after the flip (local +X)",
        "link platform coupling cuff on the inner flank",
        "hab quarter west bridge into the inner flank at world x -9.05..-3.40, y 8.45..10.05",
    ],
    "description": "left-hand parallel hull along Y, rotated 180 degrees about Z so its harbour faces -Y: heavy bastion with command citadel, dock, habitation/commercial decks, cargo, reactor, radiator, sensor, cargo wing, crane and keel.",
    "sub_notes": {
        "core": "bastion continuous three-loft hull with junction belts, flank armour bays, dorsal plates, vent block and ventral cheeks.",
        "command": "stepped four-tier command citadel with visors, twin shoulder buttresses, aft tower, roof dish and mast.",
        "dock": "bow docking harbour (rotated to -Y): 16-sided collar (o.d. 6.20), deep recessed dark basin, orange bore guide strips, four armour lugs, eight collar beacons, six inward-curling claws and two approach rails with channel lamps.",
        "berth": "secondary side berth (rotated to -X): cantilevered deck and pad, orange T guide, control cab, twin gantry posts with clamp arms and four bollards.",
        "hab": "habitation/commercial decks amidships: stacked galleries, orange window rows, roof atriums, port annex and starboard gallery.",
        "cargo": "cargo/fuel cluster: pallet and skirt, four containers, two stacked racks, orange markers, two octagonal fuel tanks with caps, vents and bands.",
        "reactor": "aft engineering/reactor block: stepped reactor deck, twin side coolant housings, stern plate, three 12-sided thruster bells with orange glow discs, stern pods and dorsal deck.",
        "radiator": "framed radiator banks on both aft flanks: five tapering fins per side on a base beam, outer tip rail and orange strip.",
        "sensor": "sensor/comm tower: buttress base, two tiers, two faceted dishes, tall mast with crossbar, two antenna rods and orange beacon.",
        "wing": "cargo wing: root fairing, swept main wing, leading spar, raised/lower panels, three orange strips, tip pod with mast, hanging cargo pod and crate.",
        "crane": "mid truss crane arm: root fairing, twin chords with six diagonal braces, boom head, jib, cable and hanging V-cradle with orange marker.",
        "keel": "ventral keel/support bay: long keel housing and blade, two support pods, ventral hatch with orange glow and three skid blocks.",
    },
}

