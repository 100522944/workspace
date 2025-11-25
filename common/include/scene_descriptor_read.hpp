#pragma once
#include "cylinder.hpp"
#include "image_generation_read.hpp"  // <--- para RenderConfiguration
#include "material.hpp"
#include "sphere.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace render {

  // Class with the parameters that appear on the scene description file
  struct SceneData {
    std::vector<Sphere> spheres;
    std::vector<Cylinder> cylinders;
    std::unordered_map<std::string, Material> materials;
    RenderConfiguration config;  // <--- NUEVO campo
  };

  // Load a scene from file and attach the given render configuration
  SceneData load_scene_from_file(std::string const & filename, RenderConfiguration const & cfg);

}  // namespace render
