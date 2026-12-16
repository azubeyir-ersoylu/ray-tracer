#pragma once
// Axis-aligned bounding box, used by the BVH to skip whole groups of objects.

#include <utility>

#include "interval.h"
#include "ray.h"

namespace rt {

class aabb {
public:
    interval x, y, z; // empty by default

    aabb() = default;
    aabb(const interval& x_, const interval& y_, const interval& z_) : x(x_), y(y_), z(z_) {}

    // Box spanning two corner points (in any order).
    aabb(const point3& a, const point3& b)
        : x(std::fmin(a[0], b[0]), std::fmax(a[0], b[0])),
          y(std::fmin(a[1], b[1]), std::fmax(a[1], b[1])),
          z(std::fmin(a[2], b[2]), std::fmax(a[2], b[2])) {}

    // Box enclosing two boxes.
    aabb(const aabb& a, const aabb& b) : x(a.x, b.x), y(a.y, b.y), z(a.z, b.z) {}

    const interval& axis_interval(int n) const {
        if (n == 1) return y;
        if (n == 2) return z;
        return x;
    }

    // Slab test: the ray hits the box if its t-ranges inside all three slabs overlap.
    bool hit(const ray& r, interval ray_t) const {
        const point3& orig = r.origin();
        const vec3& dir = r.direction();
        for (int axis = 0; axis < 3; ++axis) {
            const interval& ax = axis_interval(axis);
            const double inv_d = 1.0 / dir[axis];
            double t0 = (ax.min - orig[axis]) * inv_d;
            double t1 = (ax.max - orig[axis]) * inv_d;
            if (t0 > t1) std::swap(t0, t1);
            if (t0 > ray_t.min) ray_t.min = t0;
            if (t1 < ray_t.max) ray_t.max = t1;
            if (ray_t.max <= ray_t.min) return false;
        }
        return true;
    }

    int longest_axis() const {
        if (x.size() > y.size()) return x.size() > z.size() ? 0 : 2;
        return y.size() > z.size() ? 1 : 2;
    }
};

} // namespace rt
