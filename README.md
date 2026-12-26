<p align="center">
    <img src="assets/logo/icon.svg" height="128px" align="center"/>
</p>

<h1 align="center"> Alcubierre </h1>

## How it works

[![CI](https://github.com/ValKmjolnir/Alcubierre/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/ValKmjolnir/Alcubierre/actions/workflows/ci.yml)
[![Ask DeepWiki](https://deepwiki.com/badge.svg)](https://deepwiki.com/ValKmjolnir/Alcubierre)

We develop this engine based on
[__raylib__](https://github.com/raysan5/raylib), just for fun.
This engine aims to create a 3D engine with specific shapes for Alcubierre metric.

## Repository Structure

- [assets](assets): Models, textures, planets and UI assets.
- [bin](bin): Bundled raylib 5.5 archives for Linux, macOS and Windows (MinGW).
- [include](include): Header files.
- [lib](lib): Libraries, share the same structure as include.
  - [combat](lib/combat), [object](lib/object), [rendering](lib/rendering), [scenes](lib/scenes), [ship](lib/ship), [ui](lib/ui), [utils](lib/utils).
- [shaders](shaders): GLSL shaders.
- [test](test): Test suite (hidden-window tests under the `simulation` ctest target).
- [tool](tool): Build and asset generation scripts.

## Credits

- Spacecraft models in [assets/models/kenney_space_kit](assets/models/kenney_space_kit)
  come from [Kenney's Space Kit](https://kenney.nl/assets/space-kit) and are
  released under CC0 1.0. See the license file in that directory.
- The other ship classes, station, docking bay and gate models are
  project-authored. See [assets/models/README.md](assets/models/README.md) for
  their generators and provenance.

## AI Assistance

LLMs that assisted the development of this project:

| Model | Period |
| --- | --- |
| Qwen 3.5 Plus | 2026-03-15 – 2026-03-28 |
| Qwen 3.6 Plus | 2026-04-07 – 2026-04-15 |
| DeepSeek V4 Pro / V4 Flash | 2026-07-24 – 2026-07-25 |
| DeepSeek V4 Flash | 2026-11-15 – present |

## Build

Supported platforms: Linux (x86_64), macOS (universal), Windows (MinGW-w64).

`tool/build.py` extracts the bundled raylib archive into `build/` and configures
the project with CMake (`build_cmake/` with MinGW Makefiles on Windows,
`build_cmake_unix/` otherwise):

```bash
python3 tool/build.py
```

Manual build on Linux/macOS:

```bash
mkdir -p build && tar -xzf bin/raylib-5.5_linux_amd64.tar.gz -C build
cmake -S . -B build_cmake_unix -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build_cmake_unix --parallel 4
```

Manual build on Windows (MinGW):

```powershell
New-Item -ItemType Directory -Force -Path build | Out-Null
Expand-Archive -Path bin/raylib-5.5_win64_mingw-w64.zip -DestinationPath build -Force
cmake -S . -B build_cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_COMPILER=g++
cmake --build build_cmake --parallel 4
```

Run tests (assets and shaders are copied into the build directory at configure
time; the test executable opens a hidden GLFW window):

```bash
cmake --build build_cmake_unix --target alcubierre_tests --parallel 4
ctest --test-dir build_cmake_unix -R simulation --output-on-failure
```

On headless Linux, run the tests under `xvfb-run -a` with
`LIBGL_ALWAYS_SOFTWARE=1`. GitHub Actions builds all three platforms and runs
the test suite on Linux.

## Todo

- Exploration follow-ups: show resolved signals on the star map; probe consumables and anomaly listing
- Skills: training queue and prerequisite chains
- Drones follow-ups: mining drones (mining cycle and ore unload); drone items, market trading and station bay loading
- Player market orders and contracts (replacing fixed-price instant trades)
- Factions and reputation: relations affecting missions, markets and hostility
- Clones and implants tied into the capsule death flow
- Save system and offline progress for skills, manufacturing timers, per-site state and economy
- NPC navigation and combat AI
- Planetary development and wormholes
