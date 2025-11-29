#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <string>

#include "../common/include/image_generation_read.hpp"  // RenderConfiguration + read_image_parameters

namespace fs = std::filesystem;

// Helpers
namespace {

  fs::path write_temp_cfg(std::string const & content, std::string const & name = "cfg.txt") {
    auto dir = fs::temp_directory_path() / "img_params_tests";
    fs::create_directories(dir);
    auto p = dir / name;
    std::ofstream ofs(p);
    ofs << content;
    return p;
  }

  RenderConfiguration fresh_cfg() {
    RenderConfiguration cfg{};  // Defaults values, but parser overwrites what it sees
    return cfg;
  }

}  // namespace

// Happy path with a full valid config
TEST(ImageParams, ParsesFullValidConfig) {
  std::string const cfg_txt =
      R"(aspect_ratio: 16 9
      image_width: 1920
      gamma: 2.2
      camera_position: 0 1 5
      camera_target: 0 0 0
      camera_north: 0 1 0
      field_of_view: 60
      samples_per_pixel: 64
      max_depth: 20
      material_rng_seed: 42
      ray_rng_seed: 7
      background_dark_color: 0.1 0.2 0.3
      background_light_color: 0.8 0.9 1.0
      )";
  auto path = write_temp_cfg(cfg_txt, "valid_all.txt");
  auto cfg  = fresh_cfg();

  int const rc = read_image_parameters(path.string(), cfg);
  ASSERT_EQ(rc, 0);

  EXPECT_EQ(cfg.aspect_ratio[0], 16);
  EXPECT_EQ(cfg.aspect_ratio[1], 9);
  EXPECT_EQ(cfg.image_width, 1'920);
  EXPECT_DOUBLE_EQ(cfg.gamma, 2.2);
  EXPECT_DOUBLE_EQ(cfg.camera_position[0], 0.0);
  EXPECT_DOUBLE_EQ(cfg.camera_position[1], 1.0);
  EXPECT_DOUBLE_EQ(cfg.camera_position[2], 5.0);
  EXPECT_DOUBLE_EQ(cfg.camera_target[0], 0.0);
  EXPECT_DOUBLE_EQ(cfg.camera_target[1], 0.0);
  EXPECT_DOUBLE_EQ(cfg.camera_target[2], 0.0);
  EXPECT_DOUBLE_EQ(cfg.camera_north[0], 0.0);
  EXPECT_DOUBLE_EQ(cfg.camera_north[1], 1.0);
  EXPECT_DOUBLE_EQ(cfg.camera_north[2], 0.0);
  EXPECT_DOUBLE_EQ(cfg.field_of_view, 60.0);
  EXPECT_EQ(cfg.samples_per_pixel, 64);
  EXPECT_EQ(cfg.max_depth, 20);
  EXPECT_EQ(cfg.material_rng_seed, 42);
  EXPECT_EQ(cfg.ray_rng_seed, 7);
  EXPECT_DOUBLE_EQ(cfg.background_dark_color[0], 0.1);
  EXPECT_DOUBLE_EQ(cfg.background_dark_color[1], 0.2);
  EXPECT_DOUBLE_EQ(cfg.background_dark_color[2], 0.3);
  EXPECT_DOUBLE_EQ(cfg.background_light_color[0], 0.8);
  EXPECT_DOUBLE_EQ(cfg.background_light_color[1], 0.9);
  EXPECT_DOUBLE_EQ(cfg.background_light_color[2], 1.0);
}

// Each invalid case returns non-zero
TEST(ImageParams, AspectRatioMustBePositive) {
  std::string const bad1 = "aspect_ratio: 0 9\n";
  std::string const bad2 = "aspect_ratio: 16 -1\n";

  auto p1   = write_temp_cfg(bad1, "ar0.txt");
  auto cfg1 = fresh_cfg();
  EXPECT_NE(read_image_parameters(p1.string(), cfg1), 0);

  auto p2   = write_temp_cfg(bad2, "arneg.txt");
  auto cfg2 = fresh_cfg();
  EXPECT_NE(read_image_parameters(p2.string(), cfg2), 0);
}

// Checks if the image width is positive
TEST(ImageParams, ImageWidthMustBePositive) {
  auto p   = write_temp_cfg("image_width: 0\n", "w0.txt");
  auto cfg = fresh_cfg();
  EXPECT_NE(read_image_parameters(p.string(), cfg), 0);
}

// Field of view must be in the open interval (0, 180)
TEST(ImageParams, FieldOfViewOpenInterval) {
  auto p1 = write_temp_cfg("field_of_view: 0\n", "fov0.txt");
  auto p2 = write_temp_cfg("field_of_view: 180\n", "fov180.txt");
  auto p3 = write_temp_cfg("field_of_view: -10\n", "fovneg.txt");
  auto c1 = fresh_cfg(), c2 = fresh_cfg(), c3 = fresh_cfg();
  EXPECT_NE(read_image_parameters(p1.string(), c1), 0);
  EXPECT_NE(read_image_parameters(p2.string(), c2), 0);
  EXPECT_NE(read_image_parameters(p3.string(), c3), 0);
}

// Samples per pixel and max depth must be positive integers
TEST(ImageParams, SamplesPerPixelAndDepthMustBePositive) {
  auto p1 = write_temp_cfg("samples_per_pixel: 0\n", "spp0.txt");
  auto p2 = write_temp_cfg("max_depth: 0\n", "md0.txt");
  auto c1 = fresh_cfg(), c2 = fresh_cfg();
  EXPECT_NE(read_image_parameters(p1.string(), c1), 0);
  EXPECT_NE(read_image_parameters(p2.string(), c2), 0);
}

