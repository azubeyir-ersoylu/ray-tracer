// Small self-contained tests for the vector math (no external test framework).
// Exit code is 0 if every check passes, 1 otherwise.

#include <cmath>
#include <cstdio>

#include "interval.h"
#include "ray.h"
#include "vec3.h"

using namespace rt;

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const char* what, const char* file, int line) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::printf("  FAIL %s:%d  %s\n", file, line, what);
    }
}

bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps; }

bool near(const vec3& a, const vec3& b, double eps = 1e-9) {
    return near(a.x(), b.x(), eps) && near(a.y(), b.y(), eps) && near(a.z(), b.z(), eps);
}

#define CHECK(cond) check((cond), #cond, __FILE__, __LINE__)

void test_construction_and_access() {
    const vec3 zero;
    CHECK(zero.x() == 0.0 && zero.y() == 0.0 && zero.z() == 0.0);
    const vec3 v(1.0, 2.0, 3.0);
    CHECK(v.x() == 1.0 && v.y() == 2.0 && v.z() == 3.0);
    CHECK(v[0] == 1.0 && v[1] == 2.0 && v[2] == 3.0);
    vec3 w = v;
    w[1] = 5.0;
    CHECK(w.y() == 5.0 && v.y() == 2.0);
}

void test_arithmetic() {
    const vec3 a(1.0, 2.0, 3.0);
    const vec3 b(4.0, -5.0, 6.0);
    CHECK(near(a + b, vec3(5.0, -3.0, 9.0)));
    CHECK(near(a - b, vec3(-3.0, 7.0, -3.0)));
    CHECK(near(-a, vec3(-1.0, -2.0, -3.0)));
    CHECK(near(a * b, vec3(4.0, -10.0, 18.0)));
    CHECK(near(2.0 * a, vec3(2.0, 4.0, 6.0)));
    CHECK(near(a * 2.0, vec3(2.0, 4.0, 6.0)));
    CHECK(near(a / 2.0, vec3(0.5, 1.0, 1.5)));

    vec3 c = a;
    c += b;
    CHECK(near(c, vec3(5.0, -3.0, 9.0)));
    c -= b;
    CHECK(near(c, a));
    c *= 3.0;
    CHECK(near(c, vec3(3.0, 6.0, 9.0)));
    c /= 3.0;
    CHECK(near(c, a));
}

void test_dot_cross_length() {
    const vec3 x(1.0, 0.0, 0.0), y(0.0, 1.0, 0.0), z(0.0, 0.0, 1.0);
    CHECK(near(dot(x, y), 0.0));
    CHECK(near(dot(vec3(1.0, 2.0, 3.0), vec3(4.0, -5.0, 6.0)), 12.0));
    CHECK(near(cross(x, y), z));
    CHECK(near(cross(y, z), x));
    CHECK(near(cross(z, x), y));
    CHECK(near(cross(y, x), -z)); // anti-commutative

    const vec3 a(2.0, -3.0, 7.0), b(-1.0, 4.0, 0.5);
    const vec3 n = cross(a, b);
    CHECK(near(dot(n, a), 0.0) && near(dot(n, b), 0.0)); // perpendicular to both

    CHECK(near(vec3(3.0, 4.0, 0.0).length(), 5.0));
    CHECK(near(vec3(1.0, 2.0, 2.0).length_squared(), 9.0));
    CHECK(near(unit_vector(vec3(0.0, 0.0, 7.0)), z));
    CHECK(near(unit_vector(vec3(3.0, -4.0, 12.0)).length(), 1.0));
}

void test_near_zero() {
    CHECK(vec3(0.0, 0.0, 0.0).near_zero());
    CHECK(vec3(1e-9, -1e-9, 0.0).near_zero());
    CHECK(!vec3(1e-3, 0.0, 0.0).near_zero());
}

