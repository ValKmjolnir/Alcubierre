"""Render one volumetric explosion still (A1 experiment).

This is a separate path from ``gen_explosion.py``.  The old script bakes a 2D
shell + density ramp; this one builds a small 3D density/temperature field,
ray-marches it with emission + absorption, and writes a straight-alpha RGBA
tile that ``fireball.fs`` can consume unchanged.

Usage:
    python3 tool/gen/gen_explosion_volume.py --frame 0.45 --size 256 \
        --out tool/out/explosion_volume/explosion_fire_volume_256_p45.png \
        --compare tool/out/explosion_volume/explosion_still_compare_p45.png
"""

import argparse
import struct
import sys
import zlib
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_explosion import fbm3, smoothstep, write_png  # noqa: E402

# Temperature ramp: soot -> deep red -> orange -> yellow -> white.
RAMP_STOPS = np.array([0.00, 0.12, 0.30, 0.50, 0.70, 0.86, 0.96, 1.00])
RAMP_COLORS = np.array([
    (0.020, 0.004, 0.000),
    (0.280, 0.015, 0.000),
    (0.850, 0.100, 0.010),
    (1.000, 0.380, 0.040),
    (1.000, 0.680, 0.180),
    (1.000, 0.900, 0.550),
    (1.000, 0.980, 0.880),
    (1.000, 1.000, 1.000),
])

FONT = {
    " ": ("00000", "00000", "00000", "00000", "00000", "00000", "00000"),
    "O": ("01110", "10001", "10001", "10001", "10001", "10001", "01110"),
    "L": ("10000", "10000", "10000", "10000", "10000", "10000", "11111"),
    "D": ("11110", "10001", "10001", "10001", "10001", "10001", "11110"),
    "N": ("10001", "11001", "10101", "10011", "10001", "10001", "10001"),
    "E": ("11111", "10000", "10000", "11110", "10000", "10000", "11111"),
    "W": ("10001", "10001", "10001", "10101", "10101", "11011", "10001"),
    "1": ("00100", "01100", "00100", "00100", "00100", "00100", "01110"),
    "2": ("01110", "10001", "00001", "00010", "00100", "01000", "11111"),
    "5": ("11111", "10000", "11110", "00001", "00001", "10001", "01110"),
    "6": ("00110", "01000", "10000", "11110", "10001", "10001", "01110"),
    "8": ("01110", "10001", "10001", "01110", "10001", "10001", "01110"),
    "0": ("01110", "10001", "10011", "10101", "11001", "10001", "01110"),
    "4": ("00010", "00110", "01010", "10010", "11111", "00010", "00010"),
    "7": ("11111", "00001", "00010", "00100", "01000", "01000", "01000"),
    "9": ("01110", "10001", "10001", "01111", "00001", "00010", "01100"),
    "P": ("11110", "10001", "10001", "11110", "10000", "10000", "10000"),
    ".": ("00000", "00000", "00000", "00000", "00000", "00110", "00110"),
}


def ramp(t):
    flat = t.reshape(-1)
    out = np.empty((flat.size, 3), dtype=np.float32)
    for c in range(3):
        out[:, c] = np.interp(flat, RAMP_STOPS, RAMP_COLORS[:, c])
    return out.reshape(t.shape + (3,))


