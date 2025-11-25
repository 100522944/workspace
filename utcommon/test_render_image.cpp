// utcommon/test_render_image.cpp
#include "../common/include/image_generation_read.hpp"
#include "../common/include/render_image.hpp"
#include "../common/include/scene_descriptor_read.hpp"
#include "../common/include/viewpoint.hpp"
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <sstream>
#include <string>
#include <thread>

namespace fs = std::filesystem;
using namespace render;

namespace {

  // nombre de archivo temporal único con .ppm
  fs::path temp_ppm_path(std::string const & prefix) {
    auto ts    = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    fs::path p = fs::temp_directory_path() / (prefix + "_" + ts + ".ppm");
    return p;
  }

  // --- BUG 1 FIX ---
  // The 'if (!only_ws)' check has been moved *after* the 'for' loop.
  std::string read_non_empty_line(std::ifstream & f) {
    std::string line;
    while (std::getline(f, line)) {
      bool only_ws = true;
      for (char const ch : line) {
        if (!static_cast<bool>(std::isspace(static_cast<unsigned char>(ch)))) {
          only_ws = false;
          break;
        }
      }
      // This 'if' is now in the correct place, after the loop.
      if (!only_ws) {
        return line;
      }
    }
    return {};
  }

  RenderConfiguration small_config(int width = 8, int spp = 1, int max_depth = 1,
                                   double gamma = 1.0) {
    RenderConfiguration cfg;
    cfg.image_width       = width;
    cfg.aspect_ratio[0]   = 1;  // ancho
    cfg.aspect_ratio[1]   = 1;  // alto -> imagen cuadrada
    cfg.samples_per_pixel = spp;
    cfg.max_depth         = max_depth;
    cfg.gamma             = gamma;
    return cfg;
  }

  SceneData empty_scene() {
    SceneData s;
    return s;
  }

  void expect_ppm_header_ok(fs::path const & file, int expected_w, int expected_h) {
    ASSERT_TRUE(fs::exists(file)) << "No existe el archivo: " << file.string();
    ASSERT_GT(fs::file_size(file), 0U) << "PPM vacío";

    std::ifstream in(file);
    ASSERT_TRUE(in.is_open()) << "No se pudo abrir el PPM para lectura";

    std::string const line1 = read_non_empty_line(in);
    EXPECT_EQ(line1, "P3");

    std::string const line2 = read_non_empty_line(in);
    int w = -1, h = -1;
    {
      std::istringstream iss(line2);
      iss >> w >> h;
    }
    EXPECT_EQ(w, expected_w);
    EXPECT_EQ(h, expected_h);

    std::string const line3 = read_non_empty_line(in);
    EXPECT_EQ(line3, "255");
  }

}  // namespace

TEST(RenderImageAOS, WritesValidPPMHeaderAndFile) {
  auto cfg   = small_config(/*width=*/8, /*spp=*/1, /*max_depth=*/1, /*gamma=*/1.0);
  auto scene = empty_scene();

  Viewpoint const cam(cfg);

  int const expected_w = cfg.image_width;
  int const expected_h = cam.image_height;  // Access public member

  auto out = temp_ppm_path("aos_test");
  ASSERT_NO_THROW({ render_image_aos(scene, cfg, cam, out.string()); });

  // --- BUG 2 FIX ---
  // Wait 50ms for the filesystem to catch up.
  std::this_thread::sleep_for(std::chrono::milliseconds(50));

  expect_ppm_header_ok(out, expected_w, expected_h);
  EXPECT_GT(fs::file_size(out), 20U);

  fs::remove(out);
}

TEST(RenderImageSOA, WritesValidPPMHeaderAndFile) {
  auto cfg   = small_config(/*width=*/8, /*spp=*/1, /*max_depth=*/1, /*gamma=*/1.0);
  auto scene = empty_scene();

  Viewpoint const cam(cfg);

  int const expected_w = cfg.image_width;
  int const expected_h = cam.image_height;  // Access public member

  auto out = temp_ppm_path("soa_test");
  ASSERT_NO_THROW({ render_image_soa(scene, cfg, cam, out.string()); });

  // --- BUG 2 FIX ---
  // Wait 50ms for the filesystem to catch up.
  std::this_thread::sleep_for(std::chrono::milliseconds(50));

  expect_ppm_header_ok(out, expected_w, expected_h);
  EXPECT_GT(fs::file_size(out), 20U);

  fs::remove(out);
}
