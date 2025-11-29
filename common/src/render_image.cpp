#include "../include/render_image.hpp"
#include "../include/color_contribution.hpp"
#include "../include/image_generation_read.hpp"
#include "../include/ray.hpp"
#include "../include/scene_descriptor_read.hpp"
#include "../include/vector.hpp"
#include "../include/viewpoint.hpp"
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

namespace render {
  namespace {

    // Clamp color components to [0, 1]
    double clamp(double x, double min_val = 0.0, double max_val = 1.0) {
      if (x < min_val) {
        return min_val;
      }
      if (x > max_val) {
        return max_val;
      }
      return x;
    }

    // Compute linear index for 2D pixel coordinates
    inline std::size_t idx(int width, int f, int c) {
      return static_cast<std::size_t>(f) * static_cast<std::size_t>(width) +
             static_cast<std::size_t>(c);
    }

    // Pixel index
    inline std::size_t pixel_index(int width, int f, int c) {
      return static_cast<std::size_t>(f) * static_cast<std::size_t>(width) +
             static_cast<std::size_t>(c);
    }

    // Access pixel at (f, c)
    inline Vector & pixel_at(std::vector<Vector> & img, int width, int f, int c) {
      return img[pixel_index(width, f, c)];
    }

    // Const access pixel at (f, c)
    inline Vector const & pixel_at(std::vector<Vector> const & img, int width, int f, int c) {
      return img[pixel_index(width, f, c)];
    }

    // Write the final image to a PPM file, only for aos
    void write_ppm(string const & filename, vector<Vector> const & pixels, int width, int height) {
      ofstream file(filename);
      if (!file) {
        cerr << "Error: could not open file '" << filename << "' for writing.\n";
        return;
      }

      file << "P3\n" << width << " " << height << "\n255\n";

      for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
          Vector const & c = pixel_at(pixels, width, y, x);

          int const r = static_cast<int>(255 * clamp(c.get_x()));
          int const g = static_cast<int>(255 * clamp(c.get_y()));
          int const b = static_cast<int>(255 * clamp(c.get_z()));

          file << r << " " << g << " " << b << " ";
        }
        file << "\n";
      }

      file.close();
      cout << "Image written to " << filename << '\n';
    }

    // Structure of Arrays (SOA) buffers
    struct SoaBuffers {
      std::vector<double> red;
      std::vector<double> green;
      std::vector<double> blue;
    };

    // SOA configuration
    struct SoaConfig {
      int width;
      int height;
      int samples;
      int max_depth;
      double gamma;
      string output_file;
    };

    // Initialize SOA buffers with given width and height
    SoaBuffers init_buffers(int width, int height) {
      SoaBuffers buf;
      size_t const n = static_cast<size_t>(width) * static_cast<size_t>(height);
      buf.red        = std::vector<double>(n, 0.0);
      buf.green      = std::vector<double>(n, 0.0);
      buf.blue       = std::vector<double>(n, 0.0);
      return buf;
    }

    // Main rendering loop for SOA
    void render_pixels(SceneData const & scene, Viewpoint const & camera, SoaConfig const & cfg,
                       SoaBuffers & buf) {
      // Change to try to optimize
      double const inv_gamma = 1.0 / cfg.gamma;
      for (int f = 0; f < cfg.height; ++f) {
        cerr << "\rScanline " << f + 1 << "/" << cfg.height << flush;
        for (int c = 0; c < cfg.width; ++c) {
          Vector pixel_color(0.0, 0.0, 0.0);
          for (int s = 0; s < cfg.samples; ++s) {
            Ray const ray = camera.generate_ray(f, c);
            pixel_color += ray_color(ray, scene, cfg.max_depth);
          }
          pixel_color /= static_cast<double>(cfg.samples);
          pixel_color = {
            pow(pixel_color.get_x(), inv_gamma),
            pow(pixel_color.get_y(), inv_gamma),
            pow(pixel_color.get_z(), inv_gamma),
          };
          size_t const i = idx(cfg.width, f, c);
          buf.red[i]     = clamp(pixel_color.get_x());
          buf.green[i]   = clamp(pixel_color.get_y());
          buf.blue[i]    = clamp(pixel_color.get_z());
        }
      }
      cerr << "\nRendering complete (SOA).\n";
    }

    // Write SOA buffers to PPM file
    void write_ppm_soa(SoaBuffers const & buf, SoaConfig const & cfg) {
      ofstream file(cfg.output_file);
      if (!file) {
        cerr << "Error: could not open file '" << cfg.output_file << "' for writing.\n";
        return;
      }
      file << "P3\n" << cfg.width << " " << cfg.height << "\n255\n";
      for (int y = cfg.height - 1; y >= 0; --y) {
        for (int x = 0; x < cfg.width; ++x) {
          size_t const i = idx(cfg.width, y, x);
          int const r    = static_cast<int>(255 * buf.red[i]);
          int const g    = static_cast<int>(255 * buf.green[i]);
          int const b    = static_cast<int>(255 * buf.blue[i]);
          file << r << " " << g << " " << b << " ";
        }
        file << "\n";
      }
      file.close();
      cout << "SOA image written to " << cfg.output_file << '\n';
    }

  }  // namespace

  // public definitions
  // Main rendering loop for SOA
  void render_image_soa(SceneData const & scene, RenderConfiguration const & config,
                        Viewpoint const & camera, string const & output_file) {
    SoaConfig const cfg{config.image_width, camera.image_height, config.samples_per_pixel,
                        config.max_depth,   config.gamma,        output_file};

    cout << "Rendering (SOA) " << cfg.width << "x" << cfg.height << " | Samples: " << cfg.samples
         << " | Depth: " << cfg.max_depth << '\n';

    SoaBuffers buf = init_buffers(cfg.width, cfg.height);
    render_pixels(scene, camera, cfg, buf);
    write_ppm_soa(buf, cfg);
  }

  // Main rendering loop for AOS
  void render_image_aos(SceneData const & scene, RenderConfiguration const & config,
                        Viewpoint const & camera, string const & output_filename) {
    int const width             = config.image_width;
    int const height            = camera.image_height;  // computed in compute_window()
    int const samples_per_pixel = config.samples_per_pixel;
    int const max_depth         = config.max_depth;
    double const gamma          = config.gamma;
    double const inv_gamma      = 1.0 / gamma;
    std::size_t const num_pixels =
        static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    std::vector<Vector> pixels(num_pixels);
    cout << "Rendering " << width << "x" << height << " | Samples: " << samples_per_pixel
         << " | Depth: " << max_depth << '\n';
    // Pixel rendering loop
    for (int f = 0; f < height; ++f) {
      cerr << "\rScanline " << f + 1 << "/" << height << flush;
      for (int c = 0; c < width; ++c) {
        Vector pixel_color(0.0, 0.0, 0.0);
        for (int s = 0; s < samples_per_pixel; ++s) {
          Ray const ray = camera.generate_ray(f, c);
          pixel_color += ray_color(ray, scene, max_depth);
        }
        pixel_color /= static_cast<double>(samples_per_pixel);
        pixel_color =
            Vector(pow(pixel_color.get_x(), inv_gamma), pow(pixel_color.get_y(), inv_gamma),
                   pow(pixel_color.get_z(), inv_gamma));
        pixel_at(pixels, width, f, c) = Vector(
            clamp(pixel_color.get_x()), clamp(pixel_color.get_y()), clamp(pixel_color.get_z()));
      }
    }
    cerr << "\nRendering complete.\n";
    write_ppm(output_filename, pixels, width, height);
  }

}  // namespace render