def build_volume(p, grid, flow=False):
    coords = (np.arange(grid, dtype=np.float32) + 0.5) / grid - 0.5
    z, y, x = np.meshgrid(coords, coords, coords, indexing="ij")

    grow = 1.0 - (1.0 - p) ** 1.8
    radius = 0.080 + 0.350 * grow
    heat = (1.0 - p) ** 0.85
    phase = 0.0 if flow else p

    # Vector domain warp: three low-frequency fields, different seeds.
    wa = (fbm3(x * 2.3 + 1.7, y * 2.3 - 0.4, z * 2.3 + phase * 0.9, 11, 3) - 0.5).astype(np.float32)
    wb = (fbm3(x * 2.3 - 2.1, y * 2.3 + 1.3, z * 2.3 - phase * 0.7, 23, 3) - 0.5).astype(np.float32)
    wc = (fbm3(x * 2.3 + 0.6, y * 2.3 + 2.9, z * 2.3 + phase * 1.1, 37, 3) - 0.5).astype(np.float32)

    wx = x + 0.14 * wa + 0.05 * wb
    wy = y + 0.14 * wb + 0.05 * wc
    wz = z + 0.14 * wc + 0.05 * wa
    r = np.sqrt(wx * wx + wy * wy + wz * wz) + 1e-6

    if flow:
        scale = 0.35 + 0.80 * grow
        angle = 1.35 * p
        ca, sa = np.cos(angle), np.sin(angle)
        qx = (wx * ca - wy * sa) / scale
        qy = (wx * sa + wy * ca) / scale
        qz = wz / scale
        qr = np.sqrt(qx * qx + qy * qy + qz * qz) + 1e-6
        drift = 0.08 * p
        qx = qx + drift * qx / qr
        qy = qy + drift * qy / qr
        qz = qz + drift * qz / qr
        nx, ny, nz = qx, qy, qz
    else:
        nx, ny, nz = wx, wy, wz

    # Filled body (not a shell), with low-frequency lobes and high-frequency churn.
    body = 1.0 - smoothstep(0.35 * radius, 1.18 * radius, r)
    lobe = (fbm3(nx * 3.2, ny * 3.2, nz * 3.2 + phase * 0.5, 41, 4)).astype(np.float32)
    detail = (fbm3(nx * 14.0 + 5.1, ny * 14.0, nz * 14.0 - phase * 3.0, 53, 4)).astype(np.float32)
    ridge = 1.0 - np.abs(2.0 * fbm3(nx * 8.0 - 2.0, ny * 8.0, nz * 8.0 + phase * 1.7, 71, 3) - 1.0)
    pockets = smoothstep(0.18, 0.52, fbm3(nx * 6.0 + 4.2, ny * 6.0, nz * 6.0 - phase * 1.3, 83, 3))

    core = np.exp(-((r / (0.26 * radius + 1e-4)) ** 2)) * heat * (0.65 + 0.60 * detail)
    sheets = smoothstep(0.48, 0.60, fbm3(nx * 20.0 + 9.4, ny * 20.0, nz * 20.0 + phase * 4.0, 101, 4))
    veins = smoothstep(0.52, 0.68, fbm3(nx * 12.0 - 3.7, ny * 12.0, nz * 12.0 - phase * 2.2, 111, 3))

    density = body * (0.30 + 0.95 * lobe) * (0.20 + 1.55 * detail) * (0.35 + 1.15 * ridge) * pockets
    density = density * (0.35 + 1.5 * sheets) * (0.50 + 1.2 * veins)
    density = density + 1.35 * core
    density = np.clip(density, 0.0, 3.0)

    # Outer smoke: a dark, absorbing shell with a ragged edge.
    soot = smoothstep(0.82 * radius, 1.02 * radius, r)
    soot = soot * (1.0 - smoothstep(1.02 * radius, 1.28 * radius, r))
    soot = soot * (0.30 + 0.50 * p)
    soot = soot * (0.50 + 0.85 * detail)
    soot = soot * (0.55 + 0.60 * lobe)
    soot = soot * smoothstep(0.22, 0.52, fbm3(nx * 4.5 + 7.3, ny * 4.5, nz * 4.5 - phase * 0.8, 91, 3))
    soot = soot * (0.45 + 1.10 * sheets)
    soot = np.clip(soot, 0.0, 1.0)

    temperature = np.exp(-((r / (1.10 * radius + 1e-4)) ** 2)) * heat
    temperature = temperature + 1.05 * core
    temperature = temperature * (0.72 + 0.55 * detail) * (0.55 + 0.65 * ridge)
    temperature = temperature * (0.75 + 0.55 * sheets)
    temperature = np.clip(temperature, 0.0, 1.0)

    tile_edge = (1.0 - smoothstep(0.40, 0.47, r)) * (
        1.0 - smoothstep(0.40, 0.47, np.sqrt(x * x + y * y)))
    end_fade = 1.0 - smoothstep(0.82, 1.0, p)
    density = np.clip(density * tile_edge * end_fade, 0.0, 3.0)
    soot = np.clip(soot * tile_edge * end_fade, 0.0, 1.0)
    temperature = np.clip(temperature * tile_edge * end_fade, 0.0, 1.0)

    emission = ramp(temperature) * (7.0 * temperature ** 2.0 + 0.40 * temperature)[..., None]
    emission = emission * (0.55 + 1.8 * sheets)[..., None]
    emission = emission + ramp(np.full_like(temperature, 0.08)) * (0.025 * soot)[..., None]

    sigma = (1.8 + 1.5 * (1.0 - p)) * density + 5.0 * soot

    flash = np.exp(-((p / 0.06) ** 2))
    flash_mask = (1.0 - smoothstep(0.045, 0.085, r)) * (0.70 + 0.60 * detail)
    sigma = sigma + 20.0 * flash * flash_mask
    emission = emission + np.array([1.0, 0.98, 0.95], dtype=np.float32) * (
        25.0 * flash * flash_mask)[..., None]
    return sigma.astype(np.float32), emission.astype(np.float32)


