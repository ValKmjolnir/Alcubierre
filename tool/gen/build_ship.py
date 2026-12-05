"""Generate a low-poly corvette and export it as .glb.

Run on the Windows host (Blender is not installed in WSL).  Blender needs an
absolute path to the script; replace <repo> with the checkout location:

    blender.exe --background --python <repo>/tool/gen/build_ship.py
    blender.exe --background --python <repo>/tool/gen/build_ship.py -- --preview

Axes: geometry is authored in Blender's own frame -- nose along +Y, up along
+Z -- because the glTF exporter rewrites (x, y, z) as (x, z, -y).  Authoring
in glTF axes directly makes the ship come out standing on its nose.

Every module is lofted from the same eight-point cross-section, so there are no
plain cuboids: a slab reads as unfinished from the three-quarter top view,
which is the angle the ship is actually seen from.  The primitives themselves
live in kit.py; this file is the data table and the assembly.

There is no bridge tower.  A deep-space hull has nowhere to look out of, so the
command spaces stay flush in the hull and the only vertical elements are thin
sensor blades.

Weapons are deliberately absent: the ship carries empty hardpoint sockets so
the engine can mount whatever the player fits later.  Those sockets are printed
at the end in glTF axes.

Length is 150 m, so the engine's model_object(..., target_length=15) maps it to
1 unit = 10 m.  Light values are chosen so that the engine's kAlbedoScale (0.6)
lands them near the hand-authored hulls.
"""

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import detail_budget
import kit
import preview

OUTPUT = os.path.normpath(os.path.join(HERE, "..", "..", "assets", "models", "ship_py.glb"))
PREVIEW_DIR = os.path.normpath(os.path.join(HERE, "..", "..", "build", "ship_preview"))

# The 150 m hull measures about 190 px at the default camera.
AUTHORED_LENGTH = 150.0
ENGINE_LENGTH = 15.0
SCREEN_PX = 190.0

# Default camera in lib/game.cpp: position (8, 10, 38), target at the player,
# fovy 45, 1600x800 window.  The hull is centred and yaw 0 in the opening shot.
GAME_CAMERA_EYE = (8.0, 10.0, 38.0)
GAME_FOVY_DEG = 45.0
GAME_WIDTH = 1600
GAME_HEIGHT = 800

HULL = (0.80, 0.81, 0.83)
PANEL = (0.42, 0.44, 0.47)
DARK = (0.16, 0.17, 0.19)

MOUNT_RADIUS = 3.0


def build():
    kit.reset_scene()

    hull_mat = kit.material("hull", HULL)
    panel_mat = kit.material("panel", PANEL)
    dark_mat = kit.material("dark", DARK)

    # Hull: eight lofted sections, 150 m long, 34 m beam, nose at +Y.
    profile = [
        (75.0, 2.5, 2.5, 2.0),
        (62.0, 7.0, 6.0, 4.5),
        (45.0, 11.0, 9.0, 6.5),
        (20.0, 15.0, 11.0, 8.0),
        (-8.0, 17.0, 12.0, 9.0),
        (-38.0, 15.5, 11.0, 8.0),
        (-60.0, 12.5, 9.0, 6.0),
        (-75.0, 8.0, 7.0, 5.0),
    ]
    rings = [(y, kit.section8(hw, top, bottom)) for y, hw, top, bottom in profile]
    kit.add_mesh("hull", *kit.loft(rings), hull_mat, bevel=1.0)

    # Dorsal deck: one long tapered spine plus two flanking strakes, flush
    # enough that they read as layered plating from above rather than a tower.
    kit.add_mesh("spine", *kit.spindle(0.0, 11.0, -5.0, 100.0, 8.0, 5.0, 3.0), hull_mat, bevel=0.7)
    for side in (-1.0, 1.0):
        kit.add_mesh(
            "strake_%s" % ("l" if side < 0 else "r"),
            *kit.spindle(side * 10.0, 10.0, -15.0, 55.0, 4.0, 3.0, 2.0),
            panel_mat,
            bevel=0.5,
        )
    kit.add_mesh("foredeck", *kit.spindle(0.0, 9.0, 45.0, 40.0, 6.0, 3.0, 2.0), hull_mat, bevel=0.5)

    # Sensor blades instead of a bridge: thin vertical vanes, no conning tower.
    for side in (-1.0, 1.0):
        kit.add_mesh(
            "blade_%s" % ("l" if side < 0 else "r"),
            *kit.spindle(side * 7.0, 11.5, -50.0, 24.0, 1.2, 9.0, 2.5),
            dark_mat,
            bevel=0.0,
        )
    kit.add_mesh("bow_blade", *kit.spindle(0.0, 7.0, 55.0, 26.0, 1.0, 7.0, 3.0), dark_mat, bevel=0.0)

    # Shoulder armour: tapered wedges, not slabs.
    for side in (-1.0, 1.0):
        kit.add_mesh(
            "shoulder_%s" % ("l" if side < 0 else "r"),
            *kit.spindle(side * 14.5, 6.0, 5.0, 46.0, 4.0, 8.0, 6.0),
            hull_mat,
            bevel=0.6,
        )

    # Ventral keel blade.
    kit.add_mesh("keel", *kit.spindle(0.0, -12.0, -10.0, 62.0, 6.0, 6.0, 5.0), panel_mat, bevel=0.6)

    # Engine housing and three nozzles.
    kit.add_mesh("engine_housing", *kit.spindle(0.0, 0.0, -72.0, 16.0, 12.0, 7.0, 7.0), dark_mat, bevel=0.6)
    for i, x in enumerate((-8.0, 0.0, 8.0)):
        kit.add_mesh("nozzle_%d" % i, *kit.bell(x, 0.0, -80.0, -92.0, 4.6, 4.6, segments=12), dark_mat, bevel=0.0)

    # Empty hardpoints: a raised ring plus a darker socket cap.  z is the
    # surface each socket sits on; up = +1 dorsal, -1 ventral.
    mounts = [
        (0.0, 40.0, 12.0, 1.0),
        (0.0, 12.0, 16.0, 1.0),
        (-9.0, 20.0, 11.0, 1.0),
        (9.0, 20.0, 11.0, 1.0),
        (0.0, -30.0, 16.0, 1.0),
        (-6.0, 45.0, -6.5, -1.0),
        (6.0, 45.0, -6.5, -1.0),
    ]
    for i, (x, y, z, up) in enumerate(mounts):
        kit.add_mesh("mount_%d_ring" % i, *kit.disc(x, y, z, z + up * 1.4, MOUNT_RADIUS), panel_mat, bevel=0.0)
        kit.add_mesh("mount_%d_cap" % i, *kit.disc(x, y, z + up * 1.4, z + up * 2.2, MOUNT_RADIUS * 0.64), dark_mat, bevel=0.0)

    detail_budget.DetailBudget(AUTHORED_LENGTH, SCREEN_PX, unit="m").audit()

    kit.export_glb(OUTPUT)

    print("hardpoints (glTF axes, metres, before model_object's centring/scale):")
    for i, (x, y, z, up) in enumerate(mounts):
        print("  %d: (%.1f, %.1f, %.1f)  facing %s" % (i, x, z, -y, "up" if up > 0 else "down"))


build()


if "--preview" in sys.argv:
    preview.render(
        PREVIEW_DIR,
        "ship",
        engine_scale=ENGINE_LENGTH / AUTHORED_LENGTH,
        eye=GAME_CAMERA_EYE,
        target=(0.0, 0.0, 0.0),
        fovy_deg=GAME_FOVY_DEG,
        width=GAME_WIDTH,
        height=GAME_HEIGHT,
    )
