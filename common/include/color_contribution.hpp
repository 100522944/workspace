#ifndef RENDER_COLOR_CONTRIBUTION_HPP
#define RENDER_COLOR_CONTRIBUTION_HPP

#include "ray.hpp"
#include "scene_descriptor_read.hpp"
#include "vector.hpp"
#include <random>

// #include "ray_intersection.hpp"
// #include "material.hpp"

namespace render {

  // Computes the color contribution of a ray when intersecting with the scene.
  // ray Ray being cast into the scene.
  // scene Scene containing all objects and materials.
  // depth Remaining number of ray bounces.
  // return Vector RGB color in [0,1].

  Vector ray_color(Ray const & ray, SceneData const & scene, int depth);
  Vector random_in_unit_sphere(mt19937_64 & rng);
  Vector reflect(Vector const & v, Vector const & n);
  Vector refract(Vector const & uv, Vector const & n, double eta_ratio);
  Vector unit_dir();
  Vector color_dark();
  Vector color_light();

}  // namespace render

#endif  // RENDER_COLOR_CONTRIBUTION_HPP
