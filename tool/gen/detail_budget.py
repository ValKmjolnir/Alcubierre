"""Screen-space detail budget for the bpy generators.

A hull is authored at its real length, but the camera only ever gives it so
many pixels.  The titan is 1000 u long and measures about 620 px at the default
camera, so one authored unit is 0.62 px: a 4.8 u part is already under the 3 px
floor and will never be seen.  Before adding a new part:

    budget = DetailBudget(1000.0, 620.0)
    if budget.keep("bolt_3", 1.0):
        kit.add_mesh(...)

audit() is the read-only side: it walks the finished scene, reports which parts
fall under the floor, and removes nothing.  Sums are in the script's own
authoring units -- metres for the 150 m corvette, units for the 1000 u titan --
so the numbers compare directly against the literals in build_*.py.
"""

import bpy

MIN_PX = 3.0
LINE_PX = 6.0


class DetailBudget:
    def __init__(self, authored_length, screen_px, unit="u",
                 min_px=MIN_PX, line_px=LINE_PX):
        self.authored_length = float(authored_length)
        self.screen_px = float(screen_px)
        self.unit = unit
        self.min_px = float(min_px)
        self.line_px = float(line_px)
        self.px_per_unit = self.screen_px / self.authored_length
        self.min_feature = self.min_px / self.px_per_unit

    def pixels(self, size):
        return size * self.px_per_unit

    def keep(self, name, size):
        px = self.pixels(size)
        if px >= self.min_px:
            return True
        print("skip %s: %.2f %s = %.1f px < %.1f px"
              % (name, size, self.unit, px, self.min_px))
        return False

    def audit(self, objects=None):
        if objects is None:
            objects = bpy.data.objects

        invisible = []
        lines = []
        for obj in objects:
            if obj.type != "MESH":
                continue
            dims = mesh_dimensions(obj)
            px = [d * self.px_per_unit for d in dims]
            biggest = max(px)
            smallest = min(px)
            if biggest < self.min_px:
                invisible.append((obj.name, dims, biggest))
            elif smallest < self.min_px and biggest >= self.line_px:
                lines.append((obj.name, dims, biggest))

        invisible.sort(key=lambda row: row[2])
        lines.sort(key=lambda row: row[2])

        print("detail budget: %.1f %s -> %.0f px = %.3f px/%s; %.1f px = %.2f %s"
              % (self.authored_length, self.unit, self.screen_px,
                 self.px_per_unit, self.unit, self.min_px,
                 self.min_feature, self.unit))
        print("  under the floor in every axis: %d" % len(invisible))
        _print_rows(invisible, self.unit)
        print("  thin in one axis, still visible by its longest extent: %d" % len(lines))
        _print_rows(lines, self.unit)
        return invisible, lines


def mesh_dimensions(obj):
    verts = obj.data.vertices
    if not verts:
        return (0.0, 0.0, 0.0)
    xs = [v.co.x for v in verts]
    ys = [v.co.y for v in verts]
    zs = [v.co.z for v in verts]
    return (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs))


def _print_rows(rows, unit, limit=6):
    for name, dims, biggest in rows[:limit]:
        print("    %-26s %.1f x %.1f x %.1f %s, longest %.1f px"
              % (name, dims[0], dims[1], dims[2], unit, biggest))
    if len(rows) > limit:
        print("    ... and %d more" % (len(rows) - limit))
