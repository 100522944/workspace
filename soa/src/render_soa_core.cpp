#include "../../common/include/image_generation_read.hpp"
#include "../../common/include/render_core.hpp"
#include "../../common/include/render_image.hpp"
#include "../../common/include/scene_descriptor_read.hpp"
#include "../../common/include/viewpoint.hpp"
#include <iostream>
#include <string>
#include <vector>

using namespace std;
using namespace render;

int render_soa_core(std::vector<std::string> const & args) {
  if (args.size() != 4) {
    cerr << "Usage: " << (args.empty() ? "./render-soa" : args[0])
         << " <config.txt> <scene.txt> <output.ppm>\n";
    return 1;
  }

  // --- FIX: Use const& to avoid making copies ---
  string const & config_file = args[1];
  string const & scene_file  = args[2];
  string const & output_file = args[3];

  RenderConfiguration config;
  if (read_image_parameters(config_file, config) != 0) {
    cerr << "Error: failed to read render configuration file '" << config_file << "'.\n";
    return 1;
  }

  SceneData const scene = load_scene_from_file(scene_file, config);
  Viewpoint const camera(config);

  render_image_soa(scene, config, camera, output_file);

  cout << "\nRendering completed successfully: " << output_file << "\n";
  return 0;
}
