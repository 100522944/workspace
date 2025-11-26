#include "../include/color_contribution.hpp"
#include "../include/material.hpp"
#include "../include/ray.hpp"
#include "../include/ray_intersection.hpp"
#include "../include/scene_descriptor_read.hpp"
#include "../include/vector.hpp"
// #include <algorithm>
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

    // --- 3.5.1 MATTE HANDLER ---
    Vector handle_matte_material(Material const & mat, Intersection const & hit,
                                 SceneData const & scene, int depth) {
      // CAMBIO: Usamos render::rng() (tu función libre)
      Vector const random_vec = random_vector_range(render::rng(), -1.0, 1.0);
      Vector scatter_dir      = hit.normal + random_vec;

      // Check if too small [cite: 556]
      if (fabs(scatter_dir.get_x()) < 1e-8 and
          fabs(scatter_dir.get_y()) < 1e-8 and
          fabs(scatter_dir.get_z()) < 1e-8)
      {
        scatter_dir = hit.normal;
      }

      // Vector const origin_offset = hit.point + (hit.normal * 1e-3);
      Ray const scattered(hit.point, scatter_dir);

      return mat.get_reflectance().componentwise_mult(ray_color(scattered, scene, depth - 1));
    }

    // --- 3.5.2 METAL HANDLER (ESTRICTO PDF) ---
    Vector handle_metal_material(Intersection const & hit, SceneData const & scene, int depth,
                                 Ray const & ray) {
      Material const & mat = hit.material;

      Vector const d_o  = ray.direction().normalize();
      Vector const d_n  = hit.normal;
      Vector const d_r1 = reflect(d_o, d_n);

      // CAMBIO 1: Usamos la difusión completa (2.0) sin std::min.
      // Esto provoca la absorción (color oscuro) que se ve en la referencia.
      double const Phi = mat.get_diffusion().get_x();

      // CAMBIO 2: Sin bucles. Un solo intento.
      // CAMBIO 3: Usamos render::rng().
      Vector const phi = random_vector_range(render::rng(), -Phi, Phi);

      Vector const d_r = (d_r1.normalize() + phi).normalize();

      Vector const origin_offset = hit.point + (hit.normal * 1e-3);
      Ray const scattered(origin_offset, d_r);

      return mat.get_reflectance().componentwise_mult(ray_color(scattered, scene, depth - 1));
    }

    // --- 3.5.3 REFRACTIVE HANDLER ---
    // ASÍ DE CORTO QUEDARÍA CON LA NUEVA FUNCIÓN
    Vector handle_refractive_material(Intersection const & hit, SceneData const & scene, int depth,
                                      Ray const & ray) {
      Material const & mat = hit.material;
      Vector const d_o     = ray.direction().normalize();
      Vector const d_n     = hit.normal;

      // Calculamos el ratio igual que antes
      double const rho_prime =
          hit.front_face ? (1.0 / mat.get_refraction_index()) : mat.get_refraction_index();

      // ¡LA NUEVA FUNCIÓN HACE TODO EL TRABAJO SUCIO!
      // Decide ella sola si refleja (TIR) o refracta.
      Vector const d_r = refract(d_o, d_n, rho_prime);

      // El offset sigue siendo necesario (el de 0.05 que calculamos antes)
      double const offset_scale  = hit.front_face ? 1e-4 : 0.05;
      Vector const origin_offset = hit.point + (d_r.normalize() * offset_scale);

      Ray const scattered(origin_offset, d_r.normalize());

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

  // --- 3.3 COLOR CONTRIBUTION OF A RAY ---
  // Refactorizado para ser conciso y delegar en funciones auxiliares
  Vector ray_color(Ray const & ray, SceneData const & scene, int depth) {
    if (depth <= 0) {
      return {0.0, 0.0, 0.0};
    }

    Vector const unit_d_r = ray.direction().normalize();
    double const m        = (unit_d_r.get_y() + 1.0) / 2.0;

    // Calculamos el color del cielo (default)
    Vector const def = create_color_white(scene) * (1.0 - m) + create_color_black(scene) * m;

    Intersection hit;

    // 1. SI CHOCAMOS CON ALGO:
    if (intersect_scene(ray, scene, hit)) {
      switch (hit.material.get_type()) {
        case MaterialType::Matte: return handle_matte_material(hit.material, hit, scene, depth);
        case MaterialType::Metal: return handle_metal_material(hit, scene, depth, ray);
        case MaterialType::Refractive:
          return handle_refractive_material(hit, scene, depth, ray);
          // Material desconocido = Negro (o rosa error)
      }
    }

    // 2. SI NO CHOCAMOS CON NADA (o si hit es inválido):
    // Devolvemos el cielo.
    // En tu código anterior devolvías {0,0,0}, lo que pintaba el fondo de negro.
    return def;
  }

}  // namespace render
