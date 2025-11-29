#include "../include/image_generation_read.hpp"
#include <array>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
using namespace std;

// Helper functions
namespace {

  // Parse a vector of dimension 3
  bool parse_vec3(istringstream & iss, array<double, 3> & v) {
    iss >> v[0] >> v[1] >> v[2];
    return static_cast<bool>(iss);  // function to read a vector of dim 3
  }

  // Parse a pair of integers
  bool parse_pair(istringstream & iss, array<int, 2> & v) {
    iss >> v[0] >> v[1];
    return static_cast<bool>(iss);  // function to read a vector of dim 2
  }

  // Check if there is extra data in the line
  bool has_extra_data(istringstream & iss) {
    std::string dummy;
    // operator>> skips whitespace; if we can still read something, it's extra data
    return static_cast<bool>(iss >> dummy);
  }

  // Error reporting function
  int config_error(string const & key, string const & line, string const & msg) {
    cerr << "Error: " << msg << " [" << key << "]\nLine: \"" << line << "\"\n";
    return -1;
  }  // error function

  // Handlers (braces everywhere)
  // For each parameter, it checks that all is correct as the statement says, its values and
  // constraints
  int handle_aspect_ratio(istringstream & iss, RenderConfiguration & cfg, string const & key,
                          string const & line) {
    if (!parse_pair(iss, cfg.aspect_ratio)) {
      return config_error(key, line, "Invalid values for aspect_ratio");
    }
    if (cfg.aspect_ratio[0] <= 0 or cfg.aspect_ratio[1] <= 0) {
      return config_error(key, line, "aspect_ratio values must be positive");
    }
    return 0;
  }

  // Image width handler
  int handle_image_width(istringstream & iss, RenderConfiguration & cfg, string const & key,
                         string const & line) {
    if (!(iss >> cfg.image_width)) {
      return config_error(key, line, "Invalid value for image_width");
    }
    if (cfg.image_width <= 0) {
      return config_error(key, line, "image_width must be positive");
    }
    return 0;
  }

  // Gamma handler
  int handle_gamma(istringstream & iss, RenderConfiguration & cfg, string const & key,
                   string const & line) {
    if (!(iss >> cfg.gamma)) {
      return config_error(key, line, "Invalid value for gamma");
    }
    return 0;
  }

  // Camera position handler
  int handle_camera_position(istringstream & iss, RenderConfiguration & cfg, string const & key,
                             string const & line) {
    if (!parse_vec3(iss, cfg.camera_position)) {
      return config_error(key, line, "Invalid values for camera_position");
    }
    return 0;
  }

  // Camera target handler
  int handle_camera_target(istringstream & iss, RenderConfiguration & cfg, string const & key,
                           string const & line) {
    if (!parse_vec3(iss, cfg.camera_target)) {
      return config_error(key, line, "Invalid values for camera_target");
    }
    return 0;
  }

  // Camera north handler
  int handle_camera_north(istringstream & iss, RenderConfiguration & cfg, string const & key,
                          string const & line) {
    if (!parse_vec3(iss, cfg.camera_north)) {
      return config_error(key, line, "Invalid values for camera_north");
    }
    return 0;
  }

  // Field of view handler
  int handle_field_of_view(istringstream & iss, RenderConfiguration & cfg, string const & key,
                           string const & line) {
    if (!(iss >> cfg.field_of_view)) {
      return config_error(key, line, "Invalid value for field_of_view");
    }
    if (cfg.field_of_view <= 0 or cfg.field_of_view >= 180) {
      return config_error(key, line, "field_of_view must be in (0,180)");
    }
    return 0;
  }

  // Samples per pixel handler
  int handle_samples_per_pixel(istringstream & iss, RenderConfiguration & cfg, string const & key,
                               string const & line) {
    if (!(iss >> cfg.samples_per_pixel)) {
      return config_error(key, line, "Invalid value for samples_per_pixel");
    }
    if (cfg.samples_per_pixel <= 0) {
      return config_error(key, line, "samples_per_pixel must be positive");
    }
    return 0;
  }

  // Max depth handler
  int handle_max_depth(istringstream & iss, RenderConfiguration & cfg, string const & key,
                       string const & line) {
    if (!(iss >> cfg.max_depth)) {
      return config_error(key, line, "Invalid value for max_depth");
    }
    if (cfg.max_depth <= 0) {
      return config_error(key, line, "max_depth must be positive");
    }
    return 0;
  }

