"""Generate the ship-destruction fireball flipbook.

Usage:
    python3 tool/gen/gen_explosion.py --out assets/vfx/explosion_fire.png

The atlas is an 8x8 grid of 128 px tiles, frames ordered left-to-right,
top-to-bottom. Each frame is a turbulent fireball rendered offline from 3D
value noise: a growing, thinning shell plus an early bright core, coloured by a
temperature ramp. Output is an 8-bit RGBA PNG (zlib only).
"""

import argparse
import struct
import zlib

import numpy as np

TILES = 8
TILE = 128
FRAMES = TILES * TILES

RAMP_STOPS = np.array([0.00, 0.25, 0.50, 0.72, 0.88, 1.00])
RAMP_COLORS = np.array([
    (0.25, 0.020, 0.000),
    (0.90, 0.160, 0.020),
    (1.00, 0.480, 0.080),
    (1.00, 0.780, 0.300),
    (1.00, 0.940, 0.720),
    (1.00, 1.000, 0.960),
])


def chunk(tag, data):
    return (struct.pack(">I", len(data)) + tag + data
            + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))


def write_png(path, rgba):
    height, width, _ = rgba.shape
    raw = b"".join(b"\x00" + rgba[y].tobytes() for y in range(height))
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as handle:
        handle.write(png)


def hash3(x, y, z, seed):
    v = np.sin(x * 127.1 + y * 311.7 + z * 74.7 + seed * 13.13) * 43758.5453123
    return v - np.floor(v)


def value_noise3(x, y, z, seed):
    ix = np.floor(x)
    iy = np.floor(y)
    iz = np.floor(z)
    fx = x - ix
    fy = y - iy
    fz = z - iz
    ux = fx * fx * (3.0 - 2.0 * fx)
    uy = fy * fy * (3.0 - 2.0 * fy)
    uz = fz * fz * (3.0 - 2.0 * fz)

    def corner(dx, dy, dz):
        return hash3(ix + dx, iy + dy, iz + dz, seed)

    c000 = corner(0, 0, 0)
    c100 = corner(1, 0, 0)
    c010 = corner(0, 1, 0)
    c110 = corner(1, 1, 0)
    c001 = corner(0, 0, 1)
    c101 = corner(1, 0, 1)
    c011 = corner(0, 1, 1)
    c111 = corner(1, 1, 1)

    x00 = c000 + (c100 - c000) * ux
    x10 = c010 + (c110 - c010) * ux
    x01 = c001 + (c101 - c001) * ux
    x11 = c011 + (c111 - c011) * ux
    y0 = x00 + (x10 - x00) * uy
    y1 = x01 + (x11 - x01) * uy
    return y0 + (y1 - y0) * uz


def fbm3(x, y, z, seed, octaves=4):
    total = np.zeros_like(x)
    amplitude = 0.5
    frequency = 1.0
    norm = 0.0
    for octave in range(octaves):
        total += amplitude * value_noise3(
            x * frequency, y * frequency, z * frequency, seed + octave * 7)
        norm += amplitude
        frequency *= 2.03
        amplitude *= 0.5
    return total / norm


def smoothstep(edge0, edge1, x):
    t = np.clip((x - edge0) / (edge1 - edge0), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def ramp(temperature):
    channels = [
        np.interp(temperature, RAMP_STOPS, RAMP_COLORS[:, i])
        for i in range(3)
    ]
    return channels


def frame_image(index):
    p = index / float(FRAMES - 1)

    axis = (np.arange(TILE, dtype=np.float32) + 0.5) / TILE - 0.5
    x, y = np.meshgrid(axis, axis)
    r = np.sqrt(x * x + y * y)

    grow = 1.0 - (1.0 - p) ** 1.8
    radius = 0.06 + 0.34 * grow
    thickness = 0.08 + 0.10 * p
    fade = 1.0 - np.clip((p - 0.72) / 0.28, 0.0, 1.0) ** 1.4

    warp = fbm3(x * 2.4, y * 2.4, p * 1.4, 11) - 0.5
    wobbled = r + warp * 0.20
    shell = np.exp(-((wobbled - radius) / thickness) ** 2)

    puff = 0.35 + 0.75 * fbm3(x * 5.0 + 3.1, y * 5.0, p * 2.6, 29)
    core = (1.0 - np.clip(r / np.maximum(radius * 0.75, 0.04), 0.0, 1.0)) \
        * (1.0 - p) ** 2.2

    tile_edge = 1.0 - smoothstep(0.38, 0.46, r)
    density = (shell * puff + core * 0.70) * tile_edge * fade
    temperature = np.clip(density * 0.60 + core * 0.45 + 0.03, 0.0, 1.0)

    red, green, blue = ramp(temperature)
    alpha = np.clip(density * 0.95, 0.0, 1.0)

    tile = np.zeros((TILE, TILE, 4), dtype=np.uint8)
    tile[..., 0] = np.clip(red * 255.0, 0, 255).astype(np.uint8)
    tile[..., 1] = np.clip(green * 255.0, 0, 255).astype(np.uint8)
    tile[..., 2] = np.clip(blue * 255.0, 0, 255).astype(np.uint8)
    tile[..., 3] = (alpha * 255.0).astype(np.uint8)
    return tile


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", default="assets/vfx/explosion_fire.png")
    args = parser.parse_args()

    atlas = np.zeros((TILE * TILES, TILE * TILES, 4), dtype=np.uint8)
    for index in range(FRAMES):
        tile = frame_image(index)
        row = index // TILES
        col = index % TILES
        atlas[row * TILE:(row + 1) * TILE, col * TILE:(col + 1) * TILE] = tile
        if index % 8 == 0:
            mean_alpha = tile[..., 3].mean()
            print("frame %2d  mean alpha %5.1f" % (index, mean_alpha))

    write_png(args.out, atlas)
    print("wrote", args.out, atlas.shape[1], "x", atlas.shape[0])


if __name__ == "__main__":
    main()
