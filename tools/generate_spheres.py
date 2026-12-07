#!/usr/bin/env python3
"""Generate a large scene of random spheres, for benchmarking the BVH.

    python3 tools/generate_spheres.py --grid 50 > input/bench/many_spheres.txt
    build/raytrace input/bench/many_spheres.txt

Spheres sit on a grid (jittered) on a reflective floor; a few are mirrors.
Output is deterministic for a given --seed.
"""

import argparse
import colorsys
import random


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--grid", type=int, default=50, help="spheres per side (default 50 -> 2500 spheres)")
    parser.add_argument("--seed", type=int, default=1, help="random seed (default 1)")
    parser.add_argument("--size", default="1280x720", help="image resolution (default 1280x720)")
    args = parser.parse_args()

    rng = random.Random(args.seed)
    width, height = (int(v) for v in args.size.lower().split("x"))
    n = args.grid
    spacing = 1.0
    half = n * spacing / 2

    # Camera high above one corner looking across the field. The screen is
    # 1 unit in front of the eye; its edges set the field of view.
    aspect = width / height
    screen_h = 0.9
    screen_w = screen_h * aspect
    eye = (0.0, 6.0, half + 6.0)
    # Screen tilted down ~25 degrees: horizontal stays along x, vertical tilts.
    import math
    tilt = math.radians(25)
    forward = (0.0, -math.sin(tilt), -math.cos(tilt))
    up = (0.0, math.cos(tilt), -math.sin(tilt))
    center = tuple(e + f for e, f in zip(eye, forward))
    lower_left = tuple(c - screen_w / 2 * r - screen_h / 2 * u for c, r, u in zip(center, (1, 0, 0), up))
    horizontal = (screen_w, 0.0, 0.0)
    vertical = tuple(screen_h * u for u in up)

    records = []
    records.append("plane\n0 0 0\n0 1 0\n0.5 0.5 0.5  0.5 0.5 0.5  0.1 10  0.2")
    for i in range(n):
        for j in range(n):
            r = rng.uniform(0.15, 0.4)
            x = -half + (i + 0.5) * spacing + rng.uniform(-0.2, 0.2)
            z = -half + (j + 0.5) * spacing + rng.uniform(-0.2, 0.2)
            red, green, blue = colorsys.hsv_to_rgb(rng.random(), 0.75, 0.85)
            mirror = rng.random() < 0.08
            reflectivity = "  0.8" if mirror else ""
            records.append(
                f"sphere\n{x:.4f} {r:.4f} {z:.4f} {r:.4f}\n"
                f"{red:.3f} {green:.3f} {blue:.3f}  {red:.3f} {green:.3f} {blue:.3f}  0.5 80{reflectivity}"
            )
    records.append(f"light\n{-half} 15 {half} 0.3")

    def fmt(v):
        return " ".join(f"{c:.6g}" for c in v)

    print("# Many spheres")
    print("#")
    print(f"# {n * n} random spheres on a reflective floor, a few of them mirrors.")
    print(f"# Made by tools/generate_spheres.py --grid {n} --seed {args.seed} --size {args.size}")
    print("# For timing the BVH, which lets each ray skip almost all of the spheres.")
    print()
    print(f"resolution {width} {height}")
    print(f"eye        {fmt(eye)}")
    print(f"screen     {fmt(lower_left)}   {fmt(horizontal)}   {fmt(vertical)}")
    print("ambient    0.25")
    print(f"light      {half} 20 {half / 2}  0.6")
    print()
    print("\n".join(records))


if __name__ == "__main__":
    main()
