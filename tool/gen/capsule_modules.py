"""EVE-style pilot capsule (pod) module vocabulary.

Design statement -- compact, rounded, legible.  A teardrop pressure hull with a
rounded nose and tapered rear carries a narrow wrap-around canopy band, two
short swept stub fins, a triangle of three rear thruster bells with glowing
accent discs, two thin sensor antennae and a handful of panel, hatch and RCS
greebles.  Forbidden: plain cuboids, smooth tubes, sharp wedges.  Visual event:
cyan canopy glass, orange brow / fin-edge / thruster accent discs against the
shared steel-blue hull and dark recesses.

Authored in Blender's frame: X right, Y forward (nose = +Y, length 3.0 from
+1.50 to -1.50), Z up (height ~1.8).  The glTF exporter rewrites this to the
ship convention: hull +Y up, nose toward -Z.  Hull sections are 16-point
ellipses lofted along Y; small hardware uses 8/10-point kit sections.  Add-on
pieces either sink into the hull or stand proud, so no two visible faces share
a plane (the builder checks coplanar pairs).
"""

import math

import kit
import station_modules_v2 as sm

HULL = sm.HULL
PANEL = sm.PANEL
LIGHT = sm.LIGHT
ACCENT = sm.ACCENT
GLOW = "glow"
Part = sm.Part

CAPSULE_PALETTE = dict(sm.STATION_PALETTE)
CAPSULE_PALETTE[GLOW] = ((0.24, 0.78, 0.92), 0.30)

# Pressure hull stations: (y, half_width, half_height), 16-point ellipse.
HULL_STATIONS = [
    (1.500, 0.130, 0.100),
    (1.485, 0.260, 0.210),
    (1.450, 0.380, 0.300),
    (1.380, 0.500, 0.400),
    (1.260, 0.600, 0.490),
    (1.080, 0.690, 0.580),
    (0.840, 0.750, 0.650),
    (0.560, 0.780, 0.700),
    (0.220, 0.790, 0.730),
    (-0.120, 0.780, 0.740),
    (-0.460, 0.750, 0.730),
    (-0.760, 0.700, 0.700),
    (-1.000, 0.640, 0.650),
    (-1.180, 0.570, 0.590),
    (-1.310, 0.500, 0.540),
]

HULL_SEGMENTS = 16

# Rear engine tailcone rings: (y, half_width, half_height).
TAILCONE = [
    (-1.160, 0.590, 0.620),
    (-1.300, 0.525, 0.560),
    (-1.400, 0.470, 0.500),
]

# Three thruster bells in a triangle: (x, z), lip at y = -1.50.
NOZZLES = ((0.0, 0.22), (-0.25, -0.12), (0.25, -0.12))

# Canopy bands: (name, y0, y1, half_deg, r_in, r_out, material, segments).
VISOR_BANDS = (
    ("visor_frame", 0.640, 0.980, 76.0, 0.970, 1.035, PANEL, 12),
    ("visor_glass", 0.690, 0.930, 64.0, 1.015, 1.052, GLOW, 12),
    ("visor_brow", 0.595, 0.630, 70.0, 0.985, 1.050, ACCENT, 12),
)

# Hull seam belts: (name, y0, y1, over, material).
BELTS = (
    ("belt_fore", 0.300, 0.355, 1.030, LIGHT),
    ("belt_aft", -0.820, -0.770, 1.030, PANEL),
)


def hull_at(y):
    """Interpolate (half_width, half_height) of the hull ellipse at station y."""
    st = HULL_STATIONS
    if y >= st[0][0]:
        return st[0][1], st[0][2]
    if y <= st[-1][0]:
        return st[-1][1], st[-1][2]
    for a, b in zip(st, st[1:]):
        if a[0] >= y >= b[0]:
            t = (a[0] - y) / (a[0] - b[0])
            return (a[1] + (b[1] - a[1]) * t,
                    a[2] + (b[2] - a[2]) * t)
    return st[-1][1], st[-1][2]


def _ellipse(hw, hh, scale=1.0, segments=HULL_SEGMENTS):
    pts = []
    for i in range(segments):
        a = 2.0 * math.pi * i / segments
        pts.append((hw * scale * math.cos(a), hh * scale * math.sin(a)))
    return pts


def _loft_ellipses(rings):
    return kit.loft([(y, _ellipse(hw, hh)) for y, hw, hh in rings])


