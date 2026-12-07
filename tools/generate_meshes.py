#!/usr/bin/env python3
"""Generate scenes built entirely from triangles (triangle meshes).

    python3 tools/generate_meshes.py island > input/gallery/island.txt
    python3 tools/generate_meshes.py knot > input/gallery/knot.txt
    python3 tools/generate_meshes.py teapot > input/gallery/teapot.txt

Most 3D models are triangle meshes: a surface approximated by many small flat
triangles. This script builds two of them the usual ways:

  island  A height field. A grid of points is lifted to a height given by a
          noise function, and each grid square is split into two triangles.
  knot    A swept tube. A circle is carried along a curve (a trefoil knot),
          and neighboring circles are joined by strips of triangles.
  teapot  Curved patches. The Utah teapot is 32 Bezier patches; each is
          evaluated on a grid of points, and the grid split into triangles.

The scene format has no shared vertices, so each triangle lists its three
corners and its own material. Output is deterministic.
"""

import argparse
import colorsys
import math
import random


# ---------------------------------------------------------------- vectors

def add(a, b): return tuple(x + y for x, y in zip(a, b))
def sub(a, b): return tuple(x - y for x, y in zip(a, b))
def mul(a, s): return tuple(x * s for x in a)
def dot(a, b): return sum(x * y for x, y in zip(a, b))
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def norm(a): return mul(a, 1 / math.sqrt(dot(a, a)))


def num(x):
    text = f"{x:.4f}".rstrip("0").rstrip(".")
    return "0" if text in ("", "-0") else text


def v3(v): return " ".join(num(c) for c in v)


# ------------------------------------------------------------------ scene

class Scene:
    """Collects records and prints them in the scene format."""

    def __init__(self, size, eye, target, fov, ambient):
        self.lines = []
        width, height = size
        # A look-at camera: the screen sits 1 unit in front of the eye, and
        # its height sets the vertical field of view.
        forward = norm(sub(target, eye))
        right = norm(cross(forward, (0, 1, 0)))
        up = cross(right, forward)
        half_h = math.tan(math.radians(fov) / 2)
        half_w = half_h * width / height
        lower_left = sub(sub(add(eye, forward), mul(right, half_w)), mul(up, half_h))
        self.add(f"resolution {width} {height}")
        self.add(f"eye        {v3(eye)}")
        self.add(f"screen     {v3(lower_left)}   {v3(mul(right, 2 * half_w))}   {v3(mul(up, 2 * half_h))}")
        self.add(f"ambient    {num(ambient)}")
        self.triangles = 0

    def add(self, text): self.lines.append(text)
    def comment(self, text): self.lines += ["", *("# " + line for line in text.split("\n"))]
    def light(self, p, intensity, radius=0):
        if radius: self.add(f"light      {v3(p)}  {num(intensity)}  {num(radius)}    # radius {num(radius)}: soft shadows")
        else: self.add(f"light      {v3(p)}  {num(intensity)}")
    def plane(self, p, n, m): self.add(f"plane      {v3(p)}  {v3(n)}\n{m}")

    def triangle(self, a, b, c, m):
        self.add(f"triangle   {v3(a)}  {v3(b)}  {v3(c)}\n{m}")
        self.triangles += 1

    def print(self, header):
        print("\n".join("# " + line if line else "#" for line in header.strip().split("\n")))
        print()
        print("\n".join(self.lines))


def material(color, ks=0.0, n=1, reflectivity=None, ambient=None):
    """diffuse color, ambient color, specular, shininess, [reflectivity]"""
    text = f"{v3(color)}  {v3(ambient or color)}  {num(ks)} {num(n)}"
    return text + (f"  {num(reflectivity)}" if reflectivity else "")


def glow(color, ambient_light):
    """A material lit only by ambient light: one even color, for a sky."""
    return material((0, 0, 0), ambient=mul(color, 1 / ambient_light))


# ----------------------------------------------------------------- island

