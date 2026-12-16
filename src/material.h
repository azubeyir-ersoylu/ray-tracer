#pragma once
// Materials decide what happens when a ray hits a surface: whether it bounces,
// in which direction, and how much each color channel is attenuated.

#include <cmath>

#include "hittable.h"

namespace rt {

class material {
public:
    virtual ~material() = default;

    // Returns false if the ray is absorbed.
    virtual bool scatter(const ray& r_in, const hit_record& rec, color& attenuation,
                         ray& scattered) const = 0;
};

// Ideal diffuse (matte) surface: scatters with a cosine-weighted distribution
// by aiming at a random point on a unit sphere touching the hit point.
class lambertian : public material {
public:
    explicit lambertian(const color& albedo) : albedo_(albedo) {}

    bool scatter(const ray&, const hit_record& rec, color& attenuation,
                 ray& scattered) const override {
        vec3 direction = rec.normal + random_unit_vector();
        if (direction.near_zero()) direction = rec.normal; // avoid a degenerate direction
        scattered = ray(rec.p, direction);
        attenuation = albedo_;
        return true;
    }

private:
    color albedo_;
};

// Diffuse surface with a checkerboard pattern on the XZ plane (handy for floors).
class checker_lambertian : public material {
public:
    checker_lambertian(double scale, const color& even, const color& odd)
        : inv_scale_(1.0 / scale), even_(even), odd_(odd) {}

    bool scatter(const ray&, const hit_record& rec, color& attenuation,
                 ray& scattered) const override {
        const auto xi = static_cast<long long>(std::floor(inv_scale_ * rec.p.x()));
        const auto zi = static_cast<long long>(std::floor(inv_scale_ * rec.p.z()));
        vec3 direction = rec.normal + random_unit_vector();
        if (direction.near_zero()) direction = rec.normal;
        scattered = ray(rec.p, direction);
        attenuation = ((xi + zi) % 2 == 0) ? even_ : odd_;
        return true;
    }

private:
    double inv_scale_;
    color even_, odd_;
};

// Mirror-like surface. fuzz > 0 perturbs the reflected ray for a brushed look.
class metal : public material {
public:
    metal(const color& albedo, double fuzz) : albedo_(albedo), fuzz_(fuzz < 1.0 ? fuzz : 1.0) {}

    bool scatter(const ray& r_in, const hit_record& rec, color& attenuation,
                 ray& scattered) const override {
        vec3 reflected = reflect(r_in.direction(), rec.normal);
        reflected = unit_vector(reflected) + fuzz_ * random_unit_vector();
        scattered = ray(rec.p, reflected);
        attenuation = albedo_;
        return dot(scattered.direction(), rec.normal) > 0.0; // fuzz pushed it under: absorb
    }

private:
    color albedo_;
    double fuzz_;
};

// Clear refractive material such as glass or water.
class dielectric : public material {
public:
    // refraction_index: relative to the surrounding medium (glass in air ~ 1.5).
    explicit dielectric(double refraction_index) : refraction_index_(refraction_index) {}

    bool scatter(const ray& r_in, const hit_record& rec, color& attenuation,
                 ray& scattered) const override {
        attenuation = color(1.0, 1.0, 1.0); // glass absorbs nothing
        const double ri = rec.front_face ? (1.0 / refraction_index_) : refraction_index_;

        const vec3 unit_direction = unit_vector(r_in.direction());
        const double cos_theta = std::fmin(dot(-unit_direction, rec.normal), 1.0);
        const double sin_theta = std::sqrt(1.0 - cos_theta * cos_theta);

        // Snell's law has no solution beyond the critical angle: total internal reflection.
        const bool cannot_refract = ri * sin_theta > 1.0;
        vec3 direction;
        if (cannot_refract || reflectance(cos_theta, ri) > random_double()) {
            direction = reflect(unit_direction, rec.normal);
        } else {
            direction = refract(unit_direction, rec.normal, ri);
        }

        scattered = ray(rec.p, direction);
        return true;
    }

    // Schlick's approximation of the Fresnel reflectance.
    static double reflectance(double cosine, double ri) {
        double r0 = (1.0 - ri) / (1.0 + ri);
        r0 = r0 * r0;
        return r0 + (1.0 - r0) * std::pow(1.0 - cosine, 5.0);
    }

private:
    double refraction_index_;
};

} // namespace rt