def arc_band(y0, y1, half_deg, r_in, r_out, material, seg=12, name="band",
             center_deg=90.0, bevel=0.0):
    """Curved strip hugging the hull ellipse between two y stations and angles.

    The strip is a closed solid: outer face at r_out, inner face at r_in and
    side walls at y0, y1 and both angular ends.
    """
    a0 = math.radians(center_deg - half_deg)
    a1 = math.radians(center_deg + half_deg)
    verts = []
    for y in (y0, y1):
        hw, hh = hull_at(y)
        for j in range(seg + 1):
            a = a0 + (a1 - a0) * j / seg
            c, s = math.cos(a), math.sin(a)
            for r in (r_in, r_out):
                verts.append((hw * r * c, y, hh * r * s))

    def idx(iy, j, k):
        return (iy * (seg + 1) + j) * 2 + k

    faces = []
    for j in range(seg):
        faces.append((idx(0, j, 1), idx(0, j + 1, 1),
                      idx(1, j + 1, 1), idx(1, j, 1)))
        faces.append((idx(0, j, 0), idx(1, j, 0),
                      idx(1, j + 1, 0), idx(0, j + 1, 0)))
        faces.append((idx(0, j, 0), idx(0, j + 1, 0),
                      idx(0, j + 1, 1), idx(0, j, 1)))
        faces.append((idx(1, j, 0), idx(1, j, 1),
                      idx(1, j + 1, 1), idx(1, j + 1, 0)))
    faces.append((idx(0, 0, 0), idx(0, 0, 1), idx(1, 0, 1), idx(1, 0, 0)))
    faces.append((idx(0, seg, 1), idx(0, seg, 0),
                  idx(1, seg, 0), idx(1, seg, 1)))
    return Part(name, (verts, faces), material, bevel)


def hull_belt(y0, y1, over, material, name="belt"):
    """Raised seam drum around the hull at the mid-y section."""
    ym = (y0 + y1) * 0.5
    hw, hh = hull_at(ym)
    geo = kit.loft([
        (y0, _ellipse(hw, hh, over)),
        (y1, _ellipse(hw, hh, over)),
    ])
    return Part(name, geo, material, 0.0)


def hull_module():
    parts = [Part("pressure_hull", _loft_ellipses(HULL_STATIONS), HULL, 0.0)]

    for name, y0, y1, half_deg, r_in, r_out, mat, seg in VISOR_BANDS:
        parts.append(arc_band(y0, y1, half_deg, r_in, r_out, mat,
                              seg=seg, name=name))
    for name, y0, y1, over, mat in BELTS:
        parts.append(hull_belt(y0, y1, over, mat, name=name))

    # Dorsal spine: low ridge running from behind the canopy to the aft pod.
    spine_pts = []
    for y, scale in ((0.520, 0.55), (0.180, 0.90), (-0.250, 1.00),
                     (-0.680, 0.92), (-1.040, 0.55)):
        _, hh = hull_at(y)
        spine_pts.append((0.0, y, hh + 0.005))
    parts.append(Part("dorsal_spine",
                      kit.beam(spine_pts, 0.085, 0.070, 0.085,
                               [0.55, 0.90, 1.00, 0.92, 0.55]),
                      LIGHT, 0.0))

    # Ventral keel fairing: sets the lower silhouette at z = -0.86.
    keel_pts = []
    for y in (0.500, 0.050, -0.420, -0.850, -1.100):
        _, hh = hull_at(y)
        keel_pts.append((0.0, y, -(hh + 0.005)))
    parts.append(Part("ventral_keel",
                      kit.beam(keel_pts, 0.150, 0.080, 0.120,
                               [0.50, 0.95, 1.00, 0.92, 0.60]),
                      PANEL, 0.0))
    parts.append(sm.block(0.0, -0.780, -0.950, -0.580, 0.085, 0.045, 0.060,
                          LIGHT, bevel=0.008, name="ventral_pad"))
    return parts


def fin_loft(stations, material, name, side=1.0, bevel=0.0):
    """Swept fin blade lofted along X; stations are (x, cy, cz, chord, half_t).

    Rings are 8-point ellipses in the YZ plane so the fin's outer extent is
    exactly the last station x (no chord sweep widening the span).
    """
    verts = []
    for x, cy, cz, chord, half_t in stations:
        for i in range(8):
            a = 2.0 * math.pi * i / 8
            verts.append((side * x, cy + chord * math.cos(a),
                          cz + half_t * math.sin(a)))
    faces = []
    for s in range(len(stations) - 1):
        a = s * 8
        b = (s + 1) * 8
        for i in range(8):
            j = (i + 1) % 8
            faces.append((a + i, a + j, b + j, b + i))
    faces.append(tuple(range(7, -1, -1)))
    last = (len(stations) - 1) * 8
    faces.append(tuple(range(last, last + 8)))
    return Part(name, (verts, faces), material, bevel)


FIN_COLLAR = (
    (0.640, 0.030, 0.000, 0.370, 0.105),
    (0.760, 0.020, 0.000, 0.350, 0.100),
    (0.850, -0.010, 0.000, 0.300, 0.085),
)
FIN_BLADE = (
    (0.660, 0.020, 0.000, 0.340, 0.078),
    (0.840, -0.020, 0.000, 0.270, 0.070),
    (0.940, -0.140, 0.000, 0.170, 0.055),
    (1.000, -0.300, 0.000, 0.075, 0.035),
)
FIN_STRIP = (
    (0.795, -0.020, 0.080, 0.150, 0.014),
    (0.915, -0.130, 0.066, 0.095, 0.013),
    (0.990, -0.285, 0.048, 0.045, 0.012),
)


