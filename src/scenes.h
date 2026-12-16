#pragma once
// Built-in scenes selectable with --scene.

#include <string>
#include <vector>

#include "camera.h"
#include "hittable_list.h"

namespace rt {

struct scene {
    hittable_list world;
    camera_settings camera;
};

struct scene_info {
    std::string name;
    std::string description;
};

// Names and one-line descriptions of every built-in scene.
const std::vector<scene_info>& available_scenes();

// Builds the named scene into `out`. Returns false if the name is unknown.
bool build_scene(const std::string& name, scene& out);

} // namespace rt
