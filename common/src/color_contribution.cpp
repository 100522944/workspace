#include "../include/color_contribution.hpp"
#include "../include/material.hpp"
#include "../include/ray.hpp"
#include "../include/ray_intersection.hpp"
#include "../include/scene_descriptor_read.hpp"
#include "../include/vector.hpp"
// include <algorithm>
#include <cmath>
#include <random>

using namespace std;

namespace render {

  Vector reflect(Vector const & v, Vector const & n) {
    return v - n * (2.0 * v.dot(n));
  }

  Vector refract(Vector const & uv, Vector const & n, double eta_ratio) {
    auto const cos_theta = fmin((uv * -1.0).dot(n), 1.0);

    Vector const r_out_perp     = (uv + n * cos_theta) * eta_ratio;
    Vector const r_out_parallel = n * -sqrt(fabs(1.0 - r_out_perp.dot(r_out_perp)));

    return r_out_perp + r_out_parallel;
  }

  namespace {

    // Helper: Generates random vector in a box (Components between min and max)
    Vector random_vector_range(mt19937_64 & rng, double min_val, double max_val) {
      std::uniform_real_distribution<double> dist(min_val, max_val);
      return {dist(rng), dist(rng), dist(rng)};
    }

    // Matte handler
    Vector handle_matte_material(Material const & mat, Intersection const & hit,
                                 SceneData const & scene, int depth) {
      Vector const random_vec = random_vector_range(render::rng(), -1.0, 1.0);
      Vector scatter_dir      = hit.normal + random_vec;

      // Check if too small
      if (fabs(scatter_dir.get_x()) < 1e-8 and
          fabs(scatter_dir.get_y()) < 1e-8 and
          fabs(scatter_dir.get_z()) < 1e-8)
      {
        scatter_dir = hit.normal;
      } else {
        scatter_dir = scatter_dir.normalize();
      }

      Vector const origin_offset = hit.point + (hit.normal * 1e-3);
      Ray const scattered(origin_offset, scatter_dir);

      return mat.get_reflectance().componentwise_mult(ray_color(scattered, scene, depth - 1));
    }

    // Metal handler
    Vector handle_metal_material(Intersection const & hit, SceneData const & scene, int depth,
                                 Ray const & ray) {
      Material const & mat = hit.material;

      Vector const d_o  = ray.direction().normalize();
      Vector const d_n  = hit.normal;
      Vector const d_r1 = reflect(d_o, d_n);

      double const Phi = mat.get_diffusion().get_x();

      Vector const phi = random_vector_range(render::rng(), -Phi, Phi);

      Vector const d_r = (d_r1.normalize() + phi).normalize();

      Vector const origin_offset = hit.point + (hit.normal * 1e-3);
      Ray const scattered(origin_offset, d_r);

      if (scattered.direction().dot(hit.normal) > 0.0) {
        return mat.get_reflectance().componentwise_mult(ray_color(scattered, scene, depth - 1));
      }
      return {0.0, 0.0, 0.0};
    }

    // Refractive handler
    Vector handle_refractive_material(Intersection const & hit, SceneData const & scene, int depth,
                                      Ray const & ray) {
      Material const & mat = hit.material;
      Vector const d_o_hat = ray.direction().normalize();
      Vector const d_n     = hit.normal;

      double const cos_theta = fmin((d_o_hat * -1.0).dot(d_n), 1.0);
      double const sin_theta = sqrt(1.0 - cos_theta * cos_theta);

      double const rho_prime =
          hit.front_face ? (1.0 / mat.get_refraction_index()) : mat.get_refraction_index();

      Vector d_r;
      if (rho_prime * sin_theta > 1.0) {
        d_r = reflect(d_o_hat, d_n);
      } else {
        Vector const u        = (d_o_hat + d_n * cos_theta) * rho_prime;
        double const mag_u_sq = u.dot(u);
        Vector const v        = d_n * (-sqrt(fabs(1.0 - mag_u_sq)));
        d_r                   = u + v;
      }

      Vector const origin_offset = hit.point + (d_r.normalize() * 1);
      Ray const scattered(origin_offset, d_r.normalize());

      // Reflectance is always (1,1,1)
      return Vector(1.0, 1.0, 1.0).componentwise_mult(ray_color(scattered, scene, depth - 1));
    }

    Vector create_color_black(SceneData const & scene) {
      return {scene.config.background_dark_color[0], scene.config.background_dark_color[1],
              scene.config.background_dark_color[2]};
    }

    Vector create_color_white(SceneData const & scene) {
      return {scene.config.background_light_color[0], scene.config.background_light_color[1],
              scene.config.background_light_color[2]};
    }

  }  // namespace

  // color contribution of a ray
  Vector ray_color(Ray const & ray, SceneData const & scene, int depth) {
    if (depth <= 0) {
      return {0.0, 0.0, 0.0};
    }

    Intersection hit;
    if (intersect_scene(ray, scene, hit)) {
      switch (hit.material.get_type()) {
        case MaterialType::Matte:      return handle_matte_material(hit.material, hit, scene, depth);
        case MaterialType::Metal:      return handle_metal_material(hit, scene, depth, ray);
        case MaterialType::Refractive: return handle_refractive_material(hit, scene, depth, ray);
        default:                       return {0.0, 0.0, 0.0};
      }
    }

    // background color
    Vector const unit_d_r = ray.direction().normalize();
    double const m        = (unit_d_r.get_y() + 1.0) / 2.0;

    return create_color_white(scene) * (1.0 - m) + create_color_black(scene) * m;
  }

}  // namespace render