// Test that negative seeds return an error
TEST(ImageParams, SeedsMustBeNonNegative) {
  auto p1 = write_temp_cfg("material_rng_seed: -1\n", "seedmneg.txt");
  auto p2 = write_temp_cfg("ray_rng_seed: -5\n", "seedrneg.txt");
  auto c1 = fresh_cfg(), c2 = fresh_cfg();
  EXPECT_NE(read_image_parameters(p1.string(), c1), 0);
  EXPECT_NE(read_image_parameters(p2.string(), c2), 0);
}

// Checks if background colors are in [0,1]
TEST(ImageParams, BackgroundColorsAreInUnitInterval) {
  auto p1 = write_temp_cfg("background_dark_color: -0.1 0 0\n", "bdc_low.txt");
  auto p2 = write_temp_cfg("background_dark_color: 0 0 1.1\n", "bdc_high.txt");
  auto p3 = write_temp_cfg("background_light_color: 0 2 0\n", "blc_high.txt");
  auto c1 = fresh_cfg(), c2 = fresh_cfg(), c3 = fresh_cfg();
  EXPECT_NE(read_image_parameters(p1.string(), c1), 0);
  EXPECT_NE(read_image_parameters(p2.string(), c2), 0);
  EXPECT_NE(read_image_parameters(p3.string(), c3), 0);
}

// Test in which gamma is a non-numeric value
TEST(ImageParams, GammaMustBeNumeric) {
  auto p   = write_temp_cfg("gamma: hola\n", "bad_gamma.txt");
  auto cfg = fresh_cfg();
  EXPECT_NE(read_image_parameters(p.string(), cfg), 0);
}

// Test that camera vectors require exactly three values
TEST(ImageParams, CameraVectorsRequireThreeValues) {
  auto p1 = write_temp_cfg("camera_position: 0 1\n", "pos2.txt");
  auto p2 = write_temp_cfg("camera_target: 0 1\n", "tgt2.txt");
  auto p3 = write_temp_cfg("camera_north: 0 1\n", "nrt2.txt");
  auto c1 = fresh_cfg(), c2 = fresh_cfg(), c3 = fresh_cfg();
  EXPECT_NE(read_image_parameters(p1.string(), c1), 0);
  EXPECT_NE(read_image_parameters(p2.string(), c2), 0);
  EXPECT_NE(read_image_parameters(p3.string(), c3), 0);
}

// Test for malformed key, colon is missing
TEST(ImageParams, MalformedKeyMissingColon) {
  auto p   = write_temp_cfg("image_width 800\n", "missing_colon.txt");
  auto cfg = fresh_cfg();
  EXPECT_NE(read_image_parameters(p.string(), cfg), 0);
}

// Test for unknown key in the configuration file
TEST(ImageParams, UnknownKey) {
  auto p   = write_temp_cfg("unknown_thing: 1 2 3\n", "unknown.txt");
  auto cfg = fresh_cfg();
  EXPECT_NE(read_image_parameters(p.string(), cfg), 0);
}

// Test that extra data after a value triggers an error
TEST(ImageParams, ExtraDataAfterValueTriggersError) {
  auto p1 = write_temp_cfg("image_width: 800 EXTRA\n", "extra1.txt");
  auto p2 = write_temp_cfg("aspect_ratio: 16 9 EXTRA\n", "extra2.txt");
  auto p3 = write_temp_cfg("camera_position: 0 0 0 EXTRA\n", "extra3.txt");
  auto c1 = fresh_cfg(), c2 = fresh_cfg(), c3 = fresh_cfg();
  EXPECT_NE(read_image_parameters(p1.string(), c1), 0);
  EXPECT_NE(read_image_parameters(p2.string(), c2), 0);
  EXPECT_NE(read_image_parameters(p3.string(), c3), 0);
}

// Test that a blank line is ignored without throwing anerror
TEST(ImageParams, IgnoresEmptyLines) {
  std::string const cfg_txt =
      R"(

      image_width: 640

      aspect_ratio: 4 3

      )";
  auto p   = write_temp_cfg(cfg_txt, "blanks_ok.txt");
  auto cfg = fresh_cfg();
  EXPECT_EQ(read_image_parameters(p.string(), cfg), 0);
  EXPECT_EQ(cfg.image_width, 640);
  EXPECT_EQ(cfg.aspect_ratio[0], 4);
  EXPECT_EQ(cfg.aspect_ratio[1], 3);
}

// Test that unspecified keys keep their previous value
TEST(ImageParams, UnspecifiedKeysKeepDefaults) {
  // Start from a configuration with known values
  RenderConfiguration cfg{};
  cfg.aspect_ratio[0] = 4;
  cfg.aspect_ratio[1] = 3;
  cfg.gamma           = 1.8;
  cfg.field_of_view   = 45.0;

  // Keep a copy of the initial configuration
  RenderConfiguration cfg_before = cfg;

  // Config file that only overrides image_width
  auto p = write_temp_cfg("image_width: 100\n", "only_width.txt");

  ASSERT_EQ(read_image_parameters(p.string(), cfg), 0);

  // The key in the file must be updated
  EXPECT_EQ(cfg.image_width, 100);

  // Other keys that are not mentioned must keep their previous value
  EXPECT_EQ(cfg.aspect_ratio[0], cfg_before.aspect_ratio[0]);
  EXPECT_EQ(cfg.aspect_ratio[1], cfg_before.aspect_ratio[1]);
  EXPECT_DOUBLE_EQ(cfg.gamma, cfg_before.gamma);
  EXPECT_DOUBLE_EQ(cfg.field_of_view, cfg_before.field_of_view);
}
