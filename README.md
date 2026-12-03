<p align="center">
    <img src="assets/logo/icon.svg" height="128px" align="center"/>
</p>

<h1 align="center"> Alcubierre </h1>

## How it works

[![Ask DeepWiki](https://deepwiki.com/badge.svg)](https://deepwiki.com/ValKmjolnir/Alcubierre)

We develop this engine based on
[__raylib__](https://github.com/raysan5/raylib), for fun and learning.
This engine aims to create a 3D engine with specific shapes for Alcubierre metric.

## Repository Structure

- [assets](assets): Assets.
- [bin](bin): Binaries of raylib.
- [include](include): Header files.
- [lib](lib): Libraries, share the same structure of include.
  - [object](lib/object): Objects.
  - [rendering](lib/rendering): Rendering passes.
  - [ui](lib/ui): User interface.
  - [utils](lib/utils): Utilities.
- [shaders](shaders): Shaders.

## Credits

- Spacecraft models in [assets/models/kenney_space_kit](assets/models/kenney_space_kit)
  come from [Kenney's Space Kit](https://kenney.nl/assets/space-kit) and are
  released under CC0 1.0. See the license file in that directory.

## Build

Support Windows (mingw-w64), MacOS, Linux (not tested).
Build script will automatically unzip raylib binaries and
put them in `build/{name}`. Then build the project using cmake.

```bash
python3 tool/build.py
```

## Todo

- shader include preprocessor: fold the duplicated sky aberration/beaming math in `skybox.fs` and `black_hole.fs` into one snippet
- start screen
- main menu
- menu settings
  - antialiasing:
    - SSAA (1.25x, 1.5x, 1.75x, 2x)
  - max fps
