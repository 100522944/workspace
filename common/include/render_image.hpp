#ifndef RENDER_RENDER_IMAGE_HPP
#define RENDER_RENDER_IMAGE_HPP

#include "scene_descriptor_read.hpp"
#include "viewpoint.hpp"
#include <string>

namespace render {

  void render_image_aos(SceneData const & scene, RenderConfiguration const & config,
                        Viewpoint const & camera, std::string const & output_filename);

  void render_image_soa(SceneData const & scene, RenderConfiguration const & config,
                        Viewpoint const & camera, std::string const & output_file);

}  // namespace render

#endif  // RENDER_RENDER_IMAGE_HPP
