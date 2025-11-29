#include "../common/include/image_generation_read.hpp"  // For RenderConfiguration
#include "../common/include/ray.hpp"
#include "../common/include/vector.hpp"
#include "../common/include/viewpoint.hpp"
#include <cmath>
#include <gtest/gtest.h>

using render::Ray;
using render::Vector;
using render::Viewpoint;
using ::RenderConfiguration;

// 1. Test that image_height is computed from aspect_ratio and width
TEST(ViewpointTest, ImageHeightRespectsAspectRatio) {
  RenderConfiguration config{};

  config.image_width     = 800;
  config.aspect_ratio    = {16, 9};  // 16:9
  config.camera_position = {0.0, 0.0, 0.0};
  config.camera_target   = {0.0, 0.0, -1.0};
  config.camera_north    = {0.0, 1.0, 0.0};
  config.field_of_view   = 60.0;
  config.ray_rng_seed    = 123;  // any non-negative seed

  Viewpoint const vp(config);

  // image_height = width * (9 / 16)
  int const expected_h = static_cast<int>(static_cast<double>(config.image_width) *
                                          static_cast<double>(config.aspect_ratio[1]) /
                                          static_cast<double>(config.aspect_ratio[0]));

  EXPECT_EQ(vp.image_width, config.image_width);
  EXPECT_EQ(vp.image_height, expected_h);
  EXPECT_GT(vp.image_height, 0);
}

// 2. Test random_offset stays in [-0.5, 0.5)
TEST(ViewpointTest, RandomOffsetInJitterRange) {
  RenderConfiguration config{};

  config.image_width     = 10;
  config.aspect_ratio    = {1, 1};
  config.camera_position = {0.0, 0.0, 0.0};
  config.camera_target   = {0.0, 0.0, -1.0};
  config.camera_north    = {0.0, 1.0, 0.0};
  config.field_of_view   = 60.0;
  config.ray_rng_seed    = 42;  // deterministic

  Viewpoint const vp(config);
  double const first = vp.random_offset();

  // First sample should be finite and within [-0.5, 0.5)
  ASSERT_TRUE(std::isfinite(first));
  EXPECT_GE(first, -0.5);
  EXPECT_LT(first, 0.5);

  // We take some more values and check they are within [-0.5, 0.5)
  // and not all identical.
  bool seen_different = false;
  for (int i = 0; i < 20; ++i) {
    double const r = vp.random_offset();
    EXPECT_TRUE(std::isfinite(r));
    EXPECT_GE(r, -0.5);
    EXPECT_LT(r, 0.5);
    if (!seen_different and r != first) {
      seen_different = true;
    }
  }

  EXPECT_TRUE(seen_different);
}

// 3. Existing test: ray for a center pixel points roughly to the target
TEST(ViewpointTest, CenterPixelRay) {
  RenderConfiguration config{};

  // Simple camera configuration
  config.camera_position = {0.0, 0.0, -10.0};  // At (0,0,-10)
  config.camera_target   = {0.0, 0.0, 0.0};    // Looking at the origin
  config.camera_north    = {0.0, 1.0, 0.0};    // Y is up
  config.field_of_view   = 90.0;
  config.image_width     = 800;
  config.aspect_ratio    = {1, 1};  // Square image
  config.ray_rng_seed    = 7;       // any seed

  Viewpoint const vp(config);

  // Image height will be 800 (due to 1:1 aspect)
  int const center_f = 400;
  int const center_c = 400;

  Ray const center_ray = vp.generate_ray(center_f, center_c);

  // Origin should always be the camera position
  ASSERT_DOUBLE_EQ(center_ray.origin().get_x(), 0.0);
  ASSERT_DOUBLE_EQ(center_ray.origin().get_y(), 0.0);
  ASSERT_DOUBLE_EQ(center_ray.origin().get_z(), -10.0);

  // Direction should be roughly towards (0,0,0) from (0,0,-10), i.e. along +Z.
  // We normalize here because generate_ray does not normalize the direction.
  Vector const dir = center_ray.direction().normalize();

  ASSERT_NEAR(dir.get_x(), 0.0, 0.01);
  ASSERT_NEAR(dir.get_y(), 0.0, 0.01);
  ASSERT_GT(dir.get_z(), 0.99);  // positive and close to 1
}

// 4. Optional: sample_pixel clamps to [0,255] per channel
TEST(ViewpointTest, SamplePixelClampsTo255) {
  RenderConfiguration config{};

  config.camera_position   = {0.0, 0.0, -10.0};
  config.camera_target     = {0.0, 0.0, 0.0};
  config.camera_north      = {0.0, 1.0, 0.0};
  config.field_of_view     = 60.0;
  config.image_width       = 10;
  config.aspect_ratio      = {1, 1};
  config.samples_per_pixel = 1;
  config.gamma             = 2.2;
  config.ray_rng_seed      = 123;

  Viewpoint const vp(config);

  Vector const pix = vp.sample_pixel(0, 0, config);

  EXPECT_GE(pix.get_x(), 0.0);
  EXPECT_GE(pix.get_y(), 0.0);
  EXPECT_GE(pix.get_z(), 0.0);

  EXPECT_LE(pix.get_x(), 255.0);
  EXPECT_LE(pix.get_y(), 255.0);
  EXPECT_LE(pix.get_z(), 255.0);
}
