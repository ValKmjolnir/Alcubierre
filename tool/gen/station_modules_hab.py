"""Station main module: habitation quarter (hab).

A third main module that sits in the forward centre gap between the two
parallel hulls, bridging the link platform with gangways into both hulls.
Stacked residential galleries rise steeply from a lofted base hull; rows of
orange window bands, balcony ledges, rooftop garden terraces, a stepped
octagonal atrium skylight, service tanks and low comm gear make the
habitation role readable from every side.

Authored in local station coordinates around the module centre (X = 0,
Z = 0); the registry places it with a translation.  Every shell uses 8-point
sections, round elements use at most 16 segments, and add-on blocks either
sink into their parent or stand 0.02-0.05 proud so no visible faces share a
plane.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part


def z_drum(cx, cy, z0, z1, r0, r1, material, segments=8, bevel=0.0,
           name="hab_drum"):
    """Octagonal vertical drum or frustum: service tanks, caps and vents."""
    verts = []
    for z, r in ((z0, r0), (z1, r1)):
        for i in range(segments):
            a = 2.0 * math.pi * i / segments
            verts.append((cx + r * math.cos(a), cy + r * math.sin(a), z))
    return Part(name, (verts, kit._loft_faces(2, segments)), material, bevel)


def window_row(side, face_x, z, spans, half_w=0.055, half_t=0.15,
               tag="win"):
    """Row of orange window bands along Y on a side wall at x = +/-face_x."""
    parts = []
    cx = side * (face_x + 0.015)
    for i, (y0, y1) in enumerate(spans):
        parts.append(sm.window((cx, y0, z), (cx, y1, z),
                               half_w=half_w, half_t=half_t,
                               name="hab_%s_%d_%d" % (
                                   tag, 0 if side < 0 else 1, i)))
    return parts


# ----------------------------------------------------------------- shell --

def shell_module():
    """Lofted base hull, belts, prow concourse bay and ventral keel."""
    parts = []
    parts.append(sm.hull([
        (-4.90, 3.20, 1.55, 1.90),
        (-3.60, 3.95, 1.95, 2.35),
        (-1.40, 4.25, 2.15, 2.65),
        (1.40, 4.25, 2.20, 2.65),
        (3.55, 3.90, 2.00, 2.40),
        (4.90, 3.05, 1.60, 1.95),
    ], bevel=0.03, name="hab_hull"))
    parts.append(sm.belt(-4.88, -4.58, 3.20, 1.55, 1.90, over=1.055,
                         material=PANEL, name="hab_belt_aft"))
    parts.append(sm.belt(4.34, 4.62, 3.30, 1.72, 2.10, over=1.05,
                         material=LIGHT, name="hab_belt_fore"))

    # Forward concourse bay: recessed entrance block with a broad visor.
    parts.append(sm.block(0.0, 1.20, 4.55, 5.55, 1.70, 1.22, 1.05, PANEL,
                          bevel=0.03, name="hab_prow_bay"))
    parts.append(sm.block(0.0, 2.36, 4.78, 5.28, 1.32, 0.26, 0.20, LIGHT,
                          bevel=0.02, name="hab_prow_cap"))
    parts.append(sm.window((-1.25, 5.52, 1.62), (1.25, 5.52, 1.62),
                           half_w=0.055, half_t=0.20,
                           name="hab_prow_visor"))
    for side, tag in ((-1.0, "w"), (1.0, "e")):
        parts.append(sm.window((side * 1.72, 4.98, 1.35),
                               (side * 1.72, 5.38, 1.35),
                               half_w=0.05, half_t=0.14,
                               name="hab_prow_slit_" + tag))
    parts.append(sm.block(0.0, 0.55, 5.20, 5.72, 0.95, 0.30, 0.42, LIGHT,
                          bevel=0.02, name="hab_prow_step"))
    parts.append(sm.window((-0.70, 5.74, 0.62), (0.70, 5.74, 0.62),
                           half_w=0.05, half_t=0.10,
                           name="hab_prow_step_bar"))

    # Ventral keel housing, blade, hatch and support pods.
    parts.append(sm.block(0.0, -2.75, -4.25, 4.05, 1.10, 0.80, 0.80, PANEL,
                          bevel=0.025, name="hab_keel_housing"))
    parts.append(sm.beam([(0.0, -2.75, -3.12), (0.0, 0.40, -3.78),
                          (0.0, 4.25, -4.08)],
                         0.40, 0.40, 0.30, [1.0, 0.82, 0.42], HULL,
                         bevel=0.015, name="hab_keel_blade"))
    parts.append(sm.oct_disc(0.0, -3.35, -3.68, -3.45, 0.52, PANEL,
                             name="hab_keel_hatch"))
    parts.append(sm.oct_disc(0.0, -3.35, -3.76, -3.62, 0.27, ACCENT,
                             name="hab_keel_hatch_glow"))
    for side, tag in ((-1.0, "w"), (1.0, "e")):
        parts.append(sm.block(side * 1.55, -2.98, -3.40, 1.90, 0.58,
                              0.42, 0.46, LIGHT, bevel=0.02,
                              name="hab_keel_pod_" + tag))
        parts.append(sm.block(side * 1.55, -3.46, -2.20, 0.80, 0.12,
                              0.06, 0.06, ACCENT, bevel=0.0,
                              name="hab_keel_pod_slit_" + tag))
    return parts


# -------------------------------------------------------------- galleries --

def galleries_module():
    """Stepped residential galleries with orange window rows and ledges."""
    parts = []
    parts.append(sm.block(0.0, 2.15, -3.95, 4.10, 3.35, 1.85, 0.60, HULL,
                          bevel=0.03, name="hab_gallery_1"))
    parts.append(sm.block(0.20, 3.65, -3.10, 3.25, 2.55, 1.30, 0.45, LIGHT,
                          bevel=0.025, name="hab_gallery_2"))
    parts.append(sm.block(-0.15, 4.65, -2.20, 2.35, 1.80, 0.95, 0.35,
                          PANEL, bevel=0.02, name="hab_gallery_3"))
    parts.append(sm.block(0.10, 5.35, -1.30, 1.50, 1.05, 0.62, 0.30, LIGHT,
                          bevel=0.018, name="hab_crown"))

    # Tier 1: two gallery rows per side.
    upper1 = ((-3.40, -2.05), (-1.75, -0.40), (-0.10, 1.25),
              (1.60, 2.95))
    lower1 = ((-3.15, -1.65), (-1.25, 0.25), (0.65, 2.15),
              (2.55, 3.35))
    for side in (-1.0, 1.0):
        parts += window_row(side, 3.35, 3.40, upper1, half_w=0.06,
                            half_t=0.16, tag="ward1_hi")
        parts += window_row(side, 3.35, 2.42, lower1, half_w=0.055,
                            half_t=0.14, tag="ward1_lo")

    # Tier 2: three windows per side plus fore/aft visors.
    upper2 = ((-2.60, -1.25), (-0.85, 0.50), (0.90, 2.25))
    for side in (-1.0, 1.0):
        parts += window_row(side, 2.55, 4.18, upper2, half_w=0.055,
                            half_t=0.15, tag="ward2")
    parts.append(sm.window((-1.70, 3.27, 4.18), (1.70, 3.27, 4.18),
                           half_w=0.06, half_t=0.17,
                           name="hab_visor_2_fore"))
    parts.append(sm.window((-1.70, -3.12, 4.18), (1.70, -3.12, 4.18),
                           half_w=0.06, half_t=0.17,
                           name="hab_visor_2_aft"))

    # Tier 3: two windows per side plus fore/aft visors.
    wins3 = ((-1.80, -0.75), (-0.35, 0.70), (1.05, 1.95))
    for side in (-1.0, 1.0):
        parts += window_row(side, 1.80, 5.10, wins3, half_w=0.05,
                            half_t=0.14, tag="ward3")
    parts.append(sm.window((-1.25, 2.37, 5.10), (1.25, 2.37, 5.10),
                           half_w=0.055, half_t=0.15,
                           name="hab_visor_3_fore"))
    parts.append(sm.window((-1.25, -2.22, 5.10), (1.25, -2.22, 5.10),
                           half_w=0.055, half_t=0.15,
                           name="hab_visor_3_aft"))

    # Crown: single broad window band per side and a forward band.
    for side, tag in ((-1.0, "w"), (1.0, "e")):
        parts += window_row(side, 1.05, 5.52, ((-0.85, 0.95),),
                            half_w=0.045, half_t=0.11, tag="crown_" + tag)
    parts.append(sm.window((-0.70, 1.52, 5.52), (0.70, 1.52, 5.52),
                           half_w=0.05, half_t=0.13,
                           name="hab_crown_visor_fore"))

    # Balcony ledges under the tier-1 upper row, with support brackets.
    for side, tag in ((-1.0, "w"), (1.0, "e")):
        for i, (y0, y1) in enumerate(((-3.55, -0.30), (0.05, 3.30))):
            parts.append(sm.block(side * 3.48, 3.05, y0, y1, 0.26,
                                  0.09, 0.08, LIGHT, bevel=0.012,
                                  name="hab_balcony_%s_%d" % (tag, i)))
        for i, y in enumerate((-3.00, 2.75)):
            parts.append(sm.block(side * 3.40, 2.75, y - 0.16, y + 0.16,
                                  0.14, 0.28, 0.22, PANEL, bevel=0.012,
                                  name="hab_balcony_rib_%s_%d" % (tag, i)))
    return parts


# --------------------------------------------------------------- terraces --

def terraces_module():
    """Garden terraces and planters on the base-top and gallery-2 shoulders."""
    parts = []
    # Base-hull top shoulders (hull top ~1.95-2.20).
    terrace_defs = (
        (-1.0, -3.55, -0.95, "w_aft"),
        (1.0, -1.55, -0.90, "e_short"),
        (-1.0, 2.00, 4.00, "w_fore"),
        (1.0, 3.35, 4.05, "e_fore"),
    )
    for side, y0, y1, tag in terrace_defs:
        parts.append(sm.block(side * 3.80, 2.05, y0, y1, 0.36, 0.25, 0.20,
                              LIGHT, bevel=0.015,
                              name="hab_terrace_" + tag))
    planter_defs = (
        (-1.0, -3.20, -2.40, "w_aft_a"),
        (-1.0, -2.05, -1.25, "w_aft_b"),
        (1.0, -1.38, -1.02, None),
        (-1.0, 2.25, 3.05, "w_fore_a"),
        (-1.0, 3.30, 3.85, "w_fore_b"),
        (1.0, 3.55, 3.92, None),
    )
    tree_idx = 0
    for side, y0, y1, tag in planter_defs:
        if tag is None:
            continue
        parts.append(sm.block(side * 3.80, 2.26, y0, y1, 0.22, 0.22, 0.16,
                              HULL, bevel=0.012,
                              name="hab_planter_" + tag))
        cy = (y0 + y1) * 0.5
        parts.append(z_drum(side * 3.80, cy, 2.38, 2.86, 0.21, 0.10,
                            HULL if tree_idx % 2 == 0 else LIGHT,
                            name="hab_garden_pod_%d" % tree_idx))
        tree_idx += 1
    parts.append(sm.block(1.0 * 3.80, 2.26, -1.36, -1.04, 0.20, 0.20, 0.14,
                          HULL, bevel=0.012, name="hab_planter_e_short"))
    parts.append(z_drum(3.80, -1.20, 2.38, 2.80, 0.19, 0.09, LIGHT,
                        name="hab_garden_pod_e"))
    parts.append(sm.block(3.80, 2.24, 3.55, 3.92, 0.18, 0.18, 0.14, HULL,
                          bevel=0.01, name="hab_planter_e_fore"))

    # Gallery-2 shoulder terraces around the tier-3 block (g2 top = 4.95).
    for side, tag in ((-1.0, "w"), (1.0, "e")):
        for i, (y0, y1) in enumerate(((-2.75, -0.25), (0.15, 2.85))):
            parts.append(sm.block(side * 2.16, 4.98, y0, y1, 0.30,
                                  0.12, 0.10, LIGHT, bevel=0.012,
                                  name="hab_upper_terrace_%s_%d" % (tag, i)))
        parts.append(sm.block(side * 2.40, 5.09, -2.55, 2.65, 0.055,
                              0.05, 0.06, ACCENT, bevel=0.0,
                              name="hab_upper_terrace_edge_" + tag))
        parts.append(sm.block(side * 2.16, 5.16, -2.10, -1.20, 0.17,
                              0.20, 0.14, HULL, bevel=0.01,
                              name="hab_upper_planter_%s_a" % tag))
        parts.append(z_drum(side * 2.16, -1.65, 5.28, 5.66, 0.18, 0.09,
                            LIGHT if side > 0 else HULL,
                            name="hab_upper_garden_%s_a" % tag))
        parts.append(sm.block(side * 2.16, 5.16, 0.55, 1.50, 0.17,
                              0.20, 0.14, HULL, bevel=0.01,
                              name="hab_upper_planter_%s_b" % tag))
        parts.append(z_drum(side * 2.16, 1.02, 5.28, 5.66, 0.18, 0.09,
                            HULL if side > 0 else LIGHT,
                            name="hab_upper_garden_%s_b" % tag))
    return parts


# ------------------------------------------------------------------- roof --

def roof_module():
    """Atrium skylight, roof tanks, vents, dish, masts and roof strips."""
    parts = []
    # Stepped octagonal atrium skylight on the crown.
    parts.append(sm.oct_disc(-0.35, 0.15, 5.84, 6.22, 1.02, PANEL,
                             name="hab_atrium_base"))
    parts.append(sm.oct_disc(-0.35, 0.15, 6.16, 6.52, 0.76, LIGHT,
                             name="hab_atrium_mid"))
    parts.append(sm.oct_disc(-0.35, 0.15, 6.46, 6.70, 0.46, ACCENT,
                             name="hab_atrium_glass"))
    parts.append(sm.oct_disc(-0.35, 0.15, 6.65, 6.78, 0.20, LIGHT,
                             name="hab_atrium_cap"))

    # Twin service tanks on the aft roof of tier 3 (g3 top = 5.60).
    for cx, cy, mat, tag in ((-0.95, -1.72, LIGHT, "a"),
                             (0.85, -1.72, PANEL, "b")):
        parts.append(z_drum(cx, cy, 5.48, 6.30, 0.40, 0.40, mat,
                            name="hab_roof_tank_" + tag))
        parts.append(z_drum(cx, cy, 6.26, 6.52, 0.40, 0.24, HULL,
                            name="hab_roof_tank_cap_" + tag))
        parts.append(z_drum(cx, cy, 6.48, 6.62, 0.24, 0.12, ACCENT,
                            name="hab_roof_tank_vent_" + tag))
        parts.append(z_drum(cx, cy, 5.72, 5.88, 0.44, 0.44, PANEL,
                            name="hab_roof_tank_band_" + tag))

    # Roof vent block and a low comm dish on the forward roof of tier 3.
    parts.append(sm.block(0.85, 5.58, 1.62, 2.12, 0.42, 0.36, 0.28, PANEL,
                          bevel=0.018, name="hab_roof_vent"))
    parts.append(sm.block(0.85, 5.90, 1.74, 2.00, 0.26, 0.10, 0.10, LIGHT,
                          bevel=0.0, name="hab_roof_vent_cap"))
    parts.append(sm.window((0.60, 1.87, 5.93), (1.10, 1.87, 5.93),
                           half_w=0.05, half_t=0.05,
                           name="hab_roof_vent_slit"))
    parts.append(sm.block(-0.95, 5.62, 1.55, 2.15, 0.48, 0.30, 0.24, HULL,
                          bevel=0.015, name="hab_dish_mount"))
    parts.append(sm.oct_disc(-0.95, 1.85, 5.86, 6.02, 0.46, LIGHT,
                             name="hab_roof_dish"))
    parts.append(sm.mast((-0.95, 1.85, 5.98), (-1.02, 2.02, 6.62), 0.05,
                         PANEL, "hab_roof_dish_mast"))
    parts.append(sm.mast((0.72, 0.92, 5.86), (0.86, 1.10, 7.02), 0.055,
                         LIGHT, "hab_roof_mast_fore"))
    parts.append(sm.mast((-1.52, -1.55, 5.54), (-1.66, -1.76, 6.72), 0.05,
                         PANEL, "hab_roof_mast_aft"))

    # Roof skylight / edge strips (orange accents readable from above).
    for x, tag in ((-1.50, "w"), (1.52, "e")):
        parts.append(sm.block(x, 5.57, -1.05, 1.15, 0.08, 0.055, 0.05,
                              ACCENT, bevel=0.0, name="hab_roof_strip_" + tag))
    for side, tag in ((-1.0, "w"), (1.0, "e")):
        x = side * 3.05 if side > 0 else -2.85
        for i, (y0, y1) in enumerate(((-3.05, -1.25), (1.45, 3.05))):
            parts.append(sm.block(x, 3.96, y0, y1, 0.09, 0.055, 0.05,
                                  ACCENT, bevel=0.0,
                                  name="hab_roof_edge_%s_%d" % (tag, i)))
    return parts


# ------------------------------------------------------------------ annex --

def annex_module():
    """Side annex pods on the base hull: stacked galleries and entry bays."""
    parts = []
    # West annex: stacked gallery sitting above the neighbour radiator bank.
    parts.append(sm.block(-4.70, 1.46, -0.85, 1.85, 0.58, 1.04, 1.16, HULL,
                          bevel=0.025, name="hab_annex_west"))
    parts.append(sm.block(-4.93, 2.32, -0.48, 1.48, 0.32, 0.34, 0.26, LIGHT,
                          bevel=0.018, name="hab_annex_west_cap"))
    for i, (y0, y1) in enumerate(((-0.55, 0.35), (0.65, 1.55))):
        parts.append(sm.window((-5.275, y0, 1.55), (-5.275, y1, 1.55),
                               half_w=0.055, half_t=0.16,
                               name="hab_annex_west_win_%d" % i))
    parts.append(sm.window((-5.27, -0.22, 2.38), (-5.27, 1.22, 2.38),
                           half_w=0.05, half_t=0.11,
                           name="hab_annex_west_cap_win"))
    parts.append(sm.window((-5.05, 1.87, 1.35), (-4.35, 1.87, 1.35),
                           half_w=0.05, half_t=0.14,
                           name="hab_annex_west_front_win"))

    # East annex: forward stacked gallery on the base hull shoulder.
    parts.append(sm.block(4.62, 1.45, 0.45, 3.15, 0.55, 1.15, 1.20, HULL,
                          bevel=0.025, name="hab_annex_east"))
    parts.append(sm.block(4.84, 2.46, 0.78, 2.82, 0.32, 0.32, 0.26, PANEL,
                          bevel=0.018, name="hab_annex_east_cap"))
    for i, (y0, y1) in enumerate(((0.65, 1.45), (1.75, 2.55))):
        parts.append(sm.window((5.185, y0, 1.58), (5.185, y1, 1.58),
                               half_w=0.055, half_t=0.16,
                               name="hab_annex_east_win_%d" % i))
    parts.append(sm.window((5.14, 1.02, 2.50), (5.14, 2.58, 2.50),
                           half_w=0.05, half_t=0.11,
                           name="hab_annex_east_cap_win"))
    parts.append(sm.window((4.25, 3.17, 1.55), (4.95, 3.17, 1.55),
                           half_w=0.05, half_t=0.14,
                           name="hab_annex_east_front_win"))
    return parts


# --------------------------------------------------------------- services --

def services_module():
    """Flank rails, thermal louvres, aft service tanks and side armour bays."""
    parts = []
    for side, tag in ((-1.0, "w"), (1.0, "e")):
        # Hull flank rail with orange bands.
        parts.append(sm.beam([(side * 4.22, -3.45, -0.55),
                              (side * 4.22, 3.45, -0.55)],
                             0.12, 0.22, 0.20, [1.0, 1.0], LIGHT,
                             bevel=0.0, name="hab_flank_rail_" + tag))
        for i, y in enumerate((-2.60, -0.10, 2.40)):
            parts.append(sm.block(side * 4.34, -0.55, y - 0.12, y + 0.12,
                                  0.05, 0.10, 0.10, ACCENT, bevel=0.0,
                                  name="hab_flank_band_%s_%d" % (tag, i)))
        # Three thermal louvre vanes on the lower flank.
        for i, y in enumerate((0.90, 1.50, 2.10)):
            parts.append(sm.beam([(side * 4.02, y, -1.45),
                                  (side * 5.05, y - 0.12, -1.25)],
                                 0.40, 0.11, 0.09, [1.0, 0.78],
                                 LIGHT if i % 2 == 0 else PANEL,
                                 bevel=0.0,
                                 name="hab_louvre_%s_%d" % (tag, i)))
        parts.append(sm.beam([(side * 5.06, 0.52, -1.28),
                              (side * 5.06, 2.52, -1.28)],
                             0.08, 0.14, 0.12, [1.0, 1.0], PANEL,
                             bevel=0.0, name="hab_louvre_rail_" + tag))

        # Aft shoulder service tank.
        cx = side * 3.12
        parts.append(z_drum(cx, -4.42, 1.90, 3.24, 0.40, 0.40,
                            LIGHT if side > 0 else PANEL,
                            name="hab_service_tank_" + tag))
        parts.append(z_drum(cx, -4.42, 3.20, 3.52, 0.40, 0.24, HULL,
                            name="hab_service_tank_cap_" + tag))
        parts.append(z_drum(cx, -4.42, 3.48, 3.64, 0.24, 0.12, ACCENT,
                            name="hab_service_tank_vent_" + tag))
        parts.append(z_drum(cx, -4.42, 2.48, 2.68, 0.44, 0.44, PANEL,
                            name="hab_service_tank_band_" + tag))

    # Forward side armour bays below the annexes.
    parts.append(sm.block(4.42, -1.08, 1.55, 3.95, 0.38, 1.15, 1.15, PANEL,
                          bevel=0.02, name="hab_flank_bay_east"))
    parts.append(sm.window((4.82, 1.95, -1.05), (4.82, 3.55, -1.05),
                           half_w=0.05, half_t=0.15,
                           name="hab_flank_bay_east_slit"))
    parts.append(sm.block(-4.42, -1.08, 2.25, 4.15, 0.38, 1.15, 1.15, PANEL,
                          bevel=0.02, name="hab_flank_bay_west"))
    parts.append(sm.window((-4.82, 2.60, -1.05), (-4.82, 3.85, -1.05),
                           half_w=0.05, half_t=0.15,
                           name="hab_flank_bay_west_slit"))
    return parts


# ------------------------------------------------------------------- link --

def link_module():
    """Gangway corridor to the link platform and bridges into both hulls."""
    parts = []
    # Main gangway from the link deck north edge into the aft vestibule.
    parts.append(sm.block(-2.20, 0.95, -9.25, -4.65, 0.95, 0.85, 0.65, HULL,
                          bevel=0.025, name="hab_link_corridor"))
    parts.append(sm.block(-2.20, 1.72, -8.95, -4.72, 0.78, 0.20, 0.16,
                          PANEL, bevel=0.015, name="hab_link_roof"))
    parts.append(sm.window((-3.17, -8.70, 1.08), (-3.17, -4.75, 1.08),
                           half_w=0.05, half_t=0.11,
                           name="hab_link_rail_w"))
    parts.append(sm.window((-1.23, -8.70, 1.08), (-1.23, -4.75, 1.08),
                           half_w=0.05, half_t=0.11,
                           name="hab_link_rail_e"))
    for i, y in enumerate((-7.50, -5.90)):
        parts.append(sm.block(-2.20, 0.15, y, y + 0.35, 1.02, 0.35, 0.55,
                              PANEL, bevel=0.015,
                              name="hab_link_rib_%d" % i))

    # Aft vestibule where the gangway enters the base hull.
    parts.append(sm.block(-2.20, 1.00, -5.35, -4.55, 1.15, 1.15, 1.05, PANEL,
                          bevel=0.025, name="hab_aft_vestibule"))
    parts.append(sm.block(-2.20, 2.02, -5.20, -4.80, 0.92, 0.30, 0.20,
                          LIGHT, bevel=0.018, name="hab_aft_vestibule_cap"))
    parts.append(sm.window((-3.05, -5.37, 1.55), (-1.35, -5.37, 1.55),
                           half_w=0.055, half_t=0.14,
                           name="hab_aft_lintel"))

    # East bridge: from the base hull into the hub bow dock drum.
    parts.append(sm.block(5.62, -0.45, -3.35, -1.75, 2.02, 0.85, 0.85, HULL,
                          bevel=0.03, name="hab_bridge_hub"))
    parts.append(sm.block(5.40, 0.35, -3.15, -1.95, 1.55, 0.26, 0.20, LIGHT,
                          bevel=0.02, name="hab_bridge_hub_cap"))
    parts.append(sm.block(4.20, -0.25, -3.60, -1.50, 0.42, 0.92, 0.98, PANEL,
                          bevel=0.02, name="hab_bridge_hub_collar"))
    parts.append(sm.window((4.20, -3.37, -0.45), (6.60, -3.37, -0.45),
                           half_w=0.05, half_t=0.11,
                           name="hab_bridge_hub_strip_s"))
    parts.append(sm.window((4.20, -1.73, -0.45), (6.60, -1.73, -0.45),
                           half_w=0.05, half_t=0.11,
                           name="hab_bridge_hub_strip_n"))
    parts.append(sm.window((4.80, -2.55, 0.60), (6.40, -2.55, 0.60),
                           half_w=0.06, half_t=0.05,
                           name="hab_bridge_hub_top_strip"))
    parts.append(sm.beam([(4.00, -2.55, -1.65), (6.30, -2.55, -1.18)],
                         0.28, 0.20, 0.16, [1.0, 0.85], PANEL,
                         bevel=0.0, name="hab_bridge_hub_strut"))

    # West bridge: from the base hull into the bastion inner flank, above
    # the neighbour radiator bank.
    parts.append(sm.block(-6.42, 1.63, -3.40, -1.80, 2.83, 0.61, 0.60, HULL,
                          bevel=0.03, name="hab_bridge_bastion"))
    parts.append(sm.block(-5.60, 2.11, -3.18, -2.02, 2.05, 0.25, 0.18, LIGHT,
                          bevel=0.02, name="hab_bridge_bastion_cap"))
    parts.append(sm.window((-7.60, -3.42, 1.62), (-4.20, -3.42, 1.62),
                           half_w=0.05, half_t=0.10,
                           name="hab_bridge_bastion_strip_s"))
    parts.append(sm.window((-7.60, -1.78, 1.62), (-4.20, -1.78, 1.62),
                           half_w=0.05, half_t=0.10,
                           name="hab_bridge_bastion_strip_n"))
    parts.append(sm.window((-7.20, -2.60, 2.35), (-4.55, -2.60, 2.35),
                           half_w=0.06, half_t=0.05,
                           name="hab_bridge_bastion_top_strip"))
    parts.append(sm.beam([(-4.05, -2.60, 0.62), (-6.15, -2.60, 0.96)],
                         0.26, 0.18, 0.16, [1.0, 0.85], PANEL,
                         bevel=0.0, name="hab_bridge_bastion_strut"))
    return parts


def all_modules():
    return [
        ("hab_shell", shell_module()),
        ("hab_galleries", galleries_module()),
        ("hab_terraces", terraces_module()),
        ("hab_roof", roof_module()),
        ("hab_annex", annex_module()),
        ("hab_services", services_module()),
        ("hab_links", link_module()),
    ]


MODULE_INFO = {
    "name": "hab",
    "title": "habitation quarter",
    "part_prefix": "",
    "transform": {
        "flip_y": False,
        "centre": False,
        "offset": (0.20, 11.85, 0.0),
    },
    "anchor": (0.20, 11.85, 0.0),
    "connections": [
        "aft gangway into the link platform north edge at local (-2.20, -9.25..-4.65, 0.30..1.80)",
        "east bridge into the hub bow dock drum at local x 3.60..7.64, y -3.35..-1.75, z -1.30..0.40",
        "west bridge into the bastion inner flank at local x -9.25..-3.60, y -3.40..-1.80, z 1.03..2.24",
    ],
    "description": "forward-centre habitation quarter: lofted base hull with prow concourse visor and ventral keel, four stepped residential gallery tiers with orange window rows and balcony ledges, garden terraces and planters, stepped octagonal atrium skylight, roof tanks/dish/masts, side annex galleries, thermal louvres, service tanks, and three connecting gangways.",
    "sub_notes": {
        "hab_shell": "lofted base hull with fore/aft belts, padded prow concourse bay with orange visor and entry step, ventral keel housing/blade/hatch and two support pods.",
        "hab_galleries": "four stepped gallery tiers (HULL/LIGHT/PANEL/LIGHT) with two rows of orange side window bands on tier 1, single rows on tiers 2-4, fore/aft visors and balcony ledges with brackets.",
        "hab_terraces": "garden terraces and planter beds with octagonal garden pods on the base-hull shoulders and the gallery-2 shoulders, edged by orange path strips.",
        "hab_roof": "stepped octagonal atrium skylight, twin roof service tanks with vents and bands, roof vent, low comm dish, masts, and orange roof strips on the tier-1/3 shoulders.",
        "hab_annex": "west stacked gallery annex above the neighbour radiator line and east forward stacked gallery annex, each with a cap block and orange window bands.",
        "hab_services": "hull flank rails with orange bands, three-vane thermal louvres with tip rails per side, aft shoulder service tanks, and forward side armour bays with slits.",
        "hab_links": "covered gangway from the link platform into an aft vestibule, plus east and west bridges with caps, collars, orange guide strips and underside struts into the hub dock drum and bastion flank.",
    },
}
