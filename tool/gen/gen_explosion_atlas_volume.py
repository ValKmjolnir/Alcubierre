"""Bake the flow-mode volume frames into an 8x8 fireball atlas.

The atlas is the real asset consumed by ``fireball.fs``.  Individual frames are
kept under ``tool/out/`` so the bake can be resumed after an interruption.
"""

import argparse
import sys
import time
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gen_explosion_volume import (  # noqa: E402
    build_volume,
    read_png_rgba,
    render,
    write_png,
)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--frames", type=int, default=64)
    parser.add_argument("--tiles", type=int, default=8)
    parser.add_argument("--size", type=int, default=256)
    parser.add_argument("--grid", type=int, default=160)
    parser.add_argument("--steps", type=int, default=256)
    parser.add_argument("--out", default="assets/vfx/explosion_fire_volume_256.png")
    parser.add_argument("--frames-dir", default="tool/out/explosion_volume/frames_256")
    parser.add_argument("--resume", action="store_true")
    parser.add_argument("--start", type=int, default=0)
    parser.add_argument("--end", type=int, default=None)
    parser.add_argument("--assemble-only", action="store_true")
    args = parser.parse_args()

    if args.frames != args.tiles * args.tiles:
        raise SystemExit("--frames must equal --tiles * --tiles")

    frames_dir = Path(args.frames_dir)
    frames_dir.mkdir(parents=True, exist_ok=True)

    def assemble():
        atlas = np.zeros((args.size * args.tiles, args.size * args.tiles, 4), dtype=np.uint8)
        for i in range(args.frames):
            frame_path = frames_dir / ("frame_%03d.png" % i)
            rgba = read_png_rgba(frame_path)
            row, col = i // args.tiles, i % args.tiles
            atlas[row * args.size:(row + 1) * args.size,
                  col * args.size:(col + 1) * args.size] = rgba
        write_png(args.out, atlas)
        print("wrote", args.out, atlas.shape[1], "x", atlas.shape[0], flush=True)

    if args.assemble_only:
        assemble()
        return

    end = args.frames if args.end is None else args.end
    for i in range(args.start, end):
        p = i / float(args.frames - 1)
        frame_path = frames_dir / ("frame_%03d.png" % i)
        started = time.time()
        if args.resume and frame_path.exists():
            rgba = read_png_rgba(frame_path)
        else:
            sigma, emission = build_volume(p, args.grid, flow=True)
            rgb, alpha = render(sigma, emission, args.size, steps=args.steps)
            rgba = np.empty((args.size, args.size, 4), dtype=np.uint8)
            rgba[..., :3] = np.clip(rgb * 255.0 + 0.5, 0, 255).astype(np.uint8)
            rgba[..., 3] = np.clip(alpha * 255.0 + 0.5, 0, 255).astype(np.uint8)
            write_png(frame_path, rgba)
        print("frame %2d/%d  p=%.3f  %.1fs" % (i + 1, args.frames, p, time.time() - started),
              flush=True)

    if args.start == 0 and end == args.frames:
        assemble()


if __name__ == "__main__":
    main()
