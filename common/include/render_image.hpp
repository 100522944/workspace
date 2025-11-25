#ifndef RENDER_RENDER_IMAGE_HPP
#define RENDER_RENDER_IMAGE_HPP

// #include "color_contribution.hpp"
#include "scene_descriptor_read.hpp"
// #include "vector.hpp"
#include "viewpoint.hpp"
#include <string>

namespace render {

  /**
   * @brief Generates the final rendered image using the scene and viewpoint.
   *
   * This function implements Section 3.6 of the project statement.
   * For each pixel, it generates one or more primary rays from the
   * viewpoint toward the scene and computes the average color using
   * ray_color(). The result is saved to a .ppm file.
   *
   * @param scene SceneData object containing all spheres, cylinders, and materials.
   * @param config Rendering configuration (image size, samples, etc.).
   * @param camera Viewpoint that defines the projection window and ray generation.
   * @param output_filename Name of the output PPM image file.
   */
  void render_image_aos(SceneData const & scene, RenderConfiguration const & config,
                        Viewpoint const & camera, std::string const & output_filename);

  void render_image_soa(SceneData const & scene, RenderConfiguration const & config,
                        Viewpoint const & camera, std::string const & output_file);

}  // namespace render

#endif  // RENDER_RENDER_IMAGE_HPP
