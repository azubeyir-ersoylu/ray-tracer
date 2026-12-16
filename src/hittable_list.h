#pragma once

#include <memory>
#include <utility>
#include <vector>

#include "hittable.h"

namespace rt {

class hittable_list : public hittable {
public:
    std::vector<std::shared_ptr<hittable>> objects;

    hittable_list() = default;

    void add(std::shared_ptr<hittable> object) { objects.push_back(std::move(object)); }
    void clear() { objects.clear(); }

    // Closest hit among all objects: each hit shrinks the search interval.
    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        bool hit_anything = false;
        double closest = ray_t.max;
        for (const auto& object : objects) {
            if (object->hit(r, interval(ray_t.min, closest), rec)) {
                hit_anything = true;
                closest = rec.t;
            }
        }
        return hit_anything;
    }

    bool bounding_box(aabb& out) const override {
        aabb total;
        for (const auto& object : objects) {
            aabb box;
            if (!object->bounding_box(box)) return false;
            total = aabb(total, box);
        }
        out = total;
        return !objects.empty();
    }
};

} // namespace rt
