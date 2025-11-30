#ifndef RENDER_COLOR_CONTRIBUTION_HPP
#define RENDER_COLOR_CONTRIBUTION_HPP

#include "ray.hpp"
#include "scene_descriptor_read.hpp"
#include "vector.hpp"
#include <random>

namespace render {

  /// Computes the color contribution of a ray by tracing it through the scene.
  ///
  /// \param ray   Ray being cast into the scene.
  /// \param scene Scene containing all objects and materials.
  /// \param depth Remaining recursion depth (maximum number of bounces).
  /// \return RGB color in [0,1] corresponding to the radiance along the ray.
  Vector ray_color(Ray const & ray, SceneData const & scene, int depth);

  /// Samples a random point inside the unit sphere using the given RNG.
  ///
  /// Useful for diffuse scattering directions.
  Vector random_in_unit_sphere(std::mt19937_64 & rng);
  /// Reflects a vector around a surface normal.
  ///
  /// \param v Incident vector.
  /// \param n Surface normal (assumed to be normalized).
  /// \return Reflected vector.
  Vector reflect(Vector const & v, Vector const & n);

  /// Refracts a vector through a surface with a given ratio of indices of refraction.
  ///
  /// \param uv Unit direction vector of the incident ray.
  /// \param n Surface normal (assumed to be normalized).
  /// \param eta_ratio Ratio of indices of refraction (eta_in / eta_out).
  /// \return Refracted direction vector.
  Vector refract(Vector const & uv, Vector const & n, double eta_ratio);

  /// Returns a random unit-length direction in the hemisphere.
  ///
  /// Typically used to jitter the camera ray direction.
  Vector unit_dir();

  /// Returns the background "dark" color used for the gradient sky.
  Vector color_dark();

  /// Returns the background "light" color used for the gradient sky.
  Vector color_light();

}  // namespace render

#endif  // RENDER_COLOR_CONTRIBUTION_HPP
