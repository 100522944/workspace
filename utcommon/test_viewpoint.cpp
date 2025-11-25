#include "../common/include/image_generation_read.hpp"  // For RenderConfiguration
#include "../common/include/ray.hpp"
#include "../common/include/vector.hpp"
#include "../common/include/viewpoint.hpp"
#include <gtest/gtest.h>

using render::Ray;
using render::Vector;
using render::Viewpoint;
using ::RenderConfiguration;

// Test the generation of the center pixel ray
TEST(ViewpointTest, CenterPixelRay) {
  RenderConfiguration config;

  // 1. Setup a simple camera configuration
  config.camera_position = {0.0, 0.0, -10.0};  // At (0,0,-10)
  config.camera_target   = {0.0, 0.0, 0.0};    // Looking at the origin
  config.camera_north    = {0.0, 1.0, 0.0};    // Y is up
  config.field_of_view   = 90.0;
  config.image_width     = 800;
  config.aspect_ratio    = {1, 1};  // Square image

  // 2. Create the Viewpoint
  Viewpoint const vp(config);

  // 3. Get the center pixel coordinates
  // Image height will be 800 (due to 1:1 aspect)
  // Pixels are 0-indexed, so 0 to 799
  // Center pixel is (f, c) = (399, 399) or (400, 400)
  int const center_f = 400;
  int const center_c = 400;

  // 4. Generate a ray for the center pixel
  // We use the original generate_ray(f, c) which adds a random offset.
  // The optimized version `generate_ray(pixel_center)` is also fine,
  // but for a test, we want to check the public-facing function.
  // Because it's randomized, we can't check the exact direction,
  // but we know it should be *very close* to (0, 0, 1).

  Ray const center_ray = vp.generate_ray(center_f, center_c);

  // 5. Check the ray's origin
  // The origin should always be the camera position
  ASSERT_DOUBLE_EQ(center_ray.origin().get_x(), 0.0);
  ASSERT_DOUBLE_EQ(center_ray.origin().get_y(), 0.0);
  ASSERT_DOUBLE_EQ(center_ray.origin().get_z(), -10.0);

  // 6. Check the ray's direction
  // Since the camera looks at (0,0,0) from (0,0,-10),
  // a ray to the center pixel (which is at the target)
  // should have a direction *close* to (0, 0, 1).
  // The random_offset is [0, 1], so the center pixel (400, 400)
  // becomes (400+offset, 400+offset).
  // The direction will be *very* close to (0, 0, 1).

  Vector const dir = center_ray.direction();  // Already normalized

  ASSERT_NEAR(dir.get_x(), 0.0, 0.01);  // Allow small deviation
  ASSERT_NEAR(dir.get_y(), 0.0, 0.01);  // Allow small deviation
  ASSERT_GT(dir.get_z(), 0.99);         // Z must be positive and close to 1
}
