#pragma once
// A closed real interval [min, max]. The default interval is empty.

#include <cmath>

#include "common.h"

namespace rt {

class interval {
public:
    double min, max;

    constexpr interval() : min(+infinity), max(-infinity) {}
    constexpr interval(double min_, double max_) : min(min_), max(max_) {}

    // Smallest interval enclosing both a and b.
    interval(const interval& a, const interval& b)
        : min(std::fmin(a.min, b.min)), max(std::fmax(a.max, b.max)) {}

    constexpr double size() const { return max - min; }
    constexpr bool contains(double x) const { return min <= x && x <= max; }
    constexpr bool surrounds(double x) const { return min < x && x < max; }

    constexpr double clamp(double x) const {
        if (x < min) return min;
        if (x > max) return max;
        return x;
    }
};

} // namespace rt
