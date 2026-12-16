#pragma once
// Interface for anything a ray can hit.

#include "aabb.h"
#include "interval.h"
#include "ray.h"

namespace rt {

class material;

struct hit_record {
    point3 p;                       // hit point
    vec3 normal;                    // unit normal, always facing against the ray
    const material* mat = nullptr;  // surface material (owned by the object)
    double t = 0.0;                 // ray parameter at the hit
    bool front_face = false;        // true if the ray hit the outside of the surface

    // outward_normal must be unit length.
    void set_face_normal(const ray& r, const vec3& outward_normal) {
        front_face = dot(r.direction(), outward_normal) < 0.0;
        normal = front_face ? outward_normal : -outward_normal;
    }
};

class hittable {
public:
    virtual ~hittable() = default;

    // Finds the closest hit with t strictly inside ray_t.
    virtual bool hit(const ray& r, interval ray_t, hit_record& rec) const = 0;

    // Writes the bounding box; returns false for unbounded objects (e.g. infinite planes).
    virtual bool bounding_box(aabb& out) const = 0;
};

} // namespace rt
