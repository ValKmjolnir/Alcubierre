# Models

- `kenney_space_kit/` — the eight spacecraft from Kenney's Space Kit, CC0 1.0.
  License and provenance: `kenney_space_kit/LICENSE.txt`.
- `corvette.glb` — the player and escort corvette used by the scene. Generated
  from `tool/gen/build_corvette.py` with `tool/gen/corvette_modules.py` (run
  it with Blender), so it carries no third-party license; it is built to the
  project's own spec.
- `titan.glb` — the 10 km titan hull used by the scene. Generated from
  `tool/gen/build_titan.py` with `tool/gen/titan_modules.py` (run it with
  Blender), likewise project-authored.
- `destroyer.glb` / `cruiser.glb` / `battlecruiser.glb` / `battleship.glb` /
  `carrier.glb` / `dreadnought.glb` / `supercarrier.glb` — the intermediate
  ship classes (300 m to 6 km), generated from `tool/gen/build_<class>.py`
  with `tool/gen/<class>_modules.py`, project-authored.
- `station.glb` — the project-authored twin-hull station: habitat-ring hub and
  heavy bastion side by side on one mid-axis, bridged by a transverse link
  platform, with forward and aft docking harbours (65,416 tris, four flat
  materials), generated from `tool/gen/build_station.py` with
  `tool/gen/station_modules_v4.py`, `tool/gen/station_modules_v4a.py`,
  `tool/gen/station_modules_v4_link.py` and `tool/gen/kit.py`. No third-party
  mesh is included; local reference meshes are gitignored under
  `tool/out/station_ref/`.
