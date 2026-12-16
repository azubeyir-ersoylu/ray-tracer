# C++ Ray Tracer

A small, dependency-free path tracer written from scratch in C++17. It renders
spheres and a ground plane with matte, metal and glass materials, depth of field,
and multithreaded rendering, and saves the result as PNG.

![Final scene: a field of random spheres around large glass, matte and metal spheres](images/final.png)

![Material comparison: glass with an air bubble, matte blue and polished gold](images/materials.png)

*Both images: 1200 × 675, 500 samples per pixel. Rendered in 29.5 s (final) and
9.0 s (materials) on a 16-thread CPU.*

## Features

- **Geometry:** spheres and infinite planes (used as the ground)
- **Materials:** Lambertian (matte), metal with adjustable fuzz, dielectric (glass)
  with refraction, total internal reflection and Schlick's Fresnel approximation,
  plus a checkerboard floor
- **Camera:** free position and look-at target, field of view, and **defocus blur**
  (depth of field) via a thin-lens model
- **Antialiasing:** many random samples per pixel
- **Gamma correction** (gamma 2) before writing 8-bit color
- **Multithreading:** rows are distributed to `std::thread` workers through a shared
  atomic counter, with a live progress percentage and total render time
- **BVH acceleration:** a bounding volume hierarchy over the spheres makes the
  ~480-sphere scene render in seconds instead of minutes
