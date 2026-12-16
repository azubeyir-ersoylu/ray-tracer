#pragma once
// Infinite plane through a point with a given normal (used as the ground).

#include <memory>
#include <utility>

#include "hittable.h"

namespace rt {

class plane : public hittable {
public:
    plane(const point3& point, const vec3& normal, std::shared_ptr<material> mat)
        : point_(point), normal_(unit_vector(normal)), mat_(std::move(mat)) {}

    // Solves dot(O + tD - P0, N) = 0  ->  t = dot(P0 - O, N) / dot(D, N)
    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        const double denom = dot(normal_, r.direction());
        if (std::fabs(denom) < 1e-12) return false; // ray parallel to the plane

        const double t = dot(point_ - r.origin(), normal_) / denom;
        if (!ray_t.surrounds(t)) return false;

        rec.t = t;
        rec.p = r.at(t);
        rec.set_face_normal(r, normal_);
        rec.mat = mat_.get();
        return true;
    }

    bool bounding_box(aabb&) const override { return false; } // unbounded

private:
    point3 point_;
    vec3 normal_;
    std::shared_ptr<material> mat_;
};

} // namespace rt