def value_noise(seed, octaves=5):
    """Smooth random function of (x, z): random values on a lattice, blended
    with a smooth curve, summed over several scales (octaves)."""
    rng = random.Random(seed)
    lattice = {}

    def at(i, j, octave):
        key = (i, j, octave)
        if key not in lattice: lattice[key] = rng.uniform(-1, 1)
        return lattice[key]

    def smooth(t): return t * t * (3 - 2 * t)

    def noise(x, z):
        total, amplitude, frequency = 0.0, 1.0, 1.0
        for octave in range(octaves):
            fx, fz = x * frequency, z * frequency
            i, j = math.floor(fx), math.floor(fz)
            u, v = smooth(fx - i), smooth(fz - j)
            top = at(i, j, octave) * (1 - u) + at(i + 1, j, octave) * u
            bottom = at(i, j + 1, octave) * (1 - u) + at(i + 1, j + 1, octave) * u
            total += amplitude * (top * (1 - v) + bottom * v)
            amplitude *= 0.5
            frequency *= 2
        return total

    return noise


def island(args):
    s = Scene((1920, 1080), (0, 4.2, 10.5), (0, 0.4, -1.5), 40, 0.25)
    s.light((-20, 25, 15), 0.8)

    s.comment("The sea: a flat, slightly reflective plane at height 0.")
    s.plane((0, 0, 0), (0, 1, 0), material((0.15, 0.35, 0.55), 0.4, 60, 0.35))
    s.comment("The sky: a far wall lit only by ambient light.")
    s.plane((0, 0, -60), (0, 0, 1), glow((0.6, 0.78, 0.95), 0.25))

    # Heights on an (n+1) x (n+1) grid of points. The noise makes hills; the
    # falloff pulls the edges below the sea so the land forms an island.
    n, size = args.grid, 12.0
    noise = value_noise(args.seed)
    rng = random.Random(args.seed)

    def height(x, z):
        r = math.hypot(x, z * 1.3) / (size / 2)
        falloff = max(0.0, 1 - r * r)  # 1 in the middle, 0 from the coast outward
        return 2.6 * (0.6 + 0.8 * noise(x * 0.25 + 3.1, z * 0.25 + 7.7)) * falloff - 0.35

    points = [[(x, height(x, z), z)
               for x in (-size / 2 + size * i / n for i in range(n + 1))]
              for z in (-size / 2 + size * j / n for j in range(n + 1))]

    def land(a, b, c):
        """Color by height and steepness, like a map."""
        y = (a[1] + b[1] + c[1]) / 3
        up = abs(norm(cross(sub(b, a), sub(c, a)))[1])  # 1 = flat, 0 = a cliff
        shade = rng.uniform(0.92, 1.08)  # a little variety between facets
        if y < 0.18: color = (0.86, 0.78, 0.55)                       # beach
        elif y > 1.45 and up > 0.6: color = (0.95, 0.95, 0.97)        # snow
        elif up < 0.72: color = (0.5, 0.46, 0.42)                     # rock
        else: color = (0.3 + 0.1 * y / 2, 0.58, 0.25)                 # grass
        return material(mul(color, shade), 0.05, 10)

    s.comment(f"The land: a {n} x {n} grid, two triangles per square. Squares that\n"
              "lie entirely under the sea are left out.")
    for j in range(n):
        for i in range(n):
            a, b = points[j][i], points[j][i + 1]
            c, d = points[j + 1][i], points[j + 1][i + 1]
            if max(p[1] for p in (a, b, c, d)) < 0: continue
            # Split each square along alternating diagonals, which looks
            # less regular than always using the same one.
            if (i + j) % 2 == 0:
                s.triangle(a, b, d, land(a, b, d)); s.triangle(a, d, c, land(a, d, c))
            else:
                s.triangle(a, b, c, land(a, b, c)); s.triangle(b, d, c, land(b, d, c))

    s.comment("Pine trees: each is a three-sided pyramid of triangles.")
    tree = material((0.12, 0.38, 0.18), 0.05, 10)
    planted = 0
    while planted < 40:
        x, z = rng.uniform(-size / 2, size / 2), rng.uniform(-size / 2, size / 2)
        y = height(x, z)
        if not 0.35 < y < 1.3: continue  # above the beach, below the snow
        tall, r = rng.uniform(0.45, 0.7), rng.uniform(0.14, 0.2)
        apex = (x, y + tall, z)
        turn = rng.uniform(0, 2 * math.pi)
        base = [(x + r * math.cos(turn + k * 2 * math.pi / 3), y - 0.05, z + r * math.sin(turn + k * 2 * math.pi / 3))
                for k in range(3)]
        for k in range(3):
            s.triangle(base[k], base[(k + 1) % 3], apex, tree)
        planted += 1

    s.print(f"""
Low-poly island
A landscape made only of triangles: {s.triangles} of them. The ground is a
height field, a grid of points raised by a noise function and split into
triangles, colored like a map by height and steepness: beach, grass, rock,
snow. The trees are tiny pyramids. Each triangle is flat, so the facets show.
Made by tools/generate_meshes.py island --grid {n} --seed {args.seed}
Try:  build/raytrace input/gallery/island.txt -m normals
      (each facet gets its own color: every triangle has one normal)""")


