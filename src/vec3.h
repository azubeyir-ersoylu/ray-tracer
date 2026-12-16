#pragma once
// 3D vector used for points, directions and RGB colors.

#include <cmath>
#include <ostream>

#include "common.h"

namespace rt {

class vec3 {
public:
    double e[3];

    constexpr vec3() : e{0.0, 0.0, 0.0} {}
    constexpr vec3(double x, double y, double z) : e{x, y, z} {}

    constexpr double x() const { return e[0]; }
    constexpr double y() const { return e[1]; }
    constexpr double z() const { return e[2]; }

    constexpr vec3 operator-() const { return vec3(-e[0], -e[1], -e[2]); }
    constexpr double operator[](int i) const { return e[i]; }
    double& operator[](int i) { return e[i]; }

    vec3& operator+=(const vec3& v) {
        e[0] += v.e[0];
        e[1] += v.e[1];
        e[2] += v.e[2];
        return *this;
    }

    vec3& operator-=(const vec3& v) { return *this += -v; }

    vec3& operator*=(double t) {
        e[0] *= t;
        e[1] *= t;
        e[2] *= t;
        return *this;
    }

    vec3& operator/=(double t) { return *this *= 1.0 / t; }

    constexpr double length_squared() const { return e[0] * e[0] + e[1] * e[1] + e[2] * e[2]; }
    double length() const { return std::sqrt(length_squared()); }

    // True if the vector is (almost) zero in every dimension.
    bool near_zero() const {
        constexpr double s = 1e-8;
        return std::fabs(e[0]) < s && std::fabs(e[1]) < s && std::fabs(e[2]) < s;
    }

    static vec3 random() { return vec3(random_double(), random_double(), random_double()); }

    static vec3 random(double min, double max) {
        return vec3(random_double(min, max), random_double(min, max), random_double(min, max));
    }
};

using point3 = vec3; // a position in space
using color = vec3;  // linear RGB, each channel nominally in [0, 1]

inline std::ostream& operator<<(std::ostream& out, const vec3& v) {
    return out << '(' << v.e[0] << ", " << v.e[1] << ", " << v.e[2] << ')';
}

constexpr vec3 operator+(const vec3& u, const vec3& v) {
    return vec3(u.e[0] + v.e[0], u.e[1] + v.e[1], u.e[2] + v.e[2]);
}

constexpr vec3 operator-(const vec3& u, const vec3& v) {
    return vec3(u.e[0] - v.e[0], u.e[1] - v.e[1], u.e[2] - v.e[2]);
}

// Component-wise (Hadamard) product, used to tint colors.
constexpr vec3 operator*(const vec3& u, const vec3& v) {
    return vec3(u.e[0] * v.e[0], u.e[1] * v.e[1], u.e[2] * v.e[2]);
}

constexpr vec3 operator*(double t, const vec3& v) { return vec3(t * v.e[0], t * v.e[1], t * v.e[2]); }
constexpr vec3 operator*(const vec3& v, double t) { return t * v; }
constexpr vec3 operator/(const vec3& v, double t) { return (1.0 / t) * v; }

constexpr double dot(const vec3& u, const vec3& v) {
    return u.e[0] * v.e[0] + u.e[1] * v.e[1] + u.e[2] * v.e[2];
}

constexpr vec3 cross(const vec3& u, const vec3& v) {
    return vec3(u.e[1] * v.e[2] - u.e[2] * v.e[1],
                u.e[2] * v.e[0] - u.e[0] * v.e[2],
                u.e[0] * v.e[1] - u.e[1] * v.e[0]);
}

inline vec3 unit_vector(const vec3& v) { return v / v.length(); }

// Uniformly distributed direction on the unit sphere (rejection sampling).
inline vec3 random_unit_vector() {
    while (true) {
        const vec3 p = vec3::random(-1.0, 1.0);
        const double lensq = p.length_squared();
        if (lensq > 1e-160 && lensq <= 1.0) return p / std::sqrt(lensq);
    }
}

// Random point inside the unit disk on the z = 0 plane (used for defocus blur).
inline vec3 random_in_unit_disk() {
    while (true) {
        const vec3 p(random_double(-1.0, 1.0), random_double(-1.0, 1.0), 0.0);
        if (p.length_squared() < 1.0) return p;
    }
}

// Mirror reflection of v around the surface normal n (n must be unit length).
constexpr vec3 reflect(const vec3& v, const vec3& n) { return v - 2.0 * dot(v, n) * n; }

// Snell's law refraction. uv and n must be unit vectors; eta_ratio = eta_in / eta_out.
inline vec3 refract(const vec3& uv, const vec3& n, double eta_ratio) {
    const double cos_theta = std::fmin(dot(-uv, n), 1.0);
    const vec3 r_out_perp = eta_ratio * (uv + cos_theta * n);
    const vec3 r_out_parallel = -std::sqrt(std::fabs(1.0 - r_out_perp.length_squared())) * n;
    return r_out_perp + r_out_parallel;
}

} // namespace rt
