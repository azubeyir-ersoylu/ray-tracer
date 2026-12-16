#include "camera.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>

#include "material.h"

namespace rt {

namespace {

// Gamma 2 transform: display devices expect roughly sqrt of linear intensity.
double linear_to_gamma(double linear) { return linear > 0.0 ? std::sqrt(linear) : 0.0; }

std::uint8_t to_byte(double linear) {
    if (!(linear == linear)) linear = 0.0; // NaN guard
    static const interval intensity(0.0, 0.999);
    return static_cast<std::uint8_t>(256.0 * intensity.clamp(linear_to_gamma(linear)));
}

} // namespace

camera::camera(const camera_settings& settings) : settings_(settings) {
    image_height_ = std::max(1, static_cast<int>(settings_.image_width / settings_.aspect_ratio));
    pixel_samples_scale_ = 1.0 / settings_.samples_per_pixel;
    center_ = settings_.lookfrom;

    // Viewport size at the focus distance.
    const double theta = degrees_to_radians(settings_.vfov);
    const double h = std::tan(theta / 2.0);
    const double viewport_height = 2.0 * h * settings_.focus_dist;
    const double viewport_width =
        viewport_height * (static_cast<double>(settings_.image_width) / image_height_);

    // Orthonormal camera basis: w points backwards, u right, v up.
    w_ = unit_vector(settings_.lookfrom - settings_.lookat);
    u_ = unit_vector(cross(settings_.vup, w_));
    v_ = cross(w_, u_);

    const vec3 viewport_u = viewport_width * u_;   // across the top edge
    const vec3 viewport_v = viewport_height * -v_; // down the left edge
    pixel_delta_u_ = viewport_u / settings_.image_width;
    pixel_delta_v_ = viewport_v / image_height_;

    const point3 viewport_upper_left =
        center_ - settings_.focus_dist * w_ - viewport_u / 2.0 - viewport_v / 2.0;
    pixel00_loc_ = viewport_upper_left + 0.5 * (pixel_delta_u_ + pixel_delta_v_);

    const double defocus_radius =
        settings_.focus_dist * std::tan(degrees_to_radians(settings_.defocus_angle / 2.0));
    defocus_disk_u_ = u_ * defocus_radius;
    defocus_disk_v_ = v_ * defocus_radius;
}

// Ray from a random point on the lens through a random point inside pixel (i, j).
ray camera::get_ray(int i, int j) const {
    const double ox = random_double() - 0.5;
    const double oy = random_double() - 0.5;
    const point3 pixel_sample =
        pixel00_loc_ + (i + ox) * pixel_delta_u_ + (j + oy) * pixel_delta_v_;

    point3 origin = center_;
    if (settings_.defocus_angle > 0.0) {
        const vec3 p = random_in_unit_disk();
        origin = center_ + p[0] * defocus_disk_u_ + p[1] * defocus_disk_v_;
    }
    return ray(origin, pixel_sample - origin);
}

// Follows one path through the scene, multiplying the attenuation of every bounce.
color camera::ray_color(ray r, const hittable& world) const {
    color throughput(1.0, 1.0, 1.0);
    for (int depth = 0; depth < settings_.max_depth; ++depth) {
        hit_record rec;
        // t_min = 0.001 avoids "shadow acne" from re-hitting the surface we start on.
        if (!world.hit(r, interval(0.001, infinity), rec)) {
            // Sky: vertical white-to-blue gradient acts as the only light source.
            const vec3 unit_direction = unit_vector(r.direction());
            const double a = 0.5 * (unit_direction.y() + 1.0);
            return throughput * ((1.0 - a) * color(1.0, 1.0, 1.0) + a * color(0.5, 0.7, 1.0));
        }

        ray scattered;
        color attenuation;
        if (!rec.mat->scatter(r, rec, attenuation, scattered)) return color(0.0, 0.0, 0.0);
        throughput = throughput * attenuation;
        r = scattered;
    }
    return color(0.0, 0.0, 0.0); // bounce limit reached: no more light gathered
}

std::vector<std::uint8_t> camera::render(const hittable& world, unsigned threads,
                                         bool show_progress) const {
    const int width = settings_.image_width;
    const int height = image_height_;
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width) * height * 3);

    threads = std::max(1u, std::min<unsigned>(threads, static_cast<unsigned>(height)));
    std::atomic<int> next_row{0};
    std::atomic<int> rows_done{0};

    // Workers pull the next unrendered row from a shared counter, so fast and slow
    // rows (sky vs. glass) balance out automatically across threads.
    auto worker = [&](unsigned index) {
        seed_thread_rng(0x5EED0000ull + index);
        int j;
        while ((j = next_row.fetch_add(1)) < height) {
            std::uint8_t* row = &pixels[static_cast<std::size_t>(j) * width * 3];
            for (int i = 0; i < width; ++i) {
                color pixel(0.0, 0.0, 0.0);
                for (int s = 0; s < settings_.samples_per_pixel; ++s) {
                    pixel += ray_color(get_ray(i, j), world);
                }
                pixel *= pixel_samples_scale_;
                row[i * 3 + 0] = to_byte(pixel.x());
                row[i * 3 + 1] = to_byte(pixel.y());
                row[i * 3 + 2] = to_byte(pixel.z());
            }
            rows_done.fetch_add(1);
        }
    };

    std::vector<std::thread> pool;
    pool.reserve(threads);
    for (unsigned t = 0; t < threads; ++t) pool.emplace_back(worker, t);

    if (show_progress) {
        int last_reported = -1;
        while (true) {
            const int done = rows_done.load();
            const int percent = static_cast<int>(100.0 * done / height);
            if (percent != last_reported) {
                std::fprintf(stderr, "\rRendering: %3d%%  (%d/%d rows)", percent, done, height);
                std::fflush(stderr);
                last_reported = percent;
            }
            if (done >= height) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        std::fprintf(stderr, "\n");
    }

    for (auto& t : pool) t.join();
    return pixels;
}

} // namespace rt