def sample_plane(plane, ix0, ix1, iy0, iy1, fx, fy):
    if plane.ndim == 3:
        fx = fx[..., None]
        fy = fy[..., None]
    v00 = plane[iy0, ix0]
    v10 = plane[iy0, ix1]
    v01 = plane[iy1, ix0]
    v11 = plane[iy1, ix1]
    top = v00 * (1.0 - fx) + v10 * fx
    bot = v01 * (1.0 - fx) + v11 * fx
    return top * (1.0 - fy) + bot * fy


def render(sigma, emission, size, z_start=-0.60, z_end=0.60, steps=256):
    grid = sigma.shape[0]
    coord = (np.arange(size, dtype=np.float32) + 0.5) / size - 0.5
    px, py = np.meshgrid(coord, coord)

    gx = (px + 0.5) * (grid - 1)
    gy = (py + 0.5) * (grid - 1)
    ix0 = np.floor(gx).astype(np.int32)
    iy0 = np.floor(gy).astype(np.int32)
    fx = (gx - ix0).astype(np.float32)
    fy = (gy - iy0).astype(np.float32)
    ix0 = np.clip(ix0, 0, grid - 2)
    iy0 = np.clip(iy0, 0, grid - 2)
    ix1 = ix0 + 1
    iy1 = iy0 + 1

    dz = (z_end - z_start) / steps
    color = np.zeros((size, size, 3), dtype=np.float32)
    trans = np.ones((size, size), dtype=np.float32)

    for k in range(steps):
        z = z_start + (k + 0.5) * dz
        gz = (z + 0.5) * (grid - 1)
        iz0 = int(np.floor(gz))
        if iz0 < 0 or iz0 >= grid - 1:
            continue
        fz = np.float32(gz - iz0)

        sig0 = sample_plane(sigma[iz0], ix0, ix1, iy0, iy1, fx, fy)
        sig1 = sample_plane(sigma[iz0 + 1], ix0, ix1, iy0, iy1, fx, fy)
        sig = sig0 * (1.0 - fz) + sig1 * fz
        a = 1.0 - np.exp(-sig * dz)

        e0 = sample_plane(emission[iz0], ix0, ix1, iy0, iy1, fx, fy)
        e1 = sample_plane(emission[iz0 + 1], ix0, ix1, iy0, iy1, fx, fy)
        e = e0 * (1.0 - fz) + e1 * fz

        color += trans[..., None] * e * a[..., None]
        trans *= (1.0 - a)

    alpha = 1.0 - trans
    alpha = alpha * smoothstep(0.015, 0.10, alpha)
    color = 1.0 - np.exp(-1.25 * color)
    rgb = np.zeros_like(color)
    solid = alpha > 0.01
    rgb[solid] = color[solid] / alpha[solid, None]
    rgb = np.clip(rgb, 0.0, 1.0)
    return rgb, np.clip(alpha, 0.0, 1.0)


def read_png_rgba(path):
    data = Path(path).read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n", path
    pos = 8
    idat = b""
    width = height = None
    while pos < len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        tag = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b"IHDR":
            width, height, depth, color_type, _, _, interlace = struct.unpack(
                ">IIBBBBB", chunk)
            assert depth == 8 and color_type == 6 and interlace == 0, path
        elif tag == b"IDAT":
            idat += chunk
        elif tag == b"IEND":
            break

    raw = zlib.decompress(idat)
    stride = width * 4
    out = np.empty((height, width, 4), dtype=np.uint8)
    for row in range(height):
        base = row * (stride + 1)
        assert raw[base] == 0, "only filter 0 PNGs are supported"
        out[row] = np.frombuffer(raw[base + 1:base + 1 + stride], dtype=np.uint8).reshape(width, 4)
    return out


def resize_bilinear(img, size):
    h, w = img.shape[:2]
    ys = (np.arange(size, dtype=np.float32) + 0.5) * h / size - 0.5
    xs = (np.arange(size, dtype=np.float32) + 0.5) * w / size - 0.5
    y0 = np.floor(ys).astype(np.int32)
    x0 = np.floor(xs).astype(np.int32)
    fy = (ys - y0).astype(np.float32)[:, None, None]
    fx = (xs - x0).astype(np.float32)[None, :, None]
    y0 = np.clip(y0, 0, h - 1)
    x0 = np.clip(x0, 0, w - 1)
    y1 = np.clip(y0 + 1, 0, h - 1)
    x1 = np.clip(x0 + 1, 0, w - 1)
    a = img[y0][:, x0].astype(np.float32)
    b = img[y0][:, x1].astype(np.float32)
    c = img[y1][:, x0].astype(np.float32)
    d = img[y1][:, x1].astype(np.float32)
    top = a * (1.0 - fx) + b * fx
    bot = c * (1.0 - fx) + d * fx
    return top * (1.0 - fy) + bot * fy