- **PNG output** through the single-header [stb_image_write](https://github.com/nothings/stb)
- **Unit tests** for the vector math, with no external test framework

## Building

Requires a C++17 compiler. On Windows, MinGW-w64 `g++` (e.g. from MSYS2) works.

One-line build:

```sh
g++ -std=c++17 -O2 -pthread -Isrc -Ithird_party src/main.cpp src/camera.cpp src/scenes.cpp src/stb_image_write_impl.cpp -o raytracer
```

Or with the Makefile (`mingw32-make` on Windows, `make` elsewhere):

```sh
make            # build ./raytracer
make test       # build and run the vec3 tests
make render     # render both scenes into images/
make clean      # remove build outputs
```

## Running

```sh
./raytracer                                   # final scene -> images/final.png
./raytracer --scene materials                 # materials scene -> images/materials.png
./raytracer --scene final --width 1920 --samples 500 --out images/final-hd.png
```

While rendering, the terminal shows progress and the total time:

```
Scene:   final
Size:    1200 x 675
Samples: 100 per pixel, max depth 50
Threads: 16
Rendering: 100%  (675/675 rows)
Done in 5.77 s -> images/final.png
```

### Command-line options

| Option          | Description                                     | Default              |
|-----------------|-------------------------------------------------|----------------------|
| `--scene NAME`  | Scene to render: `final` or `materials`         | `final`              |
| `--width N`     | Image width in pixels (16–7680); height follows the 16:9 aspect ratio | `1200` (final), `800` (materials) |
| `--samples N`   | Samples per pixel (1–100000)                    | `100`                |
| `--out FILE`    | Output PNG path; folders are created if needed  | `images/<scene>.png` |
| `--depth N`     | Maximum bounces per ray (1–1000)                | `50`                 |
| `--threads N`   | Number of worker threads (1–1024)               | all hardware threads |
| `-h`, `--help`  | Show usage                                      |                      |

Both `--width 800` and `--width=800` are accepted. Invalid input (unknown option,
missing value, non-numeric or out-of-range number, unknown scene, non-`.png`
output) prints a clear error and the usage text, and exits with code 1.

## Project structure

```
ray-tracer/
├── src/
│   ├── main.cpp                  command-line parsing, timing, PNG output
│   ├── common.h                  constants and thread-local random numbers
│   ├── vec3.h                    vector math (points, directions, colors)
│   ├── ray.h                     ray P(t) = origin + t·direction
│   ├── interval.h                [min, max] ranges for valid hit distances
│   ├── aabb.h                    axis-aligned bounding boxes
│   ├── hittable.h                interface for ray-intersectable objects
│   ├── hittable_list.h           a list of objects (closest hit wins)
│   ├── sphere.h                  ray-sphere intersection
│   ├── plane.h                   ray-plane intersection
│   ├── bvh.h                     bounding volume hierarchy
│   ├── material.h                lambertian, checker, metal, dielectric
│   ├── camera.h / camera.cpp     thin-lens camera and multithreaded renderer
│   ├── scenes.h / scenes.cpp     the built-in scenes
│   └── stb_image_write_impl.cpp  compiles the stb PNG writer once
├── tests/
│   └── test_vec3.cpp             vector math tests
├── third_party/stb/              stb_image_write.h and its license
├── images/                       rendered images
├── Makefile
└── LICENSE
```

## How it works

For every pixel, the camera shoots many rays through random points inside the
pixel (this is the antialiasing) and averages the colors they bring back. Each ray
is followed through the scene bounce by bounce until it escapes to the sky, gets
absorbed, or hits the bounce limit.

### Ray–sphere intersection

A ray is `P(t) = O + t·D`. A point is on a sphere with center `C` and radius `r`
when `|P − C|² = r²`. Substituting the ray gives a quadratic in `t`:

```
(D·D) t² − 2 D·(C − O) t + (|C − O|² − r²) = 0
```

If the discriminant is negative, the ray misses. Otherwise the smaller positive
root is the nearest hit, and the surface normal is `(P − C) / r`. A plane with
point `P₀` and normal `N` is simpler: `t = N·(P₀ − O) / N·D`. Hits closer than
`t = 0.001` are ignored so a bounced ray does not immediately re-hit the surface
it left ("shadow acne").

### How materials bounce light

- **Matte (Lambertian):** the new direction is the normal plus a random unit
  vector, which gives the cosine-weighted scattering of a rough surface. The
  color is multiplied by the material's albedo at each bounce.
- **Metal:** the ray is mirrored around the normal, `R = V − 2(V·N)N`. A `fuzz`
  value adds a random offset to the reflected direction for brushed metal.
- **Glass (dielectric):** the ray bends according to Snell's law,
  `η₁ sin θ₁ = η₂ sin θ₂`. When no refracted direction exists (total internal
  reflection) it reflects instead, and Schlick's approximation decides how often
  it reflects at grazing angles, as real glass does. The glass sphere in the
  materials scene has an inner sphere with index `1/1.5`, which models a hollow
  air bubble.

The sky is a white-to-blue gradient and is the only light source, so shadows
appear wherever surrounding objects block the sky.

### Camera, depth of field and gamma

The camera builds an orthonormal basis from `lookfrom`, `lookat` and `vup`. For
defocus blur, each ray starts from a random point on a small lens disk and passes
through the focus plane, so only objects at the focus distance are sharp.
Pixel values are linear, so they go through a gamma-2 transform (`√x`) before
being written as 8-bit color.

### Speed

Rows are handed out to worker threads from a shared atomic counter, so threads
that get cheap rows (sky) pick up more work. The spheres sit in a bounding volume
hierarchy, so most rays test only a few bounding boxes instead of all ~480
spheres. The infinite ground plane stays outside the hierarchy.

## References

- Peter Shirley, Trevor David Black, Steve Hollasch, *[Ray Tracing in One Weekend](https://raytracing.github.io/books/RayTracingInOneWeekend.html)*,
  the free book this project's approach is based on. The BVH follows the ideas of
  its sequel, *Ray Tracing: The Next Week*.
- Sean Barrett, [stb_image_write.h](https://github.com/nothings/stb), public domain / MIT.

## License

Released under the [MIT License](LICENSE). `third_party/stb/stb_image_write.h` is
public domain / MIT; see [third_party/stb/LICENSE](third_party/stb/LICENSE).
