# Scene file format

A scene file is plain text: a list of records. Each record starts with its
name, followed by numbers separated by whitespace:

```
resolution 640 400
eye        0 1 6
screen     -1 0.25 4   2 0 0   0 1.25 0
ambient    0.2
light      5 5 5  0.8

sphere     0 0.5 0  0.5
0.9 0.2 0.2  0.9 0.2 0.2  0.5 50
```

Records may come in any order. A scene needs one `resolution`, one `eye` and
one `screen`; `ambient` and `gamma` are optional and may appear at most once.
Add as many lights and shapes as you like.

Line breaks don't matter, so a record can be written on one line or spread
over several. The exception is optional values at the end of a record (a
light's radius, and a material's last three values): they are read only if
they are on the same line as the value before them. Record names are
lowercase.

A `#` starts a comment that runs to the end of the line.

## Records

| Record | Values |
| --- | --- |
| [`resolution`](#resolution) | Image size in pixels |
| [`eye`](#eye-and-screen) | Where the camera is |
| [`screen`](#eye-and-screen) | The rectangle the camera looks through |
| [`ambient`](#ambient) | Ambient light intensity |
| [`gamma`](#gamma) | Gamma encoding of the finished image |
| [`light`](#light) | A light: position, intensity and an optional radius |
| [`sphere`](#sphere) | Center, radius, material |
| [`triangle`](#triangle) | Three corners, material |
| [`ellipsoid`](#ellipsoid) | Center, radii, rotation, material |
| [`plane`](#plane) | A point and a normal, material |
| [`torus`](#torus) | Center, axis, two radii, material |
| [`cylinder`](#cylinder) | Two end centers, radius, material |
| [`cone`](#cone) | Base center, apex, radius, material |
| [`box`](#box) | Center, size, rotation, material |
| [`disk`](#disk) | Center, normal, radius, material |
| [`rectangle`](#rectangle) | Center, width and depth, rotation, material |
| [`capsule`](#capsule) | Two end centers, radius, material |

### resolution

```
resolution w h      image width and height in pixels
```

The `-r` option overrides it. The resolution and the screen are independent,
so keep `w / h` equal to the screen's width / height, or the picture comes out
stretched.

### eye and screen

```
eye     ex ey ez                          viewpoint
screen  lx ly lz   hx hy hz   vx vy vz    lower-left corner, horizontal edge, vertical edge
```

The eye looks through the screen rectangle, whose corners are `l`, `l+h`,
`l+v` and `l+h+v`. The size of the screen and its distance from the eye set the
field of view. [how-it-works.md §3](how-it-works.md#3-from-pixel-to-ray-the-camera)
has a diagram.

### ambient

```
ambient Ia          intensity of the light that reaches everywhere
```

Each material's ambient color is lit by this intensity. Without an `ambient`
record it is 0, and surfaces that no light reaches are black.

### gamma

```
gamma g             usually 2.2
```

The renderer adds up light the way light adds up, so the values it computes
are proportional to the amount of light. Screens show a value `v` as about
`v^2.2` of their brightest light, which makes dim values much dimmer than
they should be. With a `gamma` record, each value is raised to the power
`1/g` as the image is finished, and the screen then shows the light that
was computed: shading fades into shadow as it does in a photograph.

Without a `gamma` record, values are written as they are computed. That
suits scenes whose colors were picked by eye on screen. With `gamma 2.2`,
colors are amounts of light, so a color picked on screen should be raised
to the power 2.2 first: a gray that looks like 0.5 is `0.5^2.2 = 0.22`.
Ambient light needs to be lower too: gamma encoding brightens dim values the
most. [18_gamma.txt](../input/tutorial/18_gamma.txt) shows the difference.
The debugging render modes (`normals`, `depth`) are not encoded.

### light

```
light x y z I [r]   position, intensity and an optional radius
```

A light shining equally in all directions, with no falloff over distance.
Each light adds its own diffuse and specular light, and casts its own
shadows.

Without a radius (or with 0) the light is a single point, and its shadows
have sharp edges. With a radius it is a ball of light: points near the edge
of a shadow see part of it, which softens the edge. Each point sends several
shadow rays to such a light (16 by default; the `-s` option sets how many)
and averages them. The radius must be on the same line as the intensity.

### sphere

```
sphere
cx cy cz r          center and radius
<material>
```

### triangle

```
triangle
x1 y1 z1            three corners
x2 y2 z2
x3 y3 z3
<material>
```

Triangles are two-sided: the order of the corners does not matter.

### ellipsoid

```
ellipsoid
cx cy cz            center
a b c               radii along the ellipsoid's own x, y and z (its semi-axes)
rx ry rz            rotation in degrees (see Rotations)
<material>
```

A sphere stretched by `a`, `b` and `c` along its own axes, then turned. With
a rotation of `0 0 0` its axes are the world's: `0.5 1 0.5` is an egg
standing on end. Equal radii make a sphere.

### plane

```
plane
px py pz            any point on the plane
nx ny nz            normal (any length but zero)
<material>
```

The plane is infinite. It is useful as a floor or a wall.

### torus

```
torus
cx cy cz            center
ax ay az            axis (any length but zero)
R r                 major radius (of the ring), minor radius (of the tube)
<material>
```

A doughnut: every point at distance `r` from a circle of radius `R` around the
center. The circle lies in the plane perpendicular to the axis, so an axis of
`0 1 0` lays the torus flat on a floor. `r` must be smaller than `R`, so the
torus has a hole.

### cylinder

```
cylinder
bx by bz            center of one end
tx ty tz            center of the other end
r                   radius
<material>
```

A solid cylinder, closed at both ends, at any angle.

### cone

```
cone
bx by bz            center of the base
ax ay az            apex (the tip)
r                   radius of the base
<material>
```

A solid cone with a closed base, at any angle.

### box

```
box
cx cy cz            center
w h d               size along the box's own x, y and z
rx ry rz            rotation in degrees (see Rotations)
<material>
```

A solid box. With a rotation of `0 0 0` its edges run along the world's axes:
the box from `(0, 0, 0)` to `(2, 1, 4)` is `box 1 0.5 2  2 1 4  0 0 0`.

### disk

```
disk
cx cy cz            center
nx ny nz            normal: the direction the disk faces (any length but zero)
r                   radius
<material>
```

A flat, round disk, like a coin or a table top. Like a triangle, it has two
sides and no inside.

### rectangle

```
rectangle
cx cy cz            center
w d                 width along its own x, depth along its own z
rx ry rz            rotation in degrees (see Rotations)
<material>
```

A flat rectangle. With a rotation of `0 0 0` it lies flat, facing up, like a
floor tile. Turned 90 degrees about x, `rectangle 0 1 -3  2 2  90 0 0`, it
stands up as a wall facing the camera (+z). It has two sides and no inside.

### capsule

```
capsule
ax ay az            center of one end
bx by bz            center of the other end
r                   radius
<material>
```

A pill shape: every point within `r` of the line from `a` to `b`, which is a
cylinder with a half ball on each end. Capsules that share an end join
smoothly, which makes them good for arms, legs and pipes.

### Rotations

Ellipsoids, boxes and rectangles take three angles in degrees, `rx ry rz`.
The shape is turned by `rx` about the x axis, then by `ry` about the y axis,
then by `rz` about the z axis. The turns are about the world's axes and
through the shape's center, in that order; the order matters. A positive
angle turns the way the fingers of your right hand curl when your thumb
points along the axis: `0 30 0` turns a shape counterclockwise as seen from
above. To turn about one axis only, leave the other two angles at 0.

For example, `box 0 0.4243 0  0.6 0.6 0.6  45 30 0` tips a cube 45 degrees
about x, which stands it on one edge, and then turns it 30 degrees about the
vertical. Turning about y first would give a different result.

## Materials

```
kdr kdg kdb   kar kag kab   ks n   [reflectivity [transparency index]]
```

| Values | Meaning |
| --- | --- |
| `kdr kdg kdb` | Diffuse color (red, green, blue), used for the matte, angle-dependent lighting |
| `kar kag kab` | Ambient color, lit by the ambient intensity `Ia` |
| `ks` | Specular coefficient: brightness of the white highlight |
| `n` | Specular exponent: higher values give smaller, sharper highlights |
| `reflectivity` | **Optional.** 0 is matte, 1 is a perfect mirror |
| `transparency` | **Optional, with `index`.** 0 is opaque, 1 is completely clear |
| `index` | The refractive index: how strongly the material bends light. Air is 1, water 1.33, glass 1.5, diamond 2.4 |

The optional values are read only if they are on the **same line** as `n`,
so a number on the next line is never mistaken for one. A transparent
material needs a reflectivity before its transparency (0 for plain glass),
and an index after it:

```
1 1 1  0 0 0  0.8 300  0 1 1.5        # clear glass
```

Lighting is `ka·Ia + Σ (kd·I·(N·L) + ks·I·(N·H)ⁿ)`, summed over the lights,
then mixed with the reflected color according to the reflectivity. Keep the
total at or below 1; brighter results are clamped.

A transparent material mixes in, according to its transparency, what the
glass shows: some reflected light and some light from behind, bent as it
passes through. How much is reflected depends on the angle (the Fresnel
effect): about 4% for glass seen head on, nearly all of it at a grazing
angle. Light that goes into the glass takes on its diffuse color, so
`kd = 1 1 1` is clear and `0.5 0.9 0.6` is green glass. The specular
highlight stays at full strength.

Solid shapes (spheres, ellipsoids, boxes, cylinders, cones, tori and
capsules) bend light as it goes in and out. Flat shapes (planes, triangles,
disks and rectangles) are thin sheets, like a window pane: light goes
straight through them, and only the reflections and tint show. Transparent
objects cast lighter shadows. They don't focus light into the bright spots
that real glass makes.

## Example

```
# A torus and a mirror ball on a floor, lit from the upper right.
resolution 400 300
eye        0 1 6
screen     -1.0 0.25 4   2 0 0   0 1.5 0
ambient    0.2
light      5 5 5  0.8

plane   0 0 0  0 1 0
0.6 0.6 0.6  0.6 0.6 0.6  0 1
torus   -0.7 0.2 0  0 1 0  0.5 0.2
0.9 0.2 0.2  0.9 0.2 0.2  0.5 50
sphere  0.6 0.5 0  0.5
0.1 0.1 0.1  0.1 0.1 0.1  0.8 200  0.9    # a mirror
```

## Errors

Malformed files are rejected with the file name, line number and the problem:

```
scene.txt:12: expected sphere radius (a number), found 'abc'
scene.txt:8: record names are lowercase: write 'plane', not 'Plane'
scene.txt:10: unknown record 'donut' (expected one of: resolution, eye, screen, ambient, gamma, light, sphere, triangle, ellipsoid, plane, torus, cylinder, cone, box, disk, rectangle, capsule)
scene.txt:10: torus minor radius (0.700000) must be smaller than its major radius (0.500000)
scene.txt:12: expected a record name, found the number '0.3'; does the record before it have too many values?
scene.txt: missing 'eye' (where the camera is)
```