def composite(rgba, rgb_bg):
    rgb = rgba[..., :3]
    alpha = rgba[..., 3:4]
    return np.clip(rgb * alpha + rgb_bg * (1.0 - alpha), 0.0, 1.0)


def draw_text(canvas, x, y, text, color, scale=2):
    for ch in text:
        glyph = FONT.get(ch)
        if glyph:
            for row, bits in enumerate(glyph):
                for col, bit in enumerate(bits):
                    if bit == "1":
                        canvas[y + row * scale:y + (row + 1) * scale,
                               x + col * scale:x + (col + 1) * scale] = color
        x += (5 + 1) * scale


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--frame", type=float, default=0.45)
    parser.add_argument("--size", type=int, default=256)
    parser.add_argument("--grid", type=int, default=128)
    parser.add_argument("--steps", type=int, default=256)
    parser.add_argument("--flow", action="store_true")
    parser.add_argument("--out", default="tool/out/explosion_volume/explosion_fire_volume_256_p45.png")
    parser.add_argument("--view", default="tool/out/explosion_volume/explosion_fire_volume_256_p45_dark.png")
    parser.add_argument("--compare", default="tool/out/explosion_volume/explosion_still_compare_p45.png")
    parser.add_argument("--old-atlas", default="assets/vfx/explosion_fire.png")
    args = parser.parse_args()

    p = float(np.clip(args.frame, 0.0, 1.0))
    sigma, emission = build_volume(p, args.grid, flow=args.flow)
    rgb, alpha = render(sigma, emission, args.size, steps=args.steps)

    rgba = np.empty((args.size, args.size, 4), dtype=np.uint8)
    rgba[..., :3] = np.clip(rgb * 255.0 + 0.5, 0, 255).astype(np.uint8)
    rgba[..., 3] = np.clip(alpha * 255.0 + 0.5, 0, 255).astype(np.uint8)
    write_png(args.out, rgba)
    print("wrote", args.out, rgba.shape[1], "x", rgba.shape[0],
          "alpha mean %.3f max %.3f" % (alpha.mean(), alpha.max()))

    old = read_png_rgba(args.old_atlas)
    index = int(round(p * (64 - 1)))
    row, col = index // 8, index % 8
    tile = old[row * 128:(row + 1) * 128, col * 128:(col + 1) * 128]
    old_big = resize_bilinear(tile, args.size) / 255.0

    bg = np.array([0.065, 0.072, 0.085], dtype=np.float32)
    old_comp = composite(old_big, bg)
    new_comp = composite(rgba.astype(np.float32) / 255.0, bg)

    view_rgba = np.empty((args.size, args.size, 4), dtype=np.uint8)
    view_rgba[..., :3] = np.clip(new_comp * 255.0 + 0.5, 0, 255).astype(np.uint8)
    view_rgba[..., 3] = 255
    write_png(args.view, view_rgba)
    print("wrote", args.view, args.size, "x", args.size)

    margin = 12
    header = 24
    gap = 8
    height = header + args.size + margin
    width = margin + args.size + gap + args.size + margin
    canvas = np.empty((height, width, 3), dtype=np.uint8)
    canvas[...] = np.array([17, 19, 23], dtype=np.uint8)

    y0 = header
    x0 = margin
    canvas[y0:y0 + args.size, x0:x0 + args.size] = np.clip(old_comp * 255.0 + 0.5, 0, 255).astype(np.uint8)
    x1 = margin + args.size + gap
    canvas[y0:y0 + args.size, x1:x1 + args.size] = np.clip(new_comp * 255.0 + 0.5, 0, 255).astype(np.uint8)
    canvas[y0:y0 + args.size, x0 + args.size:x0 + args.size + gap] = np.array([55, 60, 70], dtype=np.uint8)

    label = np.array([205, 208, 214], dtype=np.uint8)
    draw_text(canvas, margin, 4, "OLD 128", label, 2)
    draw_text(canvas, x1, 4, "NEW %d" % args.size, label, 2)

    out_rgba = np.empty((height, width, 4), dtype=np.uint8)
    out_rgba[..., :3] = canvas
    out_rgba[..., 3] = 255
    write_png(args.compare, out_rgba)
    print("wrote", args.compare, width, "x", height)


if __name__ == "__main__":
    main()
