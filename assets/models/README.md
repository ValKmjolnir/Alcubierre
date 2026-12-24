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
- `station.glb` — the project-authored station: twin parallel hulls on one
  mid-axis (habitat-ring hub and heavy bastion), bridged by a transverse link
  platform, with forward and aft docking harbours, a forward-centre habitation
  quarter and an outboard open-space capital ship port (1,181 parts / 95,352
  tris, 4 meshes, four flat materials: StationHull, StationPanel,
  StationLight, StationAccent; bbox 111.93 x 31.65 x 14.92). The capital port
  is a long mooring spine on the starboard quarter (`+X`) with six mooring
  stations and fender pads, four umbilical stations, a boarding tower and a
  non-exported 57 x 8 x 4.6 titan-scale check in `tool/out/station_ref/port/`.
  Built by the main-module registry/assembler in `tool/gen/build_station.py`
  and `tool/gen/station_module_registry.py` from
  `tool/gen/station_modules_v2.py` (palette and shared primitives),
  `tool/gen/kit.py`, `tool/gen/station_modules_v4.py` (ring hub),
  `tool/gen/station_modules_v4a.py` (bastion),
  `tool/gen/station_modules_v4_link.py` (link platform),
  `tool/gen/station_modules_hab.py` (habitation quarter) and
  `tool/gen/station_modules_port.py` (capital ship port). No third-party mesh
  is included; local reference meshes are gitignored under
  `tool/out/station_ref/`.
- `capsule.glb` — the project-authored EVE-style pilot capsule (pod): a rounded
  teardrop pressure hull with a wrap-around canopy band, two swept stub fins,
  three rear thruster bells with orange accent discs, two sensor antennae and
  panel/hatch/RCS greebles (40 parts / 2,788 tris, 5 meshes, five flat
  materials: CapsuleHull, CapsulePanel, CapsuleLight, CapsuleAccent,
  CapsuleGlow; glb bbox 2.00 x 1.80 x 3.00, hull +Y up and nose toward -Z,
  sized for `model_target_length = 3.0`). Built from
  `tool/gen/build_capsule.py` with `tool/gen/capsule_modules.py` (run it with
  Blender); previews and notes are under `tool/out/capsule/`. No third-party
  mesh is included.
