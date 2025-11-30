#ifndef RENDER_VIEWPOINT_HPP
#define RENDER_VIEWPOINT_HPP

#include "image_generation_read.hpp"
#include "ray.hpp"
#include "vector.hpp"
#include <cmath>
#include <random>

namespace render {

  /// Camera model used to generate primary rays and sample pixels.
  ///
  /// It is built from the RenderConfiguration and precomputes the image plane window.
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

    // Random number generator
    mutable std::mt19937_64 rng;
    mutable std::uniform_real_distribution<double> dist{-0.5, 0.5};

    /// Constructs a camera from the high-level render configuration.
    ///
    /// This precomputes the image plane window and any auxiliary values
    /// required to generate primary rays.
    explicit Viewpoint(RenderConfiguration const & config);

    /// Returns a small random offset used for anti-aliasing within a pixel.
    [[nodiscard]] double random_offset() const;

    /// Generates a primary ray for the given pixel coordinates.
    ///
    /// \param f Row index of the pixel.
    /// \param c Column index of the pixel.
    /// \return Ray starting at the camera and going through the pixel center (plus jitter).
    [[nodiscard]] Ray generate_ray(int f, int c) const;

    /// Samples the color of a pixel by averaging multiple primary rays.
    ///
    /// \param f      Row index of the pixel.
    /// \param c      Column index of the pixel.
    /// \param config Global render configuration (used for sampling parameters).
    /// \return RGB color in [0,1] for that pixel.
    [[nodiscard]] Vector sample_pixel(int f, int c, RenderConfiguration const & config) const;

  private:
    /// Computes the camera window on the image plane from the configuration parameters.
    void compute_window(RenderConfiguration const & config);
  };

}  // namespace render

#endif  // RENDER_VIEWPOINT_HPP
