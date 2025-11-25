#ifndef IMAGE_GENERATION_READ_HPP
#define IMAGE_GENERATION_READ_HPP

#include <array>
#include <string>

struct RenderConfiguration {
  std::array<int, 2> aspect_ratio = {16, 9};
  int image_width                 = 1'920;
  double gamma = 2.2;

  // viewpoint parameters:
  std::array<double, 3> camera_position = {0, 0, -10};
  std::array<double, 3> camera_target   = {0, 0, 0};
  std::array<double, 3> camera_north    = {0, 1, 0};
  float field_of_view                   = 90.0;  // invalid if <=0 or >=180

  int samples_per_pixel = 20;
  int max_depth                                = 5;
  int material_rng_seed                        = 13;
  int ray_rng_seed                             = 19;
  std::array<double, 3> background_dark_color  = {0.25, 0.5, 1.0};
  std::array<double, 3> background_light_color = {1.0, 1.0, 1.0};
};

// Return 0 on success, -1 on error (and prints message to cerr)
int read_image_parameters(std::string const & fileName, RenderConfiguration & cfg);

#endif  // IMAGE_GENERATION_READ_HPP
