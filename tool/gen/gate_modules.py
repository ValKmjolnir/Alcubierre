"""Angular gate module vocabulary: faceted armour ring + four fortress pylons.

Design statement -- massive, machined, legible.  A segmented armour ring is
clamped by four stepped pylons so the silhouette reads as one heavy engineered
portal from every angle.  Functional story: the ring carries the emitter rail
that frames the transit aperture, while each pylon houses armour plates,
radiator fins, a sensor mast and beacon lights.  Forbidden: smooth torus
surfaces or thin stick frames.  Visual events: orange emitter slits ringing the
aperture, and a raised command mast breaking symmetry on the top pylon.

Ring lies in the XZ plane (Blender frame), gate axis along Y; all sections are
8-point, circular sweeps use 16 stations or fewer.  Add-on blocks either sink
into their parent or stand proud, so no two visible faces share a plane.
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
Part = sm.Part

GATE_PALETTE = dict(sm.STATION_PALETTE)

R_HOLE = 130.0
R_OUTER = 184.0
RING_SEGMENTS = 16
RING_STEP = 360.0 / RING_SEGMENTS  # 22.5 degrees


def _ring_section(w, h, flat=0.86):
    """Eight-point band section in (radial offset, y): flat faces, chamfered rims."""
    return [
        (w * flat, -h), (w, -h * 0.48), (w, h * 0.48), (w * flat, h),
        (-w * flat, h), (-w, h * 0.48), (-w, -h * 0.48), (-w * flat, -h),
    ]


def _polar(a, r, y):
    return (r * math.cos(a), y, r * math.sin(a))


def ring_tube(segments, r_in, r_out, y0, y1, material, bevel=0.0,
              name="ring"):
    """Closed faceted ring band around the Y axis."""
    rc = (r_in + r_out) * 0.5
    w = (r_out - r_in) * 0.5
    yc = (y0 + y1) * 0.5
    h = (y1 - y0) * 0.5
    profile = _ring_section(w, h)
    verts = []
    for i in range(segments):
        a = 2.0 * math.pi * i / segments
        for dr, dy in profile:
            verts.append(_polar(a, rc + dr, yc + dy))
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
    """One solid ring segment spanning angles a0..a1 (degrees), pinched at both ends."""
    rc = (r_in + r_out) * 0.5
    w = (r_out - r_in) * 0.5
    yc = (y0 + y1) * 0.5
    h = (y1 - y0) * 0.5
    profile = _ring_section(w, h)
    span = a1 - a0
    stations = ((a0, pinch), (a0 + span * taper, 1.0),
                (a1 - span * taper, 1.0), (a1, pinch))
    rings = []
    for a_deg, s in stations:
        a = math.radians(a_deg)
        rings.append([_polar(a, rc + dr * s, yc + dy * s)
                      for dr, dy in profile])
    verts = [v for ring in rings for v in ring]
    return Part(name, (verts, kit._loft_faces(len(rings), len(profile))),
                material, bevel)


def polar_box(a_deg, r0, r1, y0, y1, half_deg, material, bevel=0.0,
              name="slit"):
    """Rectangular bar swept between two radii and two azimuth edges."""
    pts = []
    for da, r in ((-half_deg, r0), (half_deg, r0), (half_deg, r1),
                  (-half_deg, r1)):
        a = math.radians(a_deg + da)
        pts.append((r * math.cos(a), r * math.sin(a)))
    return Part(name, kit.loft([(y0, pts), (y1, pts)]), material, bevel)


def rotate_part(part, deg, suffix):
    """Rotate part geometry around the Y axis (degrees) and tag its name."""
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    verts = [(x * c + z * s, y, -x * s + z * c) for x, y, z in part.verts]
    return Part(part.name + "_" + suffix, (verts, part.faces),
                part.material, part.bevel)


def ring_module():
    parts = []
    gap = 2.4
    half = (RING_STEP - gap) * 0.5
    diag = {2, 6, 10, 14}
    for k in range(RING_SEGMENTS):
        c = k * RING_STEP
        parts.append(ring_bay(c - half, c + half, 148.0, R_OUTER,
                              -16.5, 16.5, HULL, bevel=0.02,
                              name="shell_%02d" % k))
        plate_mat = PANEL if k in diag else LIGHT
        for side, tag in ((1.0, "f"), (-1.0, "b")):
            if side > 0:
                y0, y1 = 15.0, 19.5
            else:
                y0, y1 = -19.5, -15.0
            parts.append(ring_bay(c - 7.6, c + 7.6, 156.0, 178.0,
                                  y0, y1, plate_mat, bevel=0.0,
                                  pinch=0.99, taper=0.01,
                                  name="plate_%s_%02d" % (tag, k)))
            if k in diag:
                if side > 0:
                    ry0, ry1 = 18.0, 21.2
                else:
                    ry0, ry1 = -21.2, -18.0
                parts.append(polar_box(c, 160.0, 174.0, ry0, ry1, 1.6,
                                       ACCENT, name="plate_bar_%s_%02d" % (tag, k)))

    parts.append(ring_tube(RING_SEGMENTS, 136.0, 176.0, -11.5, 11.5, PANEL,
                           name="recess_drum"))
    parts.append(ring_tube(RING_SEGMENTS, R_HOLE, 143.0, -18.5, 18.5, LIGHT,
                           name="emitter_rail"))
    for k in range(RING_SEGMENTS):
        c = k * RING_STEP
        for side, tag in ((1.0, "f"), (-1.0, "b")):
            if side > 0:
                y0, y1 = 17.0, 20.8
            else:
                y0, y1 = -20.8, -17.0
            parts.append(polar_box(c, 131.5, 141.5, y0, y1, 4.6, ACCENT,
                                   name="emitter_slit_%s_%02d" % (tag, k)))
    return parts


def pylon_module(tall=False):
    """Canonical pylon: radial outward along +X, tangential Z, depth Y."""
    parts = []
    parts.append(sm.block(157.0, 0.0, -27.0, 27.0, 16.0, 38.0, 38.0,
                          HULL, bevel=0.03, name="py_root"))
    parts.append(sm.block(182.0, 0.0, -23.0, 23.0, 15.0, 30.0, 30.0,
                          HULL, bevel=0.03, name="py_mid"))
    parts.append(sm.block(203.0, 0.0, -19.0, 19.0, 11.0, 23.0, 23.0,
                          LIGHT, bevel=0.025, name="py_head"))
    parts.append(sm.block(213.0, 0.0, -13.0, 13.0, 6.0, 14.0, 14.0,
                          PANEL, bevel=0.02, name="py_tip"))

    for side, tag in ((1.0, "f"), (-1.0, "b")):
        if side > 0:
            y0, y1 = 25.0, 30.0
        else:
            y0, y1 = -30.0, -25.0
        parts.append(sm.block(157.0, 0.0, y0, y1, 11.0, 26.0, 26.0,
                              LIGHT, bevel=0.02, name="py_plate_" + tag))
        if side > 0:
            y0, y1 = 28.0, 31.5
        else:
            y0, y1 = -31.5, -28.0
        for j, cx in enumerate((150.0, 164.0)):
            parts.append(sm.block(cx, 0.0, y0, y1, 1.5, 18.0, 18.0,
                                  ACCENT, bevel=0.0,
                                  name="py_window_%s_%d" % (tag, j)))
        if side > 0:
            y0, y1 = 17.5, 21.5
        else:
            y0, y1 = -21.5, -17.5
        parts.append(sm.block(203.0, 0.0, y0, y1, 1.4, 13.0, 13.0,
                              ACCENT, bevel=0.0, name="py_head_slit_" + tag))

    for side, tag in ((1.0, "p"), (-1.0, "n")):
        for i, cx in enumerate((172.0, 182.0, 192.0)):
            parts.append(sm.block(cx, side * 34.5, -17.0, 17.0, 1.5,
                                  6.0, 6.0, LIGHT if i == 1 else PANEL,
                                  bevel=0.0,
                                  name="py_fin_%s_%d" % (tag, i)))

    parts.append(sm.block(207.0, 0.0, -8.0, 8.0, 5.0, 9.0, 9.0, PANEL,
                          bevel=0.02, name="py_mast_base"))
    mast_tip = 226.0 if tall else 222.0
    parts.append(Part("py_mast", kit.strut((211.0, 0.0, 0.0),
                                           (mast_tip, 0.0, 0.0),
                                           (2.6, 2.6, 2.6),
                                           (1.4, 1.4, 1.4),
                                           kit.section_spar), LIGHT, 0.0))
    parts.append(Part("py_crossbar", kit.strut((218.0, 0.0, -10.0),
                                               (218.0, 0.0, 10.0),
                                               (1.6, 1.2, 1.2),
                                               (1.6, 1.2, 1.2),
                                               kit.section_spar), LIGHT, 0.0))
    parts.append(sm.block(mast_tip, 0.0, -2.0, 2.0, 2.0, 2.6, 2.6,
                          ACCENT, bevel=0.0, name="py_beacon"))

    if tall:
        for side, tag in ((1.0, "f"), (-1.0, "b")):
            if side > 0:
                y0, y1 = 21.0, 27.0
            else:
                y0, y1 = -27.0, -21.0
            parts.append(sm.block(188.0, 0.0, y0, y1, 8.0, 16.0, 16.0,
                                  PANEL, bevel=0.02,
                                  name="py_cupola_" + tag))
            if side > 0:
                y0, y1 = 25.0, 29.5
            else:
                y0, y1 = -29.5, -25.0
            parts.append(sm.block(188.0, 0.0, y0, y1, 1.4, 11.0, 11.0,
                                  ACCENT, bevel=0.0,
                                  name="py_cupola_slit_" + tag))
        parts.append(Part("py_dish", kit.bell(203.0, 12.0, 17.0, 24.5,
                                              4.5, 7.5, 8), LIGHT, 0.0))
    return parts


def cradle_module():
    """Diagonal counterweight cradle sitting proud of the armour shell."""
    parts = []
    parts.append(sm.block(188.0, 0.0, -22.0, 22.0, 13.0, 18.0, 18.0,
                          HULL, bevel=0.025, name="cradle_base"))
    parts.append(sm.block(198.0, 0.0, -17.0, 17.0, 7.0, 12.0, 12.0,
                          PANEL, bevel=0.02, name="cradle_cap"))
    for side, tag in ((1.0, "f"), (-1.0, "b")):
        if side > 0:
            y0, y1 = 16.0, 20.4
        else:
            y0, y1 = -20.4, -16.0
        parts.append(sm.block(198.0, 0.0, y0, y1, 1.4, 8.0, 8.0, ACCENT,
                              bevel=0.0, name="cradle_slit_" + tag))
    return parts


def all_modules():
    pylons = []
    for tag, deg, tall in (("east", 0.0, False), ("south", 90.0, False),
                           ("west", 180.0, False), ("north", 270.0, True)):
        for part in pylon_module(tall):
            pylons.append(rotate_part(part, deg, tag))
    cradles = []
    for i, deg in enumerate((45.0, 135.0, 225.0, 315.0)):
        for part in cradle_module():
            cradles.append(rotate_part(part, deg, "d%d" % i))
    return [
        ("ring", ring_module()),
        ("pylons", pylons),
        ("cradles", cradles),
    ]


def make_materials():
    return {key: kit.material("Gate" + key.title(), rgb, roughness)
            for key, (rgb, roughness) in GATE_PALETTE.items()}
