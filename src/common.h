#pragma once
// Shared constants and a small, fast, thread-local random number generator.

#include <atomic>
#include <cstdint>
#include <limits>

namespace rt {

constexpr double infinity = std::numeric_limits<double>::infinity();
constexpr double pi = 3.1415926535897932385;

inline double degrees_to_radians(double degrees) { return degrees * pi / 180.0; }

// SplitMix64: tiny, fast and statistically solid enough for Monte Carlo sampling.
class Rng {
public:
    explicit Rng(std::uint64_t seed = 0x9E3779B97F4A7C15ull) : state_(seed) {}

    std::uint64_t next() {
        std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }

    // Uniform double in [0, 1).
    double next_double() { return static_cast<double>(next() >> 11) * 0x1.0p-53; }

private:
    std::uint64_t state_;
};

// Every thread gets its own generator, so sampling never needs a lock.
inline Rng& thread_rng() {
    static std::atomic<std::uint64_t> seed_counter{1};
    thread_local Rng rng(seed_counter.fetch_add(1) * 0xD1B54A32D192ED03ull);
    return rng;
}

inline void seed_thread_rng(std::uint64_t seed) { thread_rng() = Rng(seed); }

// Uniform double in [0, 1).
inline double random_double() { return thread_rng().next_double(); }

// Uniform double in [min, max).
inline double random_double(double min, double max) { return min + (max - min) * random_double(); }

} // namespace rt
