#ifndef RENDER_VIEWPOINT_HPP
#define RENDER_VIEWPOINT_HPP

#include "image_generation_read.hpp"
#include "ray.hpp"
#include "vector.hpp"
#include <cmath>
// #include <cstdint>
#include <random>

namespace render {

  class Viewpoint {
  public:
    // We get these parameters from the image parameters file.
    Vector position;
    Vector target;
    Vector north;
    int image_width;
    int image_height{0};
    double fov;

    // Projection window parameters -> we obtain them by operating with the gotten parameters
    Vector vf;       // focal Vector
    double df{0.0};  // focal distance
    double hp{0.0};  // projection window height
    Vector u, v;     // unit vectors
    Vector ph, pv;   // horizontal and vertical vectors
    Vector dx, dy;
    Vector origin;

    // --- Random generator ---
    mutable std::mt19937_64 rng;
    mutable std::uniform_real_distribution<double> dist{-0.5, 0.5};

    // --- Constructor ---
    explicit Viewpoint(RenderConfiguration const & config);

    // --- Methods ---
    [[nodiscard]] double random_offset() const;
    [[nodiscard]] Ray generate_ray(int f, int c) const;
    [[nodiscard]] Vector sample_pixel(int f, int c, RenderConfiguration const & config) const;

  private:
    void compute_window(RenderConfiguration const & config);
  };

}  // namespace render

#endif  // RENDER_VIEWPOINT_HPP
