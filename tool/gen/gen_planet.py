"""Generate a low-poly planet albedo map (equirectangular 2:1, flat colour bands).

Usage:
    python3 tool/gen/gen_planet.py --out assets/planets/kepler.png --seed 7 --brightness 1.25
    python3 tool/gen/gen_planet.py --out assets/planets/gas_giant.png --seed 13 --palette jupiter

Gas-giant palettes are banded; terrestrial palettes get oceans, land and ice.
The map is baked from 3D value noise sampled on the unit sphere, so the left and
right edges meet without a seam. Output is a plain 8-bit RGB PNG (zlib only).
"""

import argparse
import os
import struct
import zlib

import numpy as np

PALETTES = {
    "temperate": {
        "deep": (72, 104, 146),
        "shallow": (100, 138, 178),
        "lowland": (118, 146, 104),
        "highland": (168, 160, 128),
        "ice": (160, 172, 186),
    },
    "desert": {
        "deep": (84, 88, 102),
        "shallow": (116, 120, 130),
        "lowland": (192, 142, 90),
        "highland": (226, 192, 132),
        "ice": (166, 160, 148),
    },
    "volcanic": {
        "deep": (66, 50, 56),
        "shallow": (100, 74, 74),
        "lowland": (124, 104, 96),
        "highland": (172, 124, 100),
        "ice": (158, 154, 152),
    },
}

GAS_PALETTES = {
    "jupiter": {
        "pole": (78, 72, 70),
        "band_dark": (112, 92, 82),
        "band_mid": (158, 132, 108),
        "band_light": (202, 176, 140),
        "band_bright": (232, 210, 172),
    },
    "neptune": {
        "pole": (32, 54, 88),
        "band_dark": (50, 82, 124),
        "band_mid": (78, 122, 162),
        "band_light": (116, 158, 194),
        "band_bright": (158, 194, 220),
    },
    "saturn": {
        "pole": (146, 136, 118),
        "band_dark": (156, 136, 106),
        "band_mid": (198, 176, 138),
        "band_light": (226, 208, 172),
        "band_bright": (242, 230, 200),
    },
}


def hash3(x, y, z, seed):
    h = (x * 73856093) ^ (y * 19349663) ^ (z * 83492791) ^ np.int64(seed * 2654435761)
    h &= 0xFFFFFFFF
    h ^= h >> 13
    h = (h * 1274126177) & 0xFFFFFFFF
    h ^= h >> 16
    return (h & 0xFFFFFF).astype(np.float64) / float(0xFFFFFF)


def value_noise(p, seed):
    i = np.floor(p).astype(np.int64)
    f = p - i
    w = f * f * (3.0 - 2.0 * f)

    ix, iy, iz = i[..., 0], i[..., 1], i[..., 2]
    wx, wy, wz = w[..., 0], w[..., 1], w[..., 2]

    c000 = hash3(ix, iy, iz, seed)
    c100 = hash3(ix + 1, iy, iz, seed)
    c010 = hash3(ix, iy + 1, iz, seed)
    c110 = hash3(ix + 1, iy + 1, iz, seed)
    c001 = hash3(ix, iy, iz + 1, seed)
    c101 = hash3(ix + 1, iy, iz + 1, seed)
    c011 = hash3(ix, iy + 1, iz + 1, seed)
    c111 = hash3(ix + 1, iy + 1, iz + 1, seed)

    x00 = c000 + (c100 - c000) * wx
    x10 = c010 + (c110 - c010) * wx
    x01 = c001 + (c101 - c001) * wx
    x11 = c011 + (c111 - c011) * wx

    y0 = x00 + (x10 - x00) * wy
    y1 = x01 + (x11 - x01) * wy

    return y0 + (y1 - y0) * wz


def fbm(p, seed, octaves, gain=0.5, lacunarity=2.0):
    total = np.zeros(p.shape[:-1])
    amplitude = 1.0
    frequency = 1.0
    norm = 0.0
    for octave in range(octaves):
        total += amplitude * value_noise(p * frequency, seed + octave * 1013)
        norm += amplitude
        amplitude *= gain
        frequency *= lacunarity
    return total / norm


def direction_grid(width, height):
    u = (np.arange(width) + 0.5) / width
    v = (np.arange(height) + 0.5) / height

    lon = u[None, :] * (2.0 * np.pi)
    lat = (0.5 - v[:, None]) * np.pi

    cos_lat = np.cos(lat)
    x = cos_lat * np.sin(lon)
    y = np.broadcast_to(np.sin(lat), (height, width))
    z = cos_lat * np.cos(lon)

    return np.stack([x, y, z], axis=-1), lat, np.broadcast_to(lat, (height, width))


