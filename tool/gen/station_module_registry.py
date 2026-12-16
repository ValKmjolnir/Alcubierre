"""Registry of main station modules and their placement transforms.

Each main module lives in its own ``station_modules_*.py`` file and exposes:

* ``all_modules()`` -- list of ``(submodule_name, parts)`` pairs;
* ``MODULE_INFO`` -- metadata with ``name``, ``title``, ``part_prefix``,
  ``transform`` (``flip_y`` / ``centre`` / ``offset``), ``anchor``,
  ``connections``, ``description`` and per-submodule ``sub_notes``.

Adding a new main module (trade quarter, medium berth, capital shipyard,
...) means creating one new ``station_modules_<key>.py`` file with the same
interface and appending its module name to ``MAIN_MODULE_FILES``; the
assembler in ``build_station.py`` never needs to change.
"""

import importlib

import station_modules_v2 as sm


MAIN_MODULE_FILES = (
    "station_modules_v4",      # +X hull: habitat-ring hub
    "station_modules_v4a",     # -X hull: heavy bastion (180-degree flip)
    "station_modules_v4_link", # transverse link platform on the mid-axis
    "station_modules_hab",     # forward-centre habitation quarter
    "station_modules_port",    # outboard capital ship port
)


def bounds_of(parts):
    lo = [1e30, 1e30, 1e30]
    hi = [-1e30, -1e30, -1e30]
    for part in parts:
        for v in part.verts:
            for i in range(3):
                lo[i] = min(lo[i], v[i])
                hi[i] = max(hi[i], v[i])
    return lo, hi


def move_parts(parts, prefix="", flip_y=False, offset=(0.0, 0.0, 0.0)):
    out = []
    dx, dy, dz = offset
    for part in parts:
        verts = []
        for x, y, z in part.verts:
            if flip_y:
                x, y = -x, -y
            verts.append((x + dx, y + dy, z + dz))
        out.append(sm.Part(prefix + part.name, (verts, part.faces),
                           part.material, part.bevel))
    return out


class MainModule:
    """One registered main station module with its placement transform."""

    def __init__(self, module):
        self.module = module
        self.info = module.MODULE_INFO
        self.key = self.info["name"]
        self.title = self.info["title"]
        self.part_prefix = self.info.get("part_prefix", "")
        transform = self.info.get("transform", {})
        self.flip_y = transform.get("flip_y", False)
        self.centre = transform.get("centre", False)
        self.offset = tuple(transform.get("offset", (0.0, 0.0, 0.0)))
        self.enabled = True

    def submodules(self):
        return self.module.all_modules()

    def place(self, parts):
        base = move_parts(parts, prefix=self.part_prefix, flip_y=self.flip_y)
        if self.centre:
            lo, hi = bounds_of(base)
            centre = [(lo[i] + hi[i]) * 0.5 for i in range(3)]
            base = move_parts(base, offset=(-centre[0], -centre[1],
                                             -centre[2]))
        if self.centre or self.offset != (0.0, 0.0, 0.0):
            return move_parts(base, offset=self.offset)
        return base

    def __repr__(self):
        return "MainModule(%s)" % self.key


MAIN_MODULES = [MainModule(importlib.import_module(name))
                for name in MAIN_MODULE_FILES]


def select_modules(disabled=()):
    disabled = set(disabled)
    return [mod for mod in MAIN_MODULES if mod.key not in disabled]
