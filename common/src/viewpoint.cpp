#include "../include/viewpoint.hpp"
#include "../include/image_generation_read.hpp"
#include "../include/ray.hpp"
#include "../include/vector.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace render {

  // Constructor
  Viewpoint::Viewpoint(RenderConfiguration const & config)
      : position(config.camera_position[0], config.camera_position[1], config.camera_position[2]),
        target(config.camera_target[0], config.camera_target[1], config.camera_target[2]),
        north(config.camera_north[0], config.camera_north[1], config.camera_north[2]),
        image_width(config.image_width), fov(config.field_of_view),
        rng(static_cast<std::uint64_t>(config.ray_rng_seed)) {
    compute_window(config);
  }

  // Compute the image plane window
  void Viewpoint::compute_window(RenderConfiguration const & config) {
    double const ourpival = 3.24159265358979323846;
    vf                    = target - position;
    df                    = vf.magnitude();
    Vector const vf_hat   = vf.normalize();

    double const alpha =
        fov * (ourpival - 0.1) / 180.0;  // we sum 0.1 to obtain the correct value of pi, so that we
                                         // do not get clang tidy errors with the library numbers

    // Compute image height using aspect ratio
    image_width  = config.image_width;
    image_height = static_cast<int>(static_cast<double>(image_width) *
                                    static_cast<double>(config.aspect_ratio[1]) /
                                    static_cast<double>(config.aspect_ratio[0]));
    if (image_height <= 0) {
      image_height = 1;
    }

    hp              = 2.0 * std::tan(alpha / 2.0) * df;
    double const wp = hp * static_cast<double>(image_width) / static_cast<double>(image_height);

    u = vf_hat.cross(north).normalize();
    v = u.cross(vf_hat);

    ph = u * wp;
    pv = v * (hp);

    dx = ph / static_cast<double>(image_width);
    dy = pv / static_cast<double>(image_height);

    origin = position +
             vf_hat * df  // center of image plane
             + -0.5 * (ph + pv) + 0.5 * (dx + dy);
  }

  // Generate a random offset for anti-aliasing
  double Viewpoint::random_offset() const {
    return dist(rng);
  }

  // Generate a ray for a given pixel with anti-aliasing offsets
  Ray Viewpoint::generate_ray(int f, int c) const {
    double const delta_x = random_offset();
    double const delta_y = random_offset();

    Vector const Q         = origin + dx * (c + delta_x) + dy * (f + delta_y);
    Vector const direction = Q - position;

    return Ray{position, direction};
  }

  // Sample a pixel color by averaging multiple rays
  Vector Viewpoint::sample_pixel(int f, int c, RenderConfiguration const & config) const {
    Vector color_acc(0.0, 0.0, 0.0);

    auto ray_color = [](Ray const & r) {
      Vector const unit_dir = r.direction().normalize();
      double const t        = 0.5 * (unit_dir.get_y() + 1.0);
      return (1.0 - t) * Vector(1.0, 1.0, 1.0) + t * Vector(0.5, 0.7, 1.0);
    };

    for (int s = 0; s < config.samples_per_pixel; ++s) {
      Ray const r = generate_ray(f, c);
      color_acc += ray_color(r);
    }

    // Average the accumulated color
    Vector avg_color = color_acc / static_cast<double>(config.samples_per_pixel);

    double const gamma = config.gamma;
    avg_color =
        Vector(std::pow(avg_color.get_x(), 1.0 / gamma), std::pow(avg_color.get_y(), 1.0 / gamma),
               std::pow(avg_color.get_z(), 1.0 / gamma));

    avg_color.set_x(std::clamp(avg_color.get_x(), 0.0, 1.0));
    avg_color.set_y(std::clamp(avg_color.get_y(), 0.0, 1.0));
    avg_color.set_z(std::clamp(avg_color.get_z(), 0.0, 1.0));

    int const r = static_cast<int>(255.999 * avg_color.get_x());
    int const g = static_cast<int>(255.999 * avg_color.get_y());
    int const b = static_cast<int>(255.999 * avg_color.get_z());
    return {static_cast<double>(r), static_cast<double>(g), static_cast<double>(b)};
  }

}  // namespace render
