#include "scenes.h"

#include <memory>
#include <utility>
#include <vector>

#include "bvh.h"
#include "material.h"
#include "plane.h"
#include "sphere.h"

namespace rt {

namespace {

// The classic cover image: a field of small random spheres around three large ones.
scene final_scene() {
    scene s;
    seed_thread_rng(2024); // fixed seed: same layout on every run

    auto ground = std::make_shared<lambertian>(color(0.5, 0.5, 0.5));
    s.world.add(std::make_shared<plane>(point3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), ground));

    std::vector<std::shared_ptr<hittable>> spheres;
    for (int a = -11; a < 11; ++a) {
        for (int b = -11; b < 11; ++b) {
            const double choose_mat = random_double();
            const point3 center(a + 0.9 * random_double(), 0.2, b + 0.9 * random_double());
            if ((center - point3(4.0, 0.2, 0.0)).length() <= 0.9) continue;

            std::shared_ptr<material> mat;
            if (choose_mat < 0.8) {
                mat = std::make_shared<lambertian>(color::random() * color::random());
            } else if (choose_mat < 0.95) {
                mat = std::make_shared<metal>(color::random(0.5, 1.0), random_double(0.0, 0.5));
            } else {
                mat = std::make_shared<dielectric>(1.5);
            }
            spheres.push_back(std::make_shared<sphere>(center, 0.2, mat));
        }
    }

    spheres.push_back(std::make_shared<sphere>(point3(0.0, 1.0, 0.0), 1.0,
                                               std::make_shared<dielectric>(1.5)));
    spheres.push_back(std::make_shared<sphere>(point3(-4.0, 1.0, 0.0), 1.0,
                                               std::make_shared<lambertian>(color(0.4, 0.2, 0.1))));
    spheres.push_back(std::make_shared<sphere>(point3(4.0, 1.0, 0.0), 1.0,
                                               std::make_shared<metal>(color(0.7, 0.6, 0.5), 0.0)));

    // The infinite plane stays outside the BVH; all spheres go inside it.
    s.world.add(std::make_shared<bvh_node>(std::move(spheres)));

    s.camera.aspect_ratio = 16.0 / 9.0;
    s.camera.image_width = 1200;
    s.camera.samples_per_pixel = 100;
    s.camera.max_depth = 50;
    s.camera.vfov = 20.0;
    s.camera.lookfrom = point3(13.0, 2.0, 3.0);
    s.camera.lookat = point3(0.0, 0.0, 0.0);
    s.camera.vup = vec3(0.0, 1.0, 0.0);
    s.camera.defocus_angle = 0.6;
    s.camera.focus_dist = 10.0;
    return s;
}

// Three spheres side by side: glass (with an air bubble), matte and metal.
scene materials_scene() {
    scene s;

    auto floor = std::make_shared<checker_lambertian>(0.5, color(0.85, 0.85, 0.85),
                                                      color(0.25, 0.3, 0.35));
    s.world.add(std::make_shared<plane>(point3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), floor));

    auto glass = std::make_shared<dielectric>(1.5);
    auto air_bubble = std::make_shared<dielectric>(1.0 / 1.5); // air inside glass
    auto matte = std::make_shared<lambertian>(color(0.1, 0.2, 0.5));
    auto gold = std::make_shared<metal>(color(0.8, 0.6, 0.2), 0.05);

    s.world.add(std::make_shared<sphere>(point3(-1.1, 0.5, 0.0), 0.5, glass));
    s.world.add(std::make_shared<sphere>(point3(-1.1, 0.5, 0.0), 0.4, air_bubble));
    s.world.add(std::make_shared<sphere>(point3(0.0, 0.5, 0.0), 0.5, matte));
    s.world.add(std::make_shared<sphere>(point3(1.1, 0.5, 0.0), 0.5, gold));

    s.camera.aspect_ratio = 16.0 / 9.0;
    s.camera.image_width = 800;
    s.camera.samples_per_pixel = 100;
    s.camera.max_depth = 50;
    s.camera.vfov = 30.0;
    s.camera.lookfrom = point3(0.0, 1.1, 4.2);
    s.camera.lookat = point3(0.0, 0.45, 0.0);
    s.camera.vup = vec3(0.0, 1.0, 0.0);
    s.camera.defocus_angle = 0.4;
    s.camera.focus_dist = (s.camera.lookfrom - point3(0.0, 0.5, 0.0)).length();
    return s;
}

} // namespace

const std::vector<scene_info>& available_scenes() {
    static const std::vector<scene_info> scenes = {
        {"final", "classic field of ~480 random spheres around three large ones"},
        {"materials", "three spheres comparing glass, matte (diffuse) and metal"},
    };
    return scenes;
}

bool build_scene(const std::string& name, scene& out) {
    if (name == "final") {
        out = final_scene();
        return true;
    }
    if (name == "materials") {
        out = materials_scene();
        return true;
    }
    return false;
}

} // namespace rt
