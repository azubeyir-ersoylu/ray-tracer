#pragma once
// Bounding volume hierarchy: a binary tree of boxes that turns the linear
// "test every object" search into a roughly logarithmic one.

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <vector>

#include "hittable.h"

namespace rt {

class bvh_node : public hittable {
public:
    explicit bvh_node(std::vector<std::shared_ptr<hittable>> objects)
        : bvh_node(objects, 0, objects.size()) {}

    bvh_node(std::vector<std::shared_ptr<hittable>>& objects, std::size_t start, std::size_t end) {
        if (start >= end) throw std::invalid_argument("bvh_node: no objects");

        for (std::size_t i = start; i < end; ++i) {
            bbox_ = aabb(bbox_, box_of(*objects[i]));
        }

        const std::size_t span = end - start;
        if (span == 1) {
            left_ = right_ = objects[start];
        } else if (span == 2) {
            left_ = objects[start];
            right_ = objects[start + 1];
        } else {
            // Split along the longest axis at the median.
            const int axis = bbox_.longest_axis();
            const auto first = objects.begin() + static_cast<std::ptrdiff_t>(start);
            const auto last = objects.begin() + static_cast<std::ptrdiff_t>(end);
            std::sort(first, last, [axis](const auto& a, const auto& b) {
                return box_of(*a).axis_interval(axis).min < box_of(*b).axis_interval(axis).min;
            });
            const std::size_t mid = start + span / 2;
            left_ = std::make_shared<bvh_node>(objects, start, mid);
            right_ = std::make_shared<bvh_node>(objects, mid, end);
        }
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        if (!bbox_.hit(r, ray_t)) return false;
        const bool hit_left = left_->hit(r, ray_t, rec);
        const bool hit_right = right_->hit(r, interval(ray_t.min, hit_left ? rec.t : ray_t.max), rec);
        return hit_left || hit_right;
    }

    bool bounding_box(aabb& out) const override {
        out = bbox_;
        return true;
    }

private:
    static aabb box_of(const hittable& object) {
        aabb box;
        if (!object.bounding_box(box)) {
            throw std::invalid_argument("bvh_node: unbounded objects (like planes) cannot go in a BVH");
        }
        return box;
    }

    std::shared_ptr<hittable> left_, right_;
    aabb bbox_;
};

} // namespace rt
