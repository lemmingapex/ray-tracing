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
one `screen`; `ambient` is optional and may appear at most once. Add as many
lights and shapes as you like.

Line breaks don't matter, except for the optional reflectivity value (see
[Materials](#materials)), so a record can be written on one line or spread
over several. Record names are lowercase.

A `#` starts a comment that runs to the end of the line.

## Records

| Record | Values |
| --- | --- |
| [`resolution`](#resolution) | Image size in pixels |
| [`eye`](#eye-and-screen) | Where the camera is |
| [`screen`](#eye-and-screen) | The rectangle the camera looks through |
| [`ambient`](#ambient) | Ambient light intensity |
| [`light`](#light) | A point light |
| [`sphere`](#sphere) | Center, radius, material |
| [`triangle`](#triangle) | Three corners, material |
| [`ellipsoid`](#ellipsoid) | Center, semi-axes, rotation, material |
| [`plane`](#plane) | A point and a normal, material |
| [`torus`](#torus) | Center, axis, two radii, material |
| [`cylinder`](#cylinder) | Two end centers, radius, material |
| [`cone`](#cone) | Base center, apex, radius, material |
| [`box`](#box) | Two opposite corners, material |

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

### light

```
light x y z I       position and intensity
```

A point light, shining equally in all directions. Each light adds its own
diffuse and specular light, and casts its own shadows.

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
a b c               semi-axes (radii along the ellipsoid's own x, y, z)
theta phi           rotation in degrees
<material>
```

A point `X` is on the surface when `R(X − C)` lies on the axis-aligned
ellipsoid, where `R = RotX(theta) · RotY(phi)`.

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
x1 y1 z1            one corner
x2 y2 z2            the opposite corner
<material>
```

A solid box with its edges along the x, y and z axes. The corners must differ
in every coordinate.

## Materials

```
kdr kdg kdb   kar kag kab   ks n   [reflectivity]
```

| Values | Meaning |
| --- | --- |
| `kdr kdg kdb` | Diffuse color (red, green, blue), used for the matte, angle-dependent lighting |
| `kar kag kab` | Ambient color, lit by the ambient intensity `Ia` |
| `ks` | Specular coefficient: brightness of the white highlight |
| `n` | Specular exponent: higher values give smaller, sharper highlights |
| `reflectivity` | **Optional.** 0 is matte, 1 is a perfect mirror |

The optional reflectivity is read only if it is on the **same line** as `n`,
so a number on the next line is never mistaken for it.

Lighting is `ka·Ia + Σ (kd·I·(N·L) + ks·I·(N·H)ⁿ)`, summed over the lights,
then mixed with the reflected color according to the reflectivity. Keep the
total at or below 1; brighter results are clamped.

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
scene.txt:10: unknown record 'donut' (expected one of: resolution, eye, screen, ambient, light, sphere, triangle, ellipsoid, plane, torus, cylinder, cone, box)
scene.txt:10: torus minor radius (0.700000) must be smaller than its major radius (0.500000)
scene.txt:12: expected a record name, found the number '0.3'; does the record before it have too many values?
scene.txt: missing 'eye' (where the camera is)
```