# ------------------------------------------------------------------- knot

def knot(args):
    s = Scene((1600, 1200), (0, 3.2, 10.5), (0, 2.2, 0), 36, 0.2)
    s.light((-6, 10, 8), 0.75)
    s.light((7, 4, 6), 0.25)

    s.comment("A polished floor.")
    s.plane((0, 0, 0), (0, 1, 0), material((0.55, 0.55, 0.58), 0.2, 40, 0.3))
    s.comment("The sky: a far wall lit only by ambient light.")
    s.plane((0, 0, -40), (0, 0, 1), glow((0.15, 0.17, 0.22), 0.2))

    # The trefoil knot: a closed curve that loops through itself three times.
    scale, center = 0.62, (0, 2.3, 0)

    def curve(t):
        x = math.sin(t) + 2 * math.sin(2 * t)
        y = math.cos(t) - 2 * math.cos(2 * t)
        z = -1.5 * math.sin(3 * t)  # stretched in depth, to keep the strands apart
        return add(center, mul((x, y, z), scale))

    # Around each point of the curve, a ring of `sides` points. The ring lies
    # in the plane perpendicular to the curve, spanned by the normal N (toward
    # the inside of the bend) and the binormal B. This is the Frenet frame.
    segments, sides, radius = args.segments, args.sides, 0.34
    h = 1e-4
    rings = []
    for k in range(segments):
        t = 2 * math.pi * k / segments
        p, before, after = curve(t), curve(t - h), curve(t + h)
        tangent = norm(sub(after, before))
        bend = sub(add(after, before), mul(p, 2))  # second derivative, up to scale
        normal = norm(sub(bend, mul(tangent, dot(bend, tangent))))
        binormal = cross(tangent, normal)
        rings.append([add(p, add(mul(normal, radius * math.cos(a)), mul(binormal, radius * math.sin(a))))
                      for a in (2 * math.pi * q / sides for q in range(sides))])

    s.comment(f"The tube: {segments} rings of {sides} points around the curve. Each pair\n"
              "of neighboring rings is joined by a strip of quads, each split into\n"
              "two triangles. The color runs through the rainbow along the knot.")
    for k in range(segments):
        ring, following = rings[k], rings[(k + 1) % segments]
        color = colorsys.hsv_to_rgb(k / segments, 0.75, 0.9)
        m = material(color, 0.5, 60)
        for q in range(sides):
            a, b = ring[q], ring[(q + 1) % sides]
            c, d = following[q], following[(q + 1) % sides]
            s.triangle(a, b, d, m)
            s.triangle(a, d, c, m)

    s.print(f"""
Trefoil knot
A tube tied in the simplest true knot, made only of triangles: {s.triangles} of
them. A circle is swept along the knot's curve, and each pair of neighboring
circles is stitched together with a strip of triangles. The facets are
visible because every triangle is flat; renderers usually hide them by
blending normals across each triangle (smooth shading).
Made by tools/generate_meshes.py knot --segments {segments} --sides {sides}
Try:  build/raytrace input/gallery/knot.txt -a 3""")


# ----------------------------------------------------------------- teapot

def bezier_patch(control, u, v):
    """A point on a bicubic Bezier patch: a blend of its 4 x 4 control points,
    weighted by the cubic Bernstein polynomials of u and of v."""
    def weights(t): return ((1 - t) ** 3, 3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3)
    wu, wv = weights(u), weights(v)
    point = (0.0, 0.0, 0.0)
    for i in range(4):
        for j in range(4):
            point = add(point, mul(control[i * 4 + j], wu[i] * wv[j]))
    return point


