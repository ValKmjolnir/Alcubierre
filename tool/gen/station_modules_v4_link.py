"""Station v4 link module: transverse platform bridging the two parallel hulls.

The module spans X between the hub hull (+X) and the bastion hull (-X) at the
shared mid-axis.  Main deck, armoured walkways, end coupling cuffs, central
stepped control hub, underside trusses and conduits follow the same four
materials and 8-point sections as the rest of the station.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part


def xblock(x0, x1, cy, cz, half_w, top, bottom, material,
           bevel=0.02, name="link_block"):
    length = x1 - x0
    verts, faces = kit.pod(0.0, 0.0, -length * 0.5, length * 0.5,
                           half_w, top, bottom, end_scale=0.94, pinch=0.04,
                           profile=kit.section_spar)
    base_x = (x0 + x1) * 0.5
    verts = [(ly + base_x, lx + cy, lz + cz) for lx, ly, lz in verts]
    return Part(name, (verts, faces), material, bevel)


def link_module():
    parts = []
    parts.append(xblock(-9.8, 9.8, 0.0, 0.0, 2.90, 1.50, 1.20, HULL,
                        bevel=0.035, name="link_deck"))
    parts.append(xblock(-8.4, 8.4, 0.0, 1.58, 2.30, 0.34, 0.30, LIGHT,
                        bevel=0.02, name="link_deck_plate"))
    parts.append(xblock(-8.2, 8.2, 0.0, -1.90, 1.50, 0.60, 0.90, PANEL,
                        bevel=0.025, name="link_keel"))

    parts.append(sm.block(0.0, 2.15, -2.20, 2.20, 2.60, 1.05, 1.00, HULL,
                          bevel=0.03, name="link_hub_0"))
    parts.append(sm.block(0.0, 3.00, -1.70, 1.70, 1.85, 0.55, 0.50, LIGHT,
                          bevel=0.025, name="link_hub_1"))
    parts.append(sm.block(0.0, 3.50, -1.20, 1.20, 1.15, 0.30, 0.28, PANEL,
                          bevel=0.02, name="link_hub_2"))
    parts.append(xblock(-1.80, 1.80, 2.24, 2.72, 0.10, 0.16, 0.16, ACCENT,
                        bevel=0.0, name="link_hub_visor_a"))
    parts.append(xblock(-1.80, 1.80, -2.24, 2.72, 0.10, 0.16, 0.16, ACCENT,
                        bevel=0.0, name="link_hub_visor_b"))
    parts.append(xblock(-0.9, 0.9, 0.0, 3.84, 0.13, 0.05, 0.05, ACCENT,
                        bevel=0.0, name="link_hub_top_strip"))
    parts.append(sm.oct_disc(0.85, -0.55, 3.84, 4.00, 0.52, name="link_hub_dish"))
    parts.append(sm.mast((-0.95, 0.75, 3.82), (-1.20, 1.05, 5.05), 0.06,
                         PANEL, "link_hub_mast_a"))
    parts.append(sm.mast((-1.35, -0.35, 2.86), (-1.60, -0.45, 3.85), 0.055,
                         LIGHT, "link_hub_mast_b"))

    for side in (-1.0, 1.0):
        x0, x1 = (3.15, 7.55) if side > 0 else (-7.55, -3.15)
        parts.append(xblock(x0, x1, 0.0, 1.95, 1.90, 0.22, 0.20, PANEL,
                            bevel=0.015, name="link_walk_%d" % side))
        parts.append(xblock(x0 + 0.25, x1 - 0.25, 2.02, 2.18, 0.09, 0.06, 0.06,
                            ACCENT, bevel=0.0, name="link_walk_edge_a_%d" % side))
        parts.append(xblock(x0 + 0.25, x1 - 0.25, -2.02, 2.18, 0.09, 0.06, 0.06,
                            ACCENT, bevel=0.0, name="link_walk_edge_b_%d" % side))
        parts.append(sm.block(side * 5.30, 2.52, -0.85, 0.85, 0.72, 0.36, 0.32,
                              LIGHT, bevel=0.015,
                              name="link_walk_pod_%d" % side))
        parts.append(xblock(x0 + 0.4, x1 - 0.4, 0.0, 2.22, 0.28, 0.085, 0.085,
                            PANEL, bevel=0.0, name="link_walk_hatch_%d" % side))

        cx0, cx1 = (7.05, 9.45) if side > 0 else (-9.45, -7.05)
        parts.append(xblock(cx0, cx1, 0.0, 0.35, 3.18, 2.15, 1.85, HULL,
                            bevel=0.03, name="link_cuff_%d" % side))
        parts.append(xblock(cx0 + 0.22, cx1 - 0.22, 0.0, 2.55, 2.55, 0.28, 0.24,
                            LIGHT, bevel=0.015, name="link_cuff_cap_%d" % side))
        parts.append(xblock(cx0 + 0.15, cx1 - 0.15, 3.21, 0.75, 0.32, 0.10, 0.10,
                            ACCENT, bevel=0.0, name="link_cuff_slit_a_%d" % side))
        parts.append(xblock(cx0 + 0.15, cx1 - 0.15, -3.21, 0.75, 0.32, 0.10, 0.10,
                            ACCENT, bevel=0.0, name="link_cuff_slit_b_%d" % side))
        parts.append(sm.block(side * 8.25, -2.15, -1.55, 1.55, 0.80, 0.32, 0.38,
                              PANEL, bevel=0.015,
                              name="link_cuff_vent_%d" % side))
        parts.append(xblock(cx0 + 0.5, cx1 - 0.5, 0.0, 2.86, 0.62, 0.24, 0.22,
                            LIGHT, bevel=0.012, name="link_cuff_beacon_%d" % side))

    for side in (-1.0, 1.0):
        parts.append(xblock(-7.30, 7.30, side * 2.30, -1.35, 0.20, 0.20, 0.16,
                            PANEL, bevel=0.0, name="link_truss_%d" % side))
        parts.append(xblock(-6.60, 6.60, side * 2.30, -2.05, 0.15, 0.15, 0.13,
                            LIGHT, bevel=0.0, name="link_pipe_%d" % side))
        for i, x in enumerate((-5.0, -2.5, 0.0, 2.5, 5.0)):
            y0, y1 = sorted((side * 2.05, side * 2.55))
            parts.append(sm.block(x, -2.15, y0, y1,
                                  0.15, 0.17, 0.15, ACCENT, bevel=0.0,
                                  name="link_pipe_band_%d_%d" % (side, i)))
            parts.append(xblock(x - 0.22, x + 0.22, side * 2.30, -1.72, 0.22,
                                0.45, 0.42, LIGHT, bevel=0.0,
                                name="link_truss_hanger_%d_%d" % (side, i)))

    for i, x in enumerate((-4.15, 4.15)):
        parts.append(sm.block(x, -2.45, -1.35, 1.35, 1.05, 0.55, 0.72, HULL,
                              bevel=0.02, name="link_belly_pod_%d" % i))
        parts.append(xblock(x - 0.72, x + 0.72, 0.0, -2.88, 0.11, 0.06, 0.06,
                            ACCENT, bevel=0.0, name="link_belly_strip_%d" % i))
    return parts


def all_modules():
    return [("link", link_module())]


MODULE_INFO = {
    "name": "link",
    "title": "transverse link platform",
    "part_prefix": "",
    "transform": {
        "flip_y": False,
        "centre": False,
        "offset": (0.0, 0.0, 0.0),
    },
    "anchor": (0.0, 0.0, 0.0),
    "connections": [
        "coupling cuffs into the hub hull at +X and the bastion hull at -X",
        "hab quarter aft gangway onto the north edge of the main deck at x -3.0..-1.1, y 2.6..2.9",
    ],
    "description": "transverse link platform at the shared mid-axis: main deck, armoured walkways, end coupling cuffs, stepped central control hub with dish/masts, underside trusses, conduits and belly pods.",
    "sub_notes": {
        "link": "transverse link platform at the shared mid-axis: main deck, armoured walkways, end coupling cuffs, stepped central control hub with dish/masts, underside trusses, conduits and belly pods.",
    },
}
