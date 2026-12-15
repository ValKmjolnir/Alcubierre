"""Angular titan module vocabulary: fortress spear built from station family forms.

Design statement -- massive, faceted, deliberate.  One continuous stepped hull
carries a fortress citadel, flank hangar bays, a comb of radiator banks and an
octagonal thruster cluster, so the silhouette reads as a single engineered
capital hull from every angle.  Functional story: three capital sockets ride
raised deck platforms on the centreline, two large sockets sit on ventral
sponsons, four small sockets sit on shoulder pads, and the flanks carry armour
belts, recessed hangar doors and heat radiators.  Forbidden: vertical masts,
modelled weapons, smooth cylinders or separated floating hull sections.  Visual
events: orange prow bar, citadel visor, hangar light strips and thruster rims.

Authored in Blender's frame -- nose along +Y, up along +Z.  Every section is
one of kit's 8-point profiles; octagonal rings and bells use 8 segments.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

TITAN_PALETTE = dict(sm.STATION_PALETTE)

HULL_PROFILE = [
    (500.0, 4.0, 6.0, 5.0),
    (470.0, 11.0, 13.0, 11.0),
    (430.0, 18.0, 19.0, 16.0),
    (380.0, 27.0, 25.0, 21.0),
    (320.0, 35.0, 29.0, 25.0),
    (250.0, 39.0, 32.0, 27.0),
    (190.0, 38.0, 32.0, 27.0),
    (130.0, 35.0, 29.0, 25.0),
    (60.0, 41.0, 32.0, 28.0),
    (-20.0, 45.0, 34.0, 30.0),
    (-110.0, 46.0, 35.0, 31.0),
    (-190.0, 45.0, 34.0, 30.0),
    (-270.0, 44.0, 34.0, 30.0),
    (-340.0, 42.0, 33.0, 29.0),
    (-410.0, 41.0, 32.0, 28.0),
    (-440.0, 40.0, 31.0, 27.0),
]

# (x, y, z, up, size) in Blender coordinates; z is the mounting surface.
MOUNTS = [
    (0.0, 320.0, 33.0, 1.0, "capital"),
    (0.0, 28.0, 42.0, 1.0, "capital"),
    (0.0, -250.0, 45.0, 1.0, "capital"),
    (-26.0, -40.0, -36.0, -1.0, "large"),
    (26.0, -40.0, -36.0, -1.0, "large"),
    (-26.0, 202.0, 33.5, 1.0, "small"),
    (26.0, 202.0, 33.5, 1.0, "small"),
    (-26.0, -182.0, 36.5, 1.0, "small"),
    (26.0, -182.0, 36.5, 1.0, "small"),
]

SOCKET_RADII = {
    "capital": (18.5, 13.5),
    "large": (13.0, 9.2),
    "small": (8.0, 5.4),
}


def _spar(p0, p1, s0, s1, material, bevel=0.0, name="spar"):
    return Part(name, kit.strut(p0, p1, s0, s1, kit.section_spar),
                material, bevel)


def _z_ring(x, y, z0, z1, r_out, r_in, segments=8):
    loops = ((z0, r_out), (z0, r_in), (z1, r_in), (z1, r_out))
    verts = []
    for z, r in loops:
        for i in range(segments):
            a = 2.0 * math.pi * i / segments
            verts.append((x + r * math.cos(a), y + r * math.sin(a), z))
    faces = []
    for loop in range(4):
        a = loop * segments
        b = ((loop + 1) % 4) * segments
        for i in range(segments):
            j = (i + 1) % segments
            faces.append((a + i, a + j, b + j, b + i))
    return verts, faces


def hull_module():
    parts = []
    rings = [(y, kit.section8(hw, top, bottom))
             for y, hw, top, bottom in HULL_PROFILE]
    parts.append(Part("hull", kit.loft(rings), HULL, 1.0))

    parts.append(sm.belt(188.0, 206.0, 38.0, 32.0, 27.0, over=1.045,
                         material=PANEL, bevel=0.7, name="belt_bow"))
    parts.append(sm.belt(122.0, 140.0, 35.0, 29.0, 25.0, over=1.05,
                         material=LIGHT, bevel=0.7, name="belt_waist"))
    parts.append(sm.belt(-84.0, -66.0, 44.5, 33.0, 29.0, over=1.04,
                         material=LIGHT, bevel=0.7, name="belt_mid"))
    parts.append(sm.belt(-414.0, -398.0, 41.1, 32.0, 28.0, over=1.04,
                         material=PANEL, bevel=0.7, name="belt_aft"))

    parts.append(sm.block(0.0, -26.0, -330.0, 90.0, 8.0, 7.0, 6.0, PANEL,
                          bevel=0.7, name="keel_housing"))
    parts.append(_spar((0.0, 60.0, -34.0), (0.0, -330.0, -33.0),
                       (3.0, 8.0, 9.0), (2.5, 7.0, 7.0), PANEL,
                       bevel=0.8, name="keel_blade"))

    parts.append(sm.block(0.0, 22.0, 358.0, 452.0, 18.0, 6.0, 14.0, LIGHT,
                          bevel=0.8, name="bow_step_a"))
    parts.append(sm.block(0.0, 12.0, 430.0, 492.0, 7.0, 4.0, 8.0, PANEL,
                          bevel=0.7, name="bow_step_b"))
    for side, tag in ((-1.0, "l"), (1.0, "r")):
        parts.append(_spar((side * 18.8, 372.0, 22.0),
                           (side * 18.8, 438.0, 22.0),
                           (1.5, 3.0, 3.0), (1.5, 3.0, 3.0), ACCENT,
                           name="prow_side_bar_" + tag))
        parts.append(_spar((side * 22.0, 330.0, 8.0),
                           (side * 22.0, 456.0, 8.0),
                           (2.4, 2.4, 2.4), (1.2, 1.2, 1.2), LIGHT,
                           name="antenna_bow_" + tag))
        parts.append(_spar((side * 40.5, -350.0, 0.0),
                           (side * 40.5, -490.0, 0.0),
                           (2.4, 2.4, 2.4), (1.2, 1.2, 1.2), LIGHT,
                           name="antenna_stern_" + tag))
    parts.append(_spar((-8.0, 453.5, 22.0), (8.0, 453.5, 22.0),
                       (2.5, 3.0, 3.0), (2.5, 3.0, 3.0), ACCENT,
                       name="prow_front_bar"))
    return parts


def citadel_module():
    parts = []
    parts.append(sm.block(0.0, 35.0, -105.0, 55.0, 35.0, 7.0, 10.0, HULL,
                          bevel=0.9, name="citadel_base"))
    parts.append(sm.block(0.0, 42.0, -92.0, -16.0, 25.0, 7.0, 6.0, LIGHT,
                          bevel=0.8, name="citadel_tier2"))
    parts.append(sm.block(0.0, 47.5, -82.0, -28.0, 14.0, 5.5, 5.0, PANEL,
                          bevel=0.7, name="citadel_tier3"))
    parts.append(sm.block(0.0, 52.5, -72.0, -38.0, 8.0, 3.5, 4.0, LIGHT,
                          bevel=0.5, name="citadel_cap"))
    for side, tag in ((-1.0, "l"), (1.0, "r")):
        parts.append(sm.block(side * 26.0, 38.5, -98.0, -22.0, 7.0, 5.0, 8.0,
                              PANEL, bevel=0.6, name="citadel_shoulder_" + tag))
        parts.append(_spar((side * 33.4, -88.0, 39.0),
                           (side * 33.4, -32.0, 39.0),
                           (2.2, 2.2, 2.2), (2.2, 2.2, 2.2), ACCENT,
                           name="citadel_side_slit_" + tag))
    parts.append(_spar((-11.0, -14.5, 42.5), (11.0, -14.5, 42.5),
                       (2.5, 4.0, 4.0), (2.5, 4.0, 4.0), ACCENT,
                       name="citadel_visor"))
    return parts


def flank_module():
    parts = []
    for side, tag in ((-1.0, "l"), (1.0, "r")):
        parts.append(sm.block(side * 45.0, 2.0, -70.0, 45.0, 5.0, 13.0, 15.0,
                              LIGHT, bevel=0.7, name="flank_plate_" + tag))
        parts.append(_spar((side * 50.6, -55.0, 6.0),
                           (side * 50.6, 30.0, 6.0),
                           (1.4, 3.0, 3.0), (1.4, 3.0, 3.0), ACCENT,
                           name="flank_seam_" + tag))

        parts.append(sm.block(side * 45.0, 0.0, -235.0, -105.0, 3.5, 12.0,
                              12.0, PANEL, bevel=0.6,
                              name="hangar_door_" + tag))
        parts.append(sm.block(side * 47.5, 11.5, -243.0, -97.0, 4.0, 4.5,
                              5.5, LIGHT, bevel=0.5,
                              name="hangar_lip_top_" + tag))
        parts.append(sm.block(side * 47.5, -11.5, -243.0, -97.0, 4.0, 5.5,
                              4.5, LIGHT, bevel=0.5,
                              name="hangar_lip_bot_" + tag))
        for i, yc in enumerate((-130.0, -170.0, -210.0)):
            parts.append(sm.block(side * 49.0, 0.0, yc - 5.0, yc + 5.0, 3.0,
                                  12.8, 12.8, HULL, bevel=0.4,
                                  name="hangar_rib_%s_%d" % (tag, i)))
        parts.append(_spar((side * 51.8, -225.0, 11.5),
                           (side * 51.8, -115.0, 11.5),
                           (1.8, 2.2, 2.2), (1.8, 2.2, 2.2), ACCENT,
                           name="hangar_strip_" + tag))

        parts.append(_spar((side * 42.5, -380.0, 2.0),
                           (side * 42.5, -270.0, 2.0),
                           (3.5, 6.0, 6.0), (3.5, 6.0, 6.0), PANEL,
                           name="rad_rail_" + tag))
        for i, yc in enumerate((-288.0, -316.0, -344.0, -372.0)):
            parts.append(_spar((side * 42.0, yc, 6.0),
                               (side * 50.0, yc - 6.0, 12.0),
                               (10.0, 2.5, 2.5), (7.5, 1.8, 1.8),
                               LIGHT if i % 2 == 0 else PANEL,
                               bevel=0.4, name="rad_vane_%s_%d" % (tag, i)))
        parts.append(_spar((side * 54.0, -382.0, 11.0),
                           (side * 54.0, -278.0, 11.0),
                           (1.8, 2.2, 2.2), (1.8, 2.2, 2.2), LIGHT,
                           name="rad_tip_rail_" + tag))
    return parts


def engines_module():
    parts = []
    parts.append(sm.block(0.0, 2.0, -462.0, -428.0, 44.0, 34.0, 31.0, HULL,
                          bevel=1.0, name="engine_block"))

    parts.append(Part("engine_sleeve_c", kit.bell(0.0, 0.0, -436.0, -470.0,
                                                  18.0, 23.0, 8), LIGHT, 0.5))
    parts.append(Part("engine_bell_c", kit.bell(0.0, 0.0, -452.0, -495.5,
                                                13.5, 18.5, 8), PANEL, 0.4))
    parts.append(Part("engine_rim_c", kit.annulus(0.0, 0.0, -500.0, -497.0,
                                                  20.0, 16.5, 8), ACCENT, 0.0))
    parts.append(Part("engine_core_c", kit.bell(0.0, 0.0, -499.0, -496.0,
                                                9.5, 9.5, 8), LIGHT, 0.0))

    for i, (cx, cz) in enumerate(((31.0, 16.0), (-31.0, 16.0),
                                  (31.0, -16.0), (-31.0, -16.0))):
        parts.append(Part("engine_bell_%d" % i,
                          kit.bell(cx, cz, -444.0, -479.0, 7.5, 10.5, 8),
                          PANEL, 0.4))
        parts.append(Part("engine_rim_%d" % i,
                          kit.annulus(cx, cz, -483.0, -480.0, 12.5, 9.5, 8),
                          ACCENT, 0.0))
        parts.append(Part("engine_core_%d" % i,
                          kit.bell(cx, cz, -482.0, -479.8, 6.0, 6.0, 8),
                          LIGHT, 0.0))
    return parts


def hardpoints_module():
    parts = []
    parts.append(sm.block(0.0, 28.0, 285.0, 355.0, 35.0, 5.0, 9.0, HULL,
                          bevel=0.9, name="pad_bow"))
    parts.append(sm.block(0.0, 40.0, -292.0, -212.0, 35.0, 5.0, 10.0, HULL,
                          bevel=0.9, name="pad_aft"))
    for side, tag in ((-1.0, "l"), (1.0, "r")):
        parts.append(sm.block(side * 26.0, -30.0, -80.0, 0.0, 25.0, 5.0, 6.0,
                              HULL, bevel=0.9, name="pad_sponson_" + tag))
        parts.append(sm.block(side * 26.0, 28.0, 178.0, 226.0, 16.0, 5.5,
                              10.0, HULL, bevel=0.6,
                              name="pad_small_bow_" + tag))
        parts.append(sm.block(side * 26.0, 30.5, -206.0, -158.0, 16.0, 6.0,
                              12.0, HULL, bevel=0.6,
                              name="pad_small_aft_" + tag))

    for i, (x, y, z, up, size) in enumerate(MOUNTS):
        r_out, r_in = SOCKET_RADII[size]
        ring = _z_ring(x, y, z - up * 1.0, z + up * 2.8, r_out, r_in, 8)
        parts.append(Part("socket_%d_ring" % i, ring, LIGHT, 0.3))
        z0 = z - up * 0.4
        z1 = z + up * 1.2
        cap = kit.disc(x, y, min(z0, z1), max(z0, z1), r_in * 0.92, 8)
        parts.append(Part("socket_%d_cap" % i, cap, PANEL, 0.0))
    return parts


def all_modules():
    return [
        ("hull", hull_module()),
        ("citadel", citadel_module()),
        ("flank", flank_module()),
        ("engines", engines_module()),
        ("hardpoints", hardpoints_module()),
    ]


def make_materials():
    return {key: kit.material("Titan" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in TITAN_PALETTE.items()}