  // Material RNG seed handler
  int handle_material_rng_seed(istringstream & iss, RenderConfiguration & cfg, string const & key,
                               string const & line) {
    if (!(iss >> cfg.material_rng_seed)) {
      return config_error(key, line, "Invalid value for material_rng_seed");
    }
    if (cfg.material_rng_seed <= 0) {
      return config_error(key, line, "material_rng_seed must be positive");
    }
    return 0;
  }

  // Ray RNG seed handler
  int handle_ray_rng_seed(istringstream & iss, RenderConfiguration & cfg, string const & key,
                          string const & line) {
    if (!(iss >> cfg.ray_rng_seed)) {
      return config_error(key, line, "Invalid value for ray_rng_seed");
    }
    if (cfg.ray_rng_seed <= 0) {
      return config_error(key, line, "ray_rng_seed must be positive");
    }
    return 0;
  }

  // Background dark color handler
  int handle_background_dark_color(istringstream & iss, RenderConfiguration & cfg,
                                   string const & key, string const & line) {
    if (!parse_vec3(iss, cfg.background_dark_color)) {
      return config_error(key, line, "Invalid values for background_dark_color");
    }
    for (double const c : cfg.background_dark_color) {
      if (c < 0.0 or c > 1.0) {
        return config_error(key, line, "background_dark_color values must be in [0,1]");
      }
    }
    return 0;
  }

  // Background light color handler
  int handle_background_light_color(istringstream & iss, RenderConfiguration & cfg,
                                    string const & key, string const & line) {
    if (!parse_vec3(iss, cfg.background_light_color)) {
      return config_error(key, line, "Invalid values for background_light_color");
    }
    for (double const c : cfg.background_light_color) {
      if (c < 0.0 or c > 1.0) {
        return config_error(key, line, "background_light_color values must be in [0,1]");
      }
    }
    return 0;
  }

  // Dispatcher: handles all keys
  int handle_config_line(string const & key, istringstream & iss, string const & line,
                         RenderConfiguration & cfg) {  // analyze all the labels
    static unordered_map<string, int (*)(istringstream &, RenderConfiguration &, string const &,
                                         string const &)> const handlers = {
      {          "aspect_ratio",handle_aspect_ratio                                },
      {           "image_width",           handle_image_width},
      {                 "gamma",                 handle_gamma},
      {       "camera_position",       handle_camera_position},
      {         "camera_target",         handle_camera_target},
      {          "camera_north",          handle_camera_north},
      {         "field_of_view",         handle_field_of_view},
      {     "samples_per_pixel",     handle_samples_per_pixel},
      {             "max_depth",             handle_max_depth},
      {     "material_rng_seed",     handle_material_rng_seed},
      {          "ray_rng_seed",          handle_ray_rng_seed},
      { "background_dark_color", handle_background_dark_color},
      {"background_light_color",
       handle_background_light_color                         }
    };  // we have created a map of functions to call for each
                                         // label

    auto it = handlers.find(key);
    if (it != handlers.end()) {  // call the corresponding function for each label
      return it->second(iss, cfg, key, line);
    }
    return config_error(key, line, "Unknown configuration key");
  }

}  // namespace

//  Main function
int read_image_parameters(string const & fileName, RenderConfiguration & cfg) {
  ifstream file(fileName);
  if (!file.is_open()) {  // open file and check for errors
    cerr << "Error: Could not open configuration file: " << fileName << '\n';
    return -1;
  }

  string line;
  while (getline(file, line)) {  // consider the loop while there is still lines to read in the file
    bool only_ws = true;
    for (char const ch : line) {
      if (!static_cast<bool>(std::isspace(static_cast<unsigned char>(ch)))) {
        only_ws = false;
        break;
      }
    }
    if (only_ws) {
      continue;  // ignore blank / whitespace-only lines
    }
    istringstream iss(line);
    string key;
    iss >> key;
    if (key.back() != ':') {  // each label has tohave the ':'after
      return config_error(key, line, "Malformed configuration key (missing ':')");
    }

    key.pop_back();  // we take away the ':' to analyse the label
    int const result = handle_config_line(key, iss, line, cfg);
    if (result != 0) {
      return result;
    }

    if (has_extra_data(iss)) {  // if there is some data that has been not parsed, that means it is
                                // extra, so an error is raised
      return config_error(key, line, "Extra data after configuration value");
    }
  }

  file.close();
  return 0;
}
