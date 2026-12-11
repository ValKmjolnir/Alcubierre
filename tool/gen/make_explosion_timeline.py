"""Compose the A2a explosion timeline from the volumetric stills.

Two outputs:
  * a 3-panel strip of the new 512 px stills at p = 0.15 / 0.45 / 0.75
  * a 2-row x 3-column old-vs-new comparison at the same times
"""

import argparse
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_explosion_volume import (  # noqa: E402
    composite,
    draw_text,
    read_png_rgba,
    resize_bilinear,
    write_png,
)

BG = np.array([0.065, 0.072, 0.085], dtype=np.float32)
CANVAS_BG = np.array([17, 19, 23], dtype=np.uint8)
LINE = np.array([55, 60, 70], dtype=np.uint8)
LABEL = np.array([205, 208, 214], dtype=np.uint8)


def to_u8(img):
    return np.clip(img * 255.0 + 0.5, 0, 255).astype(np.uint8)


def frame_tag(p):
    return ("%.2f" % p).replace(".", "")


def load_new(p, size, out_dir):
    path = out_dir / ("explosion_fire_volume_%d_p%s.png" % (size, frame_tag(p)))
    rgba = read_png_rgba(path).astype(np.float32) / 255.0
    return composite(rgba, BG)


def load_old(p, size, old_atlas, tiles, frames, tile_size):
    atlas = read_png_rgba(old_atlas)
    index = int(round(p * (frames - 1)))
    row, col = index // tiles, index % tiles
    tile = atlas[row * tile_size:(row + 1) * tile_size,
                 col * tile_size:(col + 1) * tile_size]
    big = resize_bilinear(tile, size) / 255.0
    return composite(big, BG)


def canvas(width, height):
    img = np.empty((height, width, 3), dtype=np.uint8)
    img[...] = CANVAS_BG
    return img


def save(path, img):
    rgba = np.empty(img.shape[:2] + (4,), dtype=np.uint8)
    rgba[..., :3] = img
    rgba[..., 3] = 255
    write_png(path, rgba)
    print("wrote", path, img.shape[1], "x", img.shape[0])


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--frames", default="0.15,0.45,0.75")
    parser.add_argument("--size", type=int, default=512)
    parser.add_argument("--out-dir", default="tool/out/explosion_volume")
    parser.add_argument("--new-out", default="tool/out/explosion_volume/explosion_timeline_512.png")
    parser.add_argument("--compare-out", default="tool/out/explosion_volume/explosion_timeline_compare_512.png")
    parser.add_argument("--old-atlas", default="assets/vfx/explosion_fire.png")
    parser.add_argument("--old-tiles", type=int, default=8)
    parser.add_argument("--old-frames", type=int, default=64)
    parser.add_argument("--old-tile-size", type=int, default=128)
    args = parser.parse_args()

    frames = [float(x) for x in args.frames.split(",")]
    size = args.size
    out_dir = Path(args.out_dir)
    margin = 12
    header = 24
    gap = 8
    row_gap = 10

    new_images = [load_new(p, size, out_dir) for p in frames]

    width = margin * 2 + len(frames) * size + (len(frames) - 1) * gap
    height = margin * 2 + header + size
    strip = canvas(width, height)
    for i, (p, img) in enumerate(zip(frames, new_images)):
        x = margin + i * (size + gap)
        y = margin + header
        strip[y:y + size, x:x + size] = to_u8(img)
        draw_text(strip, x + 4, margin + 4, "P %.2f" % p, LABEL, 2)
        if i + 1 < len(frames):
            lx = x + size + gap // 2
            strip[margin + header:margin + header + size, lx:lx + 1] = LINE
    save(args.new_out, strip)

    old_images = [
        load_old(p, size, args.old_atlas, args.old_tiles, args.old_frames,
                 args.old_tile_size)
        for p in frames
    ]

    compare_height = margin * 2 + 2 * (header + size) + row_gap
    compare = canvas(width, compare_height)
    rows = [("OLD", old_images), ("NEW", new_images)]
    for r, (name, images) in enumerate(rows):
        row_y = margin + r * (header + size + row_gap)
        for i, (p, img) in enumerate(zip(frames, images)):
            x = margin + i * (size + gap)
            y = row_y + header
            compare[y:y + size, x:x + size] = to_u8(img)
            draw_text(compare, x + 4, row_y + 4, "%s %.2f" % (name, p), LABEL, 2)
            if i + 1 < len(frames):
                lx = x + size + gap // 2
                compare[row_y + header:row_y + header + size, lx:lx + 1] = LINE
            if r == 0:
                compare[row_y + header + size + row_gap // 2,
                        x:x + size] = LINE
    save(args.compare_out, compare)


if __name__ == "__main__":
    main()