def fins_module():
    parts = []
    for side, tag in ((1.0, "s"), (-1.0, "p")):
        parts.append(fin_loft(FIN_COLLAR, PANEL, "fin_collar_" + tag, side))
        parts.append(fin_loft(FIN_BLADE, LIGHT, "fin_blade_" + tag, side))
        parts.append(fin_loft(FIN_STRIP, ACCENT, "fin_strip_" + tag, side))
    return parts


def canopy_greeble_module():
    parts = []
    # Dorsal aft equipment pod with light cap and orange indicator slit.
    parts.append(sm.block(0.0, 0.660, -1.040, -0.600, 0.210, 0.150, 0.170,
                          PANEL, bevel=0.0, name="dorsal_pod"))
    parts.append(sm.block(0.0, 0.790, -0.960, -0.700, 0.130, 0.060, 0.055,
                          LIGHT, bevel=0.0, name="dorsal_cap"))
    parts.append(sm.window((0.0, -0.910, 0.852), (0.0, -0.760, 0.852),
                           half_w=0.035, half_t=0.016, material=ACCENT,
                           name="dorsal_slit"))

    for side, tag in ((1.0, "s"), (-1.0, "p")):
        # Side access hatch with a narrow orange handle slit.
        parts.append(sm.block(side * 0.720, 0.000, -0.320, 0.140,
                              0.090, 0.220, 0.220,
                              LIGHT, bevel=0.0, name="hatch_" + tag))
        parts.append(sm.window((side * 0.815, -0.240, 0.0),
                               (side * 0.815, -0.080, 0.0),
                               half_w=0.018, half_t=0.070,
                               material=ACCENT, name="hatch_slit_" + tag))
        # Forward and aft RCS blocks.
        parts.append(sm.block(side * 0.755, 0.030, 0.440, 0.680,
                              0.085, 0.100, 0.100, PANEL,
                              bevel=0.0, name="rcs_f_" + tag))
        parts.append(sm.block(side * 0.690, 0.120, -0.680, -0.440,
                              0.075, 0.095, 0.095, PANEL,
                              bevel=0.0, name="rcs_r_" + tag))
    return parts


def antenna_module():
    parts = []
    for tag, base, tip, mat in (
        ("a", (0.160, -0.520, 0.690), (0.240, -0.840, 0.928), LIGHT),
        ("b", (-0.200, -0.420, 0.700), (-0.300, -0.720, 0.890), LIGHT),
    ):
        # The mast ends inside the beacon so their end caps stay off-plane.
        mast_end = tuple(base[k] + (tip[k] - base[k]) * 0.94 for k in range(3))
        beacon_base = tuple(base[k] + (tip[k] - base[k]) * 0.84
                            for k in range(3))
        parts.append(Part("antenna_" + tag,
                          kit.strut(base, mast_end,
                                    (0.022, 0.022, 0.022),
                                    (0.012, 0.012, 0.012),
                                    kit.section_spar), mat, 0.0))
        parts.append(Part("antenna_tip_" + tag,
                          kit.strut(beacon_base, tip,
                                    (0.028, 0.028, 0.028),
                                    (0.016, 0.016, 0.016),
                                    kit.section_spar), ACCENT, 0.0))
    return parts


def _twist_xz(geometry, cx, cz, deg):
    """Rotate a part's geometry around the Y axis through (cx, cz)."""
    if deg == 0.0:
        return geometry
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    verts = []
    for x, y, z in geometry[0]:
        dx, dz = x - cx, z - cz
        verts.append((cx + dx * c - dz * s, y, cz + dx * s + dz * c))
    return verts, geometry[1]


# Per-nozzle twist (degrees) keeps the 10-sided lip rings from sharing
# facet planes between adjacent bells.
NOZZLE_TWIST = (0.0, 9.0, 18.0)


def engine_module():
    parts = [Part("tailcone", _loft_ellipses(TAILCONE), PANEL, 0.0)]
    for i, (x, z) in enumerate(NOZZLES):
        twist = NOZZLE_TWIST[i]
        parts.append(Part("nozzle_%d" % i,
                          _twist_xz(kit.bell(x, z, -1.320, -1.460,
                                             0.105, 0.160, 10),
                                    x, z, twist), PANEL, 0.0))
        parts.append(Part("nozzle_lip_%d" % i,
                          _twist_xz(kit.annulus(x, z, -1.500, -1.450,
                                                0.175, 0.130, 10),
                                    x, z, twist), LIGHT, 0.0))
        parts.append(Part("nozzle_disc_%d" % i,
                          _twist_xz(kit.bell(x, z, -1.480, -1.440,
                                             0.115, 0.115, 10),
                                    x, z, twist), ACCENT, 0.0))
    return parts


def all_modules():
    return [
        ("hull", hull_module()),
        ("fins", fins_module()),
        ("greeble", canopy_greeble_module()),
        ("antenna", antenna_module()),
        ("engine", engine_module()),
    ]


def make_materials():
    palette = {}
    for key, (rgb, roughness) in CAPSULE_PALETTE.items():
        mat = kit.material("Capsule" + key.title(), rgb, roughness)
        mat.diffuse_color = (rgb[0], rgb[1], rgb[2], 1.0)
        mat.roughness = roughness
        palette[key] = mat
    return palette
