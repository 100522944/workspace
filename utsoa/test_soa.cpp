// utsoa/test_soa.cpp

#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "../common/include/render_core.hpp"  // declaration of render_soa_core

namespace {

  // Helper class to capture output from std::cerr
  class CaptureStderr {
  public:
    CaptureStderr() : old_buf_(std::cerr.rdbuf()) { std::cerr.rdbuf(buffer_.rdbuf()); }

    ~CaptureStderr() { std::cerr.rdbuf(old_buf_); }

    CaptureStderr(CaptureStderr const &)             = delete;
    CaptureStderr & operator=(CaptureStderr const &) = delete;
    CaptureStderr(CaptureStderr &&)                  = delete;
    CaptureStderr & operator=(CaptureStderr &&)      = delete;

    std::string GetString() { return buffer_.str(); }

  private:
    std::stringstream buffer_;
    std::streambuf * old_buf_;
  };

  // Helper class to capture output from std::cout
  class CaptureStdout {
  public:
    CaptureStdout() : old_buf_(std::cout.rdbuf()) { std::cout.rdbuf(buffer_.rdbuf()); }

    ~CaptureStdout() { std::cout.rdbuf(old_buf_); }

    CaptureStdout(CaptureStdout const &)             = delete;
    CaptureStdout & operator=(CaptureStdout const &) = delete;
    CaptureStdout(CaptureStdout &&)                  = delete;
    CaptureStdout & operator=(CaptureStdout &&)      = delete;

    std::string GetString() { return buffer_.str(); }

  private:
    std::stringstream buffer_;
    std::streambuf * old_buf_;
  };

  // Write a config file in the current directory and return its filename.
  std::string write_temp_cfg(std::string const & content, char const * name) {
    std::ofstream ofs(name);
    ofs << content;
    return {name};
  }

  // Write a scene file in the current directory and return its filename.
  std::string write_temp_scene(std::string const & content, char const * name) {
    std::ofstream ofs(name);
    ofs << content;
    return {name};
  }

}  // namespace

// Test fixture
class RenderSOATest : public ::testing::Test { };

// -----------------------------------------------------------------------------
// Argument count handling
// -----------------------------------------------------------------------------

// Simulates 1 argument: only the program name.
TEST_F(RenderSOATest, PrintsUsageOnInvalidArgCount_1) {
  std::vector<std::string> const args = {"./render_soa"};

  CaptureStderr capture;
  int const result         = render_soa_core(args);
  std::string const output = capture.GetString();

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Usage:"), std::string::npos);
  EXPECT_NE(output.find("<config.txt> <scene.txt> <output.ppm>"), std::string::npos);
}

// Simulates 2 arguments: program name + one extra (still invalid).
TEST_F(RenderSOATest, PrintsUsageOnInvalidArgCount_2) {
  std::vector<std::string> const args = {"./render_soa", "config.txt"};

  CaptureStderr capture;
  int const result         = render_soa_core(args);
  std::string const output = capture.GetString();

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Usage:"), std::string::npos);
}

// Simulates 5 arguments: too many.
TEST_F(RenderSOATest, PrintsUsageOnInvalidArgCount_5) {
  std::vector<std::string> const args = {"./render_soa", "config.txt", "scene.txt", "output.ppm",
                                         "extra-arg"};

  CaptureStderr capture;
  int const result         = render_soa_core(args);
  std::string const output = capture.GetString();

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Usage:"), std::string::npos);
}

// -----------------------------------------------------------------------------
// Config read error handling
// -----------------------------------------------------------------------------

TEST_F(RenderSOATest, ReportsConfigReadErrorWhenPathsAreUnusable) {
  std::vector<std::string> const args = {"./render_soa", "this/path/does/not/exist.txt",
                                         "scene.txt", "output.ppm"};

  CaptureStderr capture;
  int const result         = render_soa_core(args);
  std::string const output = capture.GetString();

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Error: failed to read render configuration file"), std::string::npos);
}

