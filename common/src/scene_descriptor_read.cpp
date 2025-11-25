#include "../include/scene_descriptor_read.hpp"
#include "../include/cpp_compat.hpp"
#include "../include/cylinder.hpp"               // Cylinder
#include "../include/image_generation_read.hpp"  // RenderConfiguration (ajusta si vive en otro .hpp)
#include "../include/material.hpp"               // Material, MaterialProperties, MaterialType
#include "../include/sphere.hpp"                 // Sphere
#include "../include/vector.hpp"                 // Vector
// #include <algorithm>
#include <cctype>     // std::isspace
#include <fstream>    // std::ifstream
#include <iostream>   // std::cerr
#include <sstream>    // std::istringstream
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string
#include <unordered_map>

namespace render {

  namespace {

    // -------------------------------------------------------------------------
    // Helper: Trim whitespace from both ends
    // -------------------------------------------------------------------------
    inline std::string trim(std::string const & s) {
      auto const start = s.find_first_not_of(" \t");
      if (start == std::string::npos) {
        return "";
      }
      auto const end = s.find_last_not_of(" \t");
      return s.substr(start, end - start + 1);
    }

    // -------------------------------------------------------------------------
    // Helper: Check if a line is empty or whitespace only
    // -------------------------------------------------------------------------
    inline bool is_blank(std::string const & line) {
      return rng_all_of(line, is_space_char);
    }

    namespace detail {

      // --------------------------------------------------------------------
      // Parse a Material line
      // --------------------------------------------------------------------

      Material parse_material(std::istringstream & iss, std::string const & label,
                              std::string const & line) {
        MaterialProperties props;
        if (!(iss >> props.name)) {
          throw std::runtime_error("Error: Missing material name\nLine: \"" + line + "\"");
        }
        if (label == "matte:") {  // check for matte and its correct parameters
          props.type = MaterialType::Matte;
          if (!(iss >> props.r >> props.g >> props.b)) {
            throw std::runtime_error(
                "Error: Invalid matte material parameters\nLine: \"" + line + "\"");
          }
        } else if (label == "metal:") {  // check for metal and its correct parameters
          props.type = MaterialType::Metal;
          if (!(iss >> props.r >> props.g >> props.b >> props.diffusion)) {
            throw std::runtime_error(
                "Error: Invalid metal material parameters\nLine: \"" + line + "\"");
          }
        } else if (label == "refractive:") {  // check for refractive and its correct parameters
          props.type = MaterialType::Refractive;
          if (!(iss >> props.refraction)) {
            throw std::runtime_error(
                "Error: Invalid refractive material parameters\nLine: \"" + line + "\"");
          }
        } else {
          throw std::runtime_error("Error: Unknown material type\nLine: \"" + line + "\"");
        }  // if we have not found the label
        std::string extra;
        if (iss >> extra) {
          throw std::runtime_error("Error: Extra data after configuration value for key: [" +
                                   label +
                                   "]\nExtra: \"" +
                                   extra +
                                   "\"\nLine: \"" +
                                   line +
                                   "\"");
        }
        // Construct Material using new struct-based constructor
        return Material(props);
      }

      // --------------------------------------------------------------------
      // Parse a Sphere line
      // --------------------------------------------------------------------
      Sphere parse_sphere(std::istringstream & iss, SceneData const & scene,
                          std::string const & line) {
        double cx = 0.0, cy = 0.0, cz = 0.0, radius = 0.0;
        std::string mat_name;

        if (!(iss >> cx >> cy >> cz >> radius >> mat_name)) {
          throw std::runtime_error("Error: Invalid sphere parameters\nLine: \"" + line + "\"");
        }
        if (radius <= 0.0) {
          throw std::runtime_error("Error: Invalid sphere radius\nLine: \"" + line + "\"");
        }
        if (!map_contains(scene.materials, mat_name)) {
          throw std::runtime_error(
              "Error: Material not found: [" + mat_name + "]\nLine: \"" + line + "\"");
        }

        std::string extra;
        if (iss >> extra) {
          throw std::runtime_error(
              "Error: Extra data after configuration value for key: [sphere:]\nExtra: \"" +
              extra +
              "\"\nLine: \"" +
              line +
              "\"");
        }

        Vector const center(cx, cy, cz);
        Material const & mat = scene.materials.at(mat_name);
        return {center, radius, mat};
      }

      // --------------------------------------------------------------------
      // Parse a Cylinder line
      // --------------------------------------------------------------------
      Cylinder parse_cylinder(std::istringstream & iss, SceneData const & scene,
                              std::string const & line) {
        double cx = 0.0, cy = 0.0, cz = 0.0, radius = 0.0;
        double ax = 0.0, ay = 0.0, az = 0.0;
        std::string mat_name;

        if (!(iss >> cx >> cy >> cz >> radius >> ax >> ay >> az >> mat_name)) {
          throw std::runtime_error("Error: Invalid cylinder parameters\nLine: \"" + line + "\"");
        }
        if (radius <= 0.0) {
          throw std::runtime_error("Error: Invalid cylinder radius\nLine: \"" + line + "\"");
        }
        if (!map_contains(scene.materials, mat_name)) {
          throw std::runtime_error(
              "Error: Material not found: [" + mat_name + "]\nLine: \"" + line + "\"");
        }

        std::string extra;
        if (iss >> extra) {
          throw std::runtime_error(
              "Error: Extra data after configuration value for key: [cylinder:]\nExtra: \"" +
              extra +
              "\"\nLine: \"" +
              line +
              "\"");
        }

        Vector const center(cx, cy, cz);
        Vector const axis(ax, ay, az);
        Material const & mat = scene.materials.at(mat_name);
        return {center, radius, axis, mat};
      }

    }  // namespace detail
  }  // namespace

  // Main scene loader
  SceneData load_scene_from_file(std::string const & filename, RenderConfiguration const & cfg) {
    std::ifstream file(filename);
    if (!file.is_open()) {
      throw std::runtime_error("Error: Cannot open scene file " + filename);
    }
    SceneData scene;     // initialize a class to store the read data
    scene.config = cfg;  // guarda la configuración en la escena
    std::string line;
    while (std::getline(file, line)) {
      line = trim(line);  // get line
      if (line.empty() or is_blank(line)) {
        continue;
      }
      std::istringstream iss(line);
      std::string label;
      iss >> label;  // store the first word to check the label
      if (label == "matte:" or label == "metal:" or label == "refractive:") {  // Material parsing
        Material const m = detail::parse_material(iss, label, line);
        auto const & key = m.get_name();  // Use material name as key
        if (map_contains(scene.materials, key)) {
          throw std::runtime_error("Error: Duplicate material detected\nLine: \"" + line + "\"");
        }
        scene.materials[key] = m;
        continue;
      }
      if (label == "sphere:") {  // Sphere parsing
        Sphere const s = detail::parse_sphere(iss, scene, line);
        scene.spheres.push_back(s);
        continue;
      }
      if (label == "cylinder:") {  // Cylinder parsing
        Cylinder const c = detail::parse_cylinder(iss, scene, line);
        scene.cylinders.push_back(c);
        continue;
      }
      std::ostringstream oss;  // Unknown entity
      oss << "Error: Unknown scene entity: " << label << "\nLine: \"" << line << "\"";
      throw std::runtime_error(oss.str());
    }
    return scene;
  }

}  // namespace render