void test_reflect() {
    const vec3 n(0.0, 1.0, 0.0);
    CHECK(near(reflect(vec3(1.0, -1.0, 0.0), n), vec3(1.0, 1.0, 0.0)));
    CHECK(near(reflect(vec3(0.0, -1.0, 0.0), n), vec3(0.0, 1.0, 0.0))); // straight back
    const vec3 v(0.3, -0.8, 0.5);
    CHECK(near(reflect(v, n).length(), v.length())); // energy-free mirror keeps length
}

void test_refract() {
    const vec3 n(0.0, 1.0, 0.0);

    // Same medium on both sides: direction does not change.
    const vec3 d = unit_vector(vec3(1.0, -2.0, 0.5));
    CHECK(near(refract(d, n, 1.0), d));

    // Head-on rays pass straight through regardless of the index ratio.
    CHECK(near(refract(vec3(0.0, -1.0, 0.0), n, 1.0 / 1.5), vec3(0.0, -1.0, 0.0)));

    // Snell's law: eta1 * sin(theta1) == eta2 * sin(theta2).
    const double eta1 = 1.0, eta2 = 1.5;
    const double theta1 = degrees_to_radians(40.0);
    const vec3 incoming(std::sin(theta1), -std::cos(theta1), 0.0);
    const vec3 out = refract(incoming, n, eta1 / eta2);
    CHECK(near(out.length(), 1.0));
    const double sin_theta2 = std::fabs(out.x());
    CHECK(near(eta1 * std::sin(theta1), eta2 * sin_theta2, 1e-12));
    CHECK(out.y() < 0.0); // continues into the surface
}

void test_random_sampling() {
    seed_thread_rng(12345);
    bool all_unit = true, all_in_disk = true, all_in_range = true;
    double sum = 0.0;
    constexpr int n = 20000;
    for (int i = 0; i < n; ++i) {
        const double r = random_double();
        if (r < 0.0 || r >= 1.0) all_in_range = false;
        sum += r;

        if (!near(random_unit_vector().length(), 1.0, 1e-9)) all_unit = false;

        const vec3 p = random_in_unit_disk();
        if (p.z() != 0.0 || p.length_squared() >= 1.0) all_in_disk = false;
    }
    CHECK(all_in_range);
    CHECK(near(sum / n, 0.5, 0.01)); // mean of U[0,1)
    CHECK(all_unit);
    CHECK(all_in_disk);

    // Same seed must give the same sequence (reproducible scenes).
    seed_thread_rng(7);
    const double first = random_double();
    seed_thread_rng(7);
    CHECK(random_double() == first);
}

void test_ray_and_interval() {
    const ray r(point3(1.0, 2.0, 3.0), vec3(0.0, 0.0, -2.0));
    CHECK(near(r.at(0.0), point3(1.0, 2.0, 3.0)));
    CHECK(near(r.at(1.5), point3(1.0, 2.0, 0.0)));

    const interval i(0.0, 1.0);
    CHECK(i.contains(0.0) && i.contains(1.0) && !i.contains(1.5));
    CHECK(!i.surrounds(0.0) && i.surrounds(0.5));
    CHECK(i.clamp(-3.0) == 0.0 && i.clamp(4.0) == 1.0 && i.clamp(0.25) == 0.25);
    CHECK(interval().size() < 0.0); // default interval is empty
    const interval merged(interval(0.0, 1.0), interval(3.0, 4.0));
    CHECK(merged.min == 0.0 && merged.max == 4.0);
}

} // namespace

int main() {
    struct {
        const char* name;
        void (*fn)();
    } tests[] = {
        {"construction and access", test_construction_and_access},
        {"arithmetic operators", test_arithmetic},
        {"dot, cross, length", test_dot_cross_length},
        {"near_zero", test_near_zero},
        {"reflect", test_reflect},
        {"refract (Snell's law)", test_refract},
        {"random sampling", test_random_sampling},
        {"ray and interval", test_ray_and_interval},
    };

    for (const auto& t : tests) {
        const int before = g_failures;
        t.fn();
        std::printf("[%s] %s\n", g_failures == before ? "PASS" : "FAIL", t.name);
    }

    std::printf("\n%d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
