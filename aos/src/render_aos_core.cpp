#include "../../common/include/image_generation_read.hpp"
#include "../../common/include/render_core.hpp"
#include "../../common/include/render_image.hpp"
#include "../../common/include/scene_descriptor_read.hpp"
#include "../../common/include/viewpoint.hpp"
#include <chrono>  //QUITAR
#include <iostream>
#include <string>
#include <vector>

using namespace std;
using namespace render;

int render_aos_core(std::vector<std::string> const & args) {
  if (args.size() != 4) {
    cerr << "Usage: " << (args.empty() ? "./render-aos" : args[0])
         << " <config.txt> <scene.txt> <output.ppm>\n";
    return 1;
  }

  // --- Use const& to avoid making copies ---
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

  // Measure time taken to render
  auto const start = std::chrono::high_resolution_clock::now();

  render_image_aos(scene, config, camera, output_file);

  auto const end                           = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> const diff = end - start;
  // Measure time taken end

  cout << "\nRendering completed successfully: " << output_file << "\n";
  cout << "Rendering time spent: " << diff.count() << " seconds\n";
  return 0;
}