// -----------------------------------------------------------------------------
// Scene read error handling
// -----------------------------------------------------------------------------

TEST_F(RenderSOATest, ThrowsWhenSceneFileCannotBeOpened) {
  // Small but valid config
  std::string const cfg_txt = "aspect_ratio: 16 9\n"
                              "image_width: 64\n"
                              "gamma: 2.2\n"
                              "camera_position: 0 1 5\n"
                              "camera_target: 0 0 0\n"
                              "camera_north: 0 1 0\n"
                              "field_of_view: 60\n"
                              "samples_per_pixel: 1\n"
                              "max_depth: 1\n"
                              "material_rng_seed: 42\n"
                              "ray_rng_seed: 7\n"
                              "background_dark_color: 0.1 0.2 0.3\n"
                              "background_light_color: 0.8 0.9 1.0\n";

  // Write config file in current directory
  std::string const cfg_file = write_temp_cfg(cfg_txt, "soa_valid_cfg_missing_scene.txt");

  // Intentionally do NOT create the scene file
  std::string const scene_file = "soa_nonexistent_scene.txt";

  // Output file name (won't be created because scene fails)
  std::string const out_file = "soa_out_missing_scene.ppm";

  std::vector<std::string> const args = {"./render_soa", cfg_file, scene_file, out_file};

  EXPECT_THROW(render_soa_core(args), std::runtime_error);

  // Clean up CFG file
  (void) std::remove(cfg_file.c_str());
}

// -----------------------------------------------------------------------------
// Full happy path: valid config + scene -> PPM created
// -----------------------------------------------------------------------------

TEST_F(RenderSOATest, SuccessfulRunCreatesPPMFile) {
  // Small but valid config
  std::string const cfg_txt = "aspect_ratio: 1 1\n"
                              "image_width: 8\n"
                              "gamma: 2.2\n"
                              "camera_position: 0 0 5\n"
                              "camera_target: 0 0 0\n"
                              "camera_north: 0 1 0\n"
                              "field_of_view: 60\n"
                              "samples_per_pixel: 1\n"
                              "max_depth: 1\n"
                              "material_rng_seed: 42\n"
                              "ray_rng_seed: 7\n"
                              "background_dark_color: 0.1 0.2 0.3\n"
                              "background_light_color: 0.8 0.9 1.0\n";

  // Minimal valid scene: one matte material and one sphere
  std::string const scene_txt = "matte: red 1 0 0\n"
                                "sphere: 0 0 -3 1 red\n";

  // File names in the current directory
  std::string const cfg_file   = write_temp_cfg(cfg_txt, "soa_valid_cfg_run.txt");
  std::string const scene_file = write_temp_scene(scene_txt, "soa_valid_scene_run.txt");
  std::string const out_file   = "soa_out_valid_run.ppm";

  // Remove any leftover output from previous runs
  (void) std::remove(out_file.c_str());

  std::vector<std::string> const args = {"./render_soa", cfg_file, scene_file, out_file};

  CaptureStdout capture;
  int const result         = render_soa_core(args);
  std::string const output = capture.GetString();

  // Should succeed
  EXPECT_EQ(result, 0);

  // Should have printed the success message
  EXPECT_NE(output.find("Rendering completed successfully"), std::string::npos);

  // Check that the output file exists and is not empty
  std::ifstream in(out_file);
  ASSERT_TRUE(in.is_open());

  // Read first token for PPM magic ("P3")
  std::string magic;
  in >> magic;
  EXPECT_EQ(magic, "P3");

  // Check that there's at least some data after the header
  in.seekg(0, std::ios::end);
  auto const size = in.tellg();
  EXPECT_GT(size, 0);

  in.close();

  // Clean up files
  (void) std::remove(cfg_file.c_str());
  (void) std::remove(scene_file.c_str());
  (void) std::remove(out_file.c_str());
}