def classify(elevation, abs_lat, sea_level, ice_latitude, palette):
    height, width = elevation.shape
    out = np.zeros((height, width, 3), np.uint8)

    sea = elevation < sea_level
    shelf = sea & (elevation > sea_level - 0.055)
    lowland = (~sea) & (elevation < sea_level + 0.16)
    highland = (~sea) & (elevation >= sea_level + 0.16)
    ice = abs_lat > ice_latitude

    out[sea] = palette["deep"]
    out[shelf] = palette["shallow"]
    out[lowland] = palette["lowland"]
    out[highland] = palette["highland"]
    out[ice] = palette["ice"]

    return out, sea, ice


def gas_texture(dirs, lat_grid, palette, seed, width, height):
    abs_lat = np.abs(lat_grid)

    warp = (fbm(dirs * 1.8, seed + 11, 3) - 0.5) * 0.55
    band_coord = lat_grid * 9.0 + warp * 1.7
    value = (
        0.55 * np.sin(band_coord)
        + 0.28 * np.sin(band_coord * 2.3 + 1.1)
        + 0.17 * np.sin(band_coord * 0.55 + 0.4)
    )
    value += (fbm(dirs * 5.5, seed + 31, 3) - 0.5) * 0.35

    edges = np.array([-0.55, -0.18, 0.18, 0.55])
    index = np.digitize(value, edges)
    colors = np.array(
        [
            palette["band_dark"],
            palette["band_mid"],
            palette["band_light"],
            palette["band_bright"],
            palette["band_mid"],
        ],
        dtype=np.uint8,
    )
    out = colors[index]

    pole_noise = (fbm(dirs * 4.0, seed + 51, 2) - 0.5) * 0.10
    polar = abs_lat > (np.radians(72.0) + pole_noise)
    out[polar] = palette["pole"]

    return out


def write_png(path, rgb):
    height, width, _ = rgb.shape
    raw = b"".join(b"\x00" + rgb[row].tobytes() for row in range(height))

    def chunk(tag, data):
        return (
            struct.pack(">I", len(data))
            + tag
            + data
            + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
        )

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9))
    png += chunk(b"IEND", b"")

    with open(path, "wb") as handle:
        handle.write(png)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True)
    parser.add_argument("--seed", type=int, default=7)
    parser.add_argument("--size", type=int, default=2048, help="map width, height is half")
    parser.add_argument(
        "--palette",
        default="temperate",
        choices=sorted({**PALETTES, **GAS_PALETTES}),
    )
    parser.add_argument("--sea-level", type=float, default=0.52)
    parser.add_argument("--ice-latitude", type=float, default=74.0, help="degrees")
    parser.add_argument("--continent-scale", type=float, default=2.4)
    parser.add_argument("--brightness", type=float, default=1.0, help="palette multiplier")
    args = parser.parse_args()

    width = args.size
    height = width // 2
    gas = args.palette in GAS_PALETTES
    source_palette = GAS_PALETTES[args.palette] if gas else PALETTES[args.palette]
    palette = {
        key: tuple(min(255, int(round(channel * args.brightness))) for channel in color)
        for key, color in source_palette.items()
    }

    dirs, _, lat_grid = direction_grid(width, height)

    if gas:
        rgb = gas_texture(dirs, lat_grid, palette, args.seed, width, height)
    else:
        warp_x = fbm(dirs * 1.3, args.seed + 11, 2) - 0.5
        warp_y = fbm(dirs * 1.3, args.seed + 23, 2) - 0.5
        warp_z = fbm(dirs * 1.3, args.seed + 37, 2) - 0.5
        warp = np.stack([warp_x, warp_y, warp_z], axis=-1) * 0.45

        elevation = fbm((dirs + warp) * args.continent_scale, args.seed, 5)
        elevation += 0.22 * (fbm(dirs * 0.7, args.seed + 53, 2) - 0.5)

        abs_lat = np.abs(lat_grid)
        ice_noise = (fbm(dirs * 3.0, args.seed + 71, 2) - 0.5) * 0.035
        ice_latitude = np.radians(args.ice_latitude) - ice_noise * np.pi

        rgb, sea, ice = classify(elevation, abs_lat, args.sea_level, ice_latitude, palette)

    directory = os.path.dirname(os.path.abspath(args.out))
    os.makedirs(directory, exist_ok=True)
    write_png(args.out, rgb)

    if gas:
        print(
            "wrote %s %dx%d  gas  seed %d  palette %s"
            % (args.out, width, height, args.seed, args.palette)
        )
        return

    print(
        "wrote %s %dx%d  ocean %.1f%%  ice %.1f%%  seed %d  palette %s"
        % (
            args.out,
            width,
            height,
            100.0 * sea.mean(),
            100.0 * ice.mean(),
            args.seed,
            args.palette,
        )
    )


if __name__ == "__main__":
    main()
