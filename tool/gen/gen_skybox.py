"""Bake a starfield skybox (6 cubemap face PNGs) with stars, nebula and a Milky Way band.

Usage:
    python3 tool/gen/gen_skybox.py
    python3 tool/gen/gen_skybox.py --out assets/skybox --size 2048 --seed 42

Faces follow the OpenGL cubemap convention used by skybox::cubemap_direction:
px, nx, py, ny, pz, nz. Output is plain 8-bit RGB PNG (zlib only).
"""

import argparse
import math
import os
import struct
import zlib

import numpy as np

FACE_NAMES = ["px", "nx", "py", "ny", "pz", "nz"]
FACE_NORMALS = np.array(
    [
        [1.0, 0.0, 0.0],
        [-1.0, 0.0, 0.0],
        [0.0, 1.0, 0.0],
        [0.0, -1.0, 0.0],
        [0.0, 0.0, 1.0],
        [0.0, 0.0, -1.0],
    ],
    np.float32,
)

BAND_NORMAL = np.array([0.44, 0.72, 0.53], np.float32)
BAND_NORMAL /= np.linalg.norm(BAND_NORMAL)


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


def smoothstep(edge0, edge1, x):
    t = np.clip((x - edge0) / (edge1 - edge0), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def face_directions(face, size):
    coord = (np.arange(size, dtype=np.float64) + 0.5) * (2.0 / size) - 1.0
    s = np.broadcast_to(coord[None, :], (size, size))
    t = np.broadcast_to(coord[:, None], (size, size))
    ones = np.ones((size, size))

    if face == 0:
        x, y, z = ones, -t, -s
    elif face == 1:
        x, y, z = -ones, -t, s
    elif face == 2:
        x, y, z = s, ones, t
    elif face == 3:
        x, y, z = s, -ones, -t
    elif face == 4:
        x, y, z = s, -t, ones
    else:
        x, y, z = -s, -t, -ones

    dirs = np.stack([x, y, z], axis=-1)
    dirs /= np.sqrt(np.sum(dirs * dirs, axis=-1, keepdims=True))
    return dirs, s, t


def sky_layer(dirs, seed):
    lat = np.arcsin(np.clip(dirs @ BAND_NORMAL, -1.0, 1.0))

    warp = np.stack(
        [
            fbm(dirs * 1.7 + 3.1, seed + 101, 2),
            fbm(dirs * 1.7 + 7.7, seed + 211, 2),
            fbm(dirs * 1.7 + 11.3, seed + 307, 2),
        ],
        axis=-1,
    ) - 0.5
    warped = dirs + warp * 0.55

    cloud_a = fbm(warped * 2.3, seed + 11, 5)
    cloud_b = fbm(warped * 3.6, seed + 29, 4)
    filament = fbm(warped * 7.5, seed + 71, 4)
    band_cloud = fbm(dirs * 4.6 + warp * 0.35, seed + 41, 5)
    dust_noise = fbm(dirs * 8.5, seed + 53, 5)

    band_core = np.exp(-((lat / 0.115) ** 2))
    band_wide = np.exp(-((lat / 0.30) ** 2))
    dust = smoothstep(0.50, 0.66, dust_noise) * band_core

    mask_a = smoothstep(0.53, 0.76, cloud_a)
    mask_b = smoothstep(0.58, 0.80, cloud_b)
    wisps = 0.55 + 0.85 * smoothstep(0.30, 0.70, filament)

    sky = np.empty(lat.shape + (3,), np.float64)
    sky[:] = (0.003, 0.005, 0.010)
    sky += (
        (mask_a * wisps * (1.0 - 0.35 * dust))[..., None]
        * np.array([0.20, 0.42, 0.62])
        * 0.30
    )
    sky += (
        (mask_b * wisps * (1.0 - 0.25 * dust))[..., None]
        * np.array([0.48, 0.20, 0.45])
        * 0.26
    )

    band_glow = (
        band_core
        * (0.40 + 0.60 * smoothstep(0.34, 0.72, band_cloud))
        * (1.0 - 0.88 * dust)
    )
    sky += band_glow[..., None] * np.array([0.62, 0.66, 0.78]) * 0.18
    sky += (band_wide * (1.0 - 0.55 * dust))[..., None] * np.array([0.35, 0.40, 0.55]) * 0.032
    return sky


def face_sky_layer(face, size, seed, chunk_rows=256):
    dirs, _, _ = face_directions(face, size)
    sky = np.empty((size, size, 3), np.float64)
    for y0 in range(0, size, chunk_rows):
        y1 = min(y0 + chunk_rows, size)
        sky[y0:y1] = sky_layer(dirs[y0:y1], seed)
    return sky


def blackbody_rgb(temps):
    t = temps / 100.0
    r = np.where(
        t <= 66.0,
        255.0,
        329.698727446 * np.power(np.maximum(t - 60.0, 1e-3), -0.1332047592),
    )
    g = np.where(
        t <= 66.0,
        99.4708025861 * np.log(np.maximum(t, 1.0)) - 161.1195681661,
        288.1221695283 * np.power(np.maximum(t - 60.0, 1e-3), -0.0755148492),
    )
    b = np.where(
        t >= 66.0,
        255.0,
        np.where(
            t <= 19.0,
            0.0,
            138.5177312231 * np.log(np.maximum(t - 10.0, 1e-3)) - 305.0447927307,
        ),
    )
    rgb = np.clip(np.stack([r, g, b], axis=-1) / 255.0, 0.0, 1.0)
    rgb /= np.maximum(np.max(rgb, axis=-1, keepdims=True), 1e-3)
    return rgb


def make_stars(rng, size, uniform_count, band_count, band_e1, band_e2):
    dirs_u = rng.normal(size=(uniform_count, 3))
    dirs_u /= np.linalg.norm(dirs_u, axis=1, keepdims=True)

    lon = rng.uniform(0.0, 2.0 * math.pi, band_count)
    width = np.where(rng.uniform(size=band_count) < 0.75, 0.10, 0.28)
    lat = rng.normal(size=band_count) * width
    dirs_b = (
        np.cos(lat)[:, None]
        * (
            np.cos(lon)[:, None] * band_e1[None, :]
            + np.sin(lon)[:, None] * band_e2[None, :]
        )
        + np.sin(lat)[:, None] * BAND_NORMAL[None, :]
    )
    dirs_b /= np.linalg.norm(dirs_b, axis=1, keepdims=True)

    dirs = np.concatenate([dirs_u, dirs_b], axis=0).astype(np.float32)
    count = dirs.shape[0]

    u = rng.uniform(size=count)
    lum = 0.16 + 0.84 * u**3.5
    lum[uniform_count:] *= 0.85

    temp = np.clip(rng.lognormal(math.log(5600.0), 0.38, count), 2300.0, 14000.0)
    colors = blackbody_rgb(temp).astype(np.float32)

    sigma = np.radians(0.038 + 0.082 * lum**1.4).astype(np.float32)
    glow = (0.10 * smoothstep(0.65, 0.95, lum)).astype(np.float32)

    return {
        "dirs": dirs,
        "lum": lum.astype(np.float32),
        "colors": colors,
        "sigma": sigma,
        "glow": glow,
    }


def splat_stars_face(face, img, size, stars):
    normal = FACE_NORMALS[face]
    dirs = stars["dirs"]
    sigma_all = stars["sigma"]
    glow_all = stars["glow"]
    rcut = sigma_all * np.where(glow_all > 0.0, 7.0, 3.2)

    dots = dirs @ normal
    candidates = np.nonzero(
        dots > np.cos(np.minimum(0.9553 + rcut, math.pi * 0.999))
    )[0]

    sub = (np.arange(4, dtype=np.float32) + 0.5) / 4.0

    for idx in candidates:
        x, y, z = (float(v) for v in dirs[idx])
        if face == 0:
            s, t = -z / x, -y / x
        elif face == 1:
            s, t = z / (-x), -y / (-x)
        elif face == 2:
            s, t = x / y, z / y
        elif face == 3:
            s, t = x / (-y), -z / (-y)
        elif face == 4:
            s, t = x / z, -y / z
        else:
            s, t = -x / (-z), -y / (-z)

        sigma = float(sigma_all[idx])
        rpx = float(rcut[idx]) * size * 0.5 * (1.0 + s * s + t * t) + 2.0
        cx = (s * 0.5 + 0.5) * size - 0.5
        cy = (t * 0.5 + 0.5) * size - 0.5

        x0 = max(int(math.floor(cx - rpx)), 0)
        x1 = min(int(math.ceil(cx + rpx)), size - 1)
        y0 = max(int(math.floor(cy - rpx)), 0)
        y1 = min(int(math.ceil(cy + rpx)), size - 1)
        if x0 > x1 or y0 > y1:
            continue

        xs = np.arange(x0, x1 + 1, dtype=np.float32)
        ys = np.arange(y0, y1 + 1, dtype=np.float32)
        S = 2.0 * (xs[:, None] + sub[None, :]) / size - 1.0
        T = 2.0 * (ys[:, None] + sub[None, :]) / size - 1.0
        S = np.broadcast_to(S[None, :, :, None], (len(ys), len(xs), 4, 4))
        T = np.broadcast_to(T[:, None, None, :], (len(ys), len(xs), 4, 4))

        if face == 0:
            dx, dy, dz = 1.0, -T, -S
        elif face == 1:
            dx, dy, dz = -1.0, -T, S
        elif face == 2:
            dx, dy, dz = S, 1.0, T
        elif face == 3:
            dx, dy, dz = S, -1.0, -T
        elif face == 4:
            dx, dy, dz = S, -T, 1.0
        else:
            dx, dy, dz = -S, -T, -1.0

        inv_len = 1.0 / np.sqrt(dx * dx + dy * dy + dz * dz)
        dot = (dx * x + dy * y + dz * z) * inv_len
        angle = np.arccos(np.clip(dot, -1.0, 1.0))
        q = (angle / sigma) ** 2
        w = np.exp(-np.power(q, 2.8))
        glow = float(glow_all[idx])
        if glow > 0.0:
            w += glow * np.exp(-angle / (sigma * 1.9))
        amount = float(stars["lum"][idx]) * w.mean(axis=(2, 3))

        img[y0 : y1 + 1, x0 : x1 + 1] += (
            amount[..., None] * stars["colors"][idx][None, None, :]
        )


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
    parser.add_argument("--out", default="assets/skybox", help="output directory")
    parser.add_argument("--size", type=int, default=2048, help="cubemap face size")
    parser.add_argument("--seed", type=float, default=42.0)
    parser.add_argument("--stars", type=int, default=5000, help="uniform sky stars")
    parser.add_argument("--band-stars", type=int, default=11000, help="Milky Way stars")
    args = parser.parse_args()

    rng = np.random.default_rng(int(args.seed))
    seed = args.seed

    e1 = np.cross(BAND_NORMAL, np.array([0.0, 0.0, 1.0], np.float32))
    e1 /= np.linalg.norm(e1)
    e2 = np.cross(BAND_NORMAL, e1)

    stars = make_stars(rng, args.size, args.stars, args.band_stars, e1, e2)

    os.makedirs(args.out, exist_ok=True)
    for face, name in enumerate(FACE_NAMES):
        img = face_sky_layer(face, args.size, seed).astype(np.float32)
        splat_stars_face(face, img, args.size, stars)

        rgb = np.clip(np.rint(img * 255.0), 0, 255).astype(np.uint8)
        path = os.path.join(args.out, name + ".png")
        write_png(path, rgb)
        print(
            "wrote %s %dx%d  mean %.2f  max %d"
            % (path, args.size, args.size, rgb.mean(), rgb.max())
        )


if __name__ == "__main__":
    main()
