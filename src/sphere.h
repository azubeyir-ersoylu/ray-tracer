#pragma once

#include <memory>
#include <utility>

#include "hittable.h"

namespace rt {

class sphere : public hittable {
public:
    sphere(const point3& center, double radius, std::shared_ptr<material> mat)
        : center_(center), radius_(std::fmax(0.0, radius)), mat_(std::move(mat)) {
        const vec3 rvec(radius_, radius_, radius_);
        bbox_ = aabb(center_ - rvec, center_ + rvec);
    }

    // Solves |O + tD - C|^2 = r^2, a quadratic in t. With h = D.(C - O):
    //   a t^2 - 2h t + c = 0  ->  t = (h -+ sqrt(h^2 - a c)) / a
    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        const vec3 oc = center_ - r.origin();
        const double a = r.direction().length_squared();
        const double h = dot(r.direction(), oc);
        const double c = oc.length_squared() - radius_ * radius_;

        const double discriminant = h * h - a * c;
        if (discriminant < 0.0) return false;
        const double sqrtd = std::sqrt(discriminant);

        // Prefer the nearer root; fall back to the farther one (ray starts inside).
        double root = (h - sqrtd) / a;
        if (!ray_t.surrounds(root)) {
            root = (h + sqrtd) / a;
            if (!ray_t.surrounds(root)) return false;
        }

        rec.t = root;
        rec.p = r.at(root);
        rec.set_face_normal(r, (rec.p - center_) / radius_);
        rec.mat = mat_.get();
        return true;
    }

    bool bounding_box(aabb& out) const override {
        out = bbox_;
        return true;
    }

private:
    point3 center_;
    double radius_;
    std::shared_ptr<material> mat_;
    aabb bbox_;
};

} // namespace rt