def teapot(args):
    from teapot_data import PATCHES, VERTICES

    s = Scene((1920, 1200), (4.6, 3.6, 7.4), (0.1, 1.0, 0), 27, 0.2)
    s.light((-6, 9, 7), 0.75, radius=0.8)
    s.light((7, 5, 3), 0.3)

    s.comment("A backdrop: a far wall lit only by ambient light.")
    s.plane((0, 0, -30), (0, 0, 1), glow((0.16, 0.18, 0.24), 0.2))
    s.comment("A checkerboard floor of thin, slightly polished boxes, on a plain\nfloor that reaches to the horizon.")
    s.plane((0, -0.1, 0), (0, 1, 0), material((0.3, 0.3, 0.32), 0, 1))
    tiles = (material((0.85, 0.83, 0.78), 0.3, 40, 0.15), material((0.22, 0.26, 0.36), 0.3, 40, 0.15))
    for i in range(-6, 6):
        for k in range(-6, 6):
            s.add(f"box        {v3((i + 0.5, -0.05, k + 0.5))}  1 0.1 1  0 0 0\n{tiles[(i + k) % 2]}")

    # The data has z up; this scene has y up. Turn the teapot so its spout
    # points to the left and a little toward the camera, and make it 0.8
    # times the data's size.
    turn, size = math.radians(-120), 0.8

    def place(p):
        x, y, z = p[0], p[2], -p[1]
        return (size * (x * math.cos(turn) + z * math.sin(turn)), size * y,
                size * (-x * math.sin(turn) + z * math.cos(turn)))

    n = args.segments
    glaze = material((0.78, 0.18, 0.1), 0.6, 90, 0.08)
    s.comment(f"The teapot: 32 Bezier patches, each evaluated on a {n + 1} x {n + 1} grid of\n"
              "points and split into triangles. Where a patch narrows to a single\n"
              "point (the top of the lid, the middle of the bottom), some triangles\n"
              "have no area; they are left out.")
    for patch in PATCHES:
        control = [VERTICES[i] for i in patch]
        grid = [[place(bezier_patch(control, i / n, j / n)) for j in range(n + 1)] for i in range(n + 1)]
        for i in range(n):
            for j in range(n):
                a, b, c, d = grid[i][j], grid[i][j + 1], grid[i + 1][j], grid[i + 1][j + 1]
                for p0, p1, p2 in ((a, b, d), (a, d, c)):
                    twice_area = cross(sub(p1, p0), sub(p2, p0))  # its length is twice the area
                    if dot(twice_area, twice_area) > 1e-16:
                        s.triangle(p0, p1, p2, glaze)

    s.print(f"""
Utah teapot
The most famous model in computer graphics, made by Martin Newell in 1975
and drawn in countless papers since. It is defined by 32 curved Bezier
patches; here each one is cut into a grid of flat triangles, {s.triangles} in
all. Each triangle is flat, so the facets show on the curved body. The
main light is large, so the shadow is soft.
Made by tools/generate_meshes.py teapot --segments {n}
Try:  build/raytrace input/gallery/teapot.txt -m normals""")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub_parsers = parser.add_subparsers(dest="scene", required=True)
    p = sub_parsers.add_parser("island", help="a low-poly island (a height field)")
    p.add_argument("--grid", type=int, default=56, help="grid squares per side (default 56)")
    p.add_argument("--seed", type=int, default=3, help="random seed (default 3)")
    p = sub_parsers.add_parser("knot", help="a trefoil knot (a swept tube)")
    p.add_argument("--segments", type=int, default=160, help="rings along the knot (default 160)")
    p.add_argument("--sides", type=int, default=12, help="points around each ring (default 12)")
    p = sub_parsers.add_parser("teapot", help="the Utah teapot (Bezier patches)")
    p.add_argument("--segments", type=int, default=10, help="grid steps along each patch edge (default 10)")
    args = parser.parse_args()
    {"island": island, "knot": knot, "teapot": teapot}[args.scene](args)


if __name__ == "__main__":
    main()
