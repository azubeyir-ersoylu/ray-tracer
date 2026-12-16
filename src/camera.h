#pragma once
// Positionable thin-lens camera and the multithreaded renderer.

#include <cstdint>
#include <vector>

#include "hittable.h"

namespace rt {

struct camera_settings {
    double aspect_ratio = 16.0 / 9.0; // width / height
    int image_width = 400;            // pixels
    int samples_per_pixel = 50;       // rays per pixel (antialiasing + noise reduction)
    int max_depth = 50;               // maximum bounces per ray

    double vfov = 20.0;               // vertical field of view, degrees
    point3 lookfrom{13.0, 2.0, 3.0};  // camera position
    point3 lookat{0.0, 0.0, 0.0};     // point the camera looks at
    vec3 vup{0.0, 1.0, 0.0};          // "up" direction for the camera

    double defocus_angle = 0.0;       // cone angle of rays through each pixel; 0 = pinhole
    double focus_dist = 10.0;         // distance to the plane of perfect focus
};

class camera {
public:
    explicit camera(const camera_settings& settings);

    int image_width() const { return settings_.image_width; }
    int image_height() const { return image_height_; }

    // Renders the world into 8-bit sRGB-ish (gamma 2) RGB pixels, row-major from the top.
    // Rows are handed out to `threads` workers; progress goes to stderr if requested.
    std::vector<std::uint8_t> render(const hittable& world, unsigned threads,
                                     bool show_progress) const;

private:
    ray get_ray(int i, int j) const;
    color ray_color(ray r, const hittable& world) const;

    camera_settings settings_;
    int image_height_;
    double pixel_samples_scale_;
    point3 center_;
    point3 pixel00_loc_;
    vec3 pixel_delta_u_, pixel_delta_v_;
    vec3 u_, v_, w_;
    vec3 defocus_disk_u_, defocus_disk_v_;
};

} // namespace rt
