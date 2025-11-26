#include "../include/ray_intersection.hpp"
#include "../include/cylinder.hpp"
#include "../include/ray.hpp"
#include "../include/scene_descriptor_read.hpp"
#include "../include/sphere.hpp"
#include "../include/vector.hpp"
// #include "../include/viewpoint.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
using namespace std;

namespace render {

  // Intersection with the sphere
  double obtain_discriminant_Sphere(Ray const & ray, Sphere const & sphere) {
    Vector const rc = ray.origin() - sphere.get_center();

    // Calculate a, b and c coefficients
    double const rad = sphere.get_radius();
    double const a   = ray.direction().dot(ray.direction());
    double const b   = 2.0 * rc.dot(ray.direction());
    double const c   = rc.dot(rc) - rad * rad;

    return b * b - 4.0 * a * c;  // discriminant
  }

  double evaluate_discriminant_Sphere(Ray const & ray, Sphere const & sphere) {
    double const discriminant = obtain_discriminant_Sphere(ray, sphere);
    if (discriminant < 0.0) {
      return -1.0;
    }

    Vector const rc = ray.origin() - sphere.get_center();
    double const a  = ray.direction().dot(ray.direction());
    double const b  = 2.0 * rc.dot(ray.direction());

    // Tolerancia estricta de 1e-3 según PDF sección 3.4
    double const tolerance = 1e-3;

    if (discriminant == 0) {
      double const t = -b / (2.0 * a);
      return (t > tolerance) ? t : -1.0;
    }

    double const sqrt_discriminant = sqrt(discriminant);
    double const t1                = (-b - sqrt_discriminant) / (2.0 * a);
    double const t2                = (-b + sqrt_discriminant) / (2.0 * a);

    // Lógica corregida:
    if (t1 > tolerance and t2 > tolerance) {
      return min(t1, t2);
    }
    if (t1 > tolerance) {
      return t1;
    }
    if (t2 > tolerance) {
      return t2;
    }

    return -1.0;
  }

  namespace {

    // Evaluates the discriminant and returns the distance t (λ) to the closest point.
    // Returns: t value ≥ 0 if there is an intersection, -1.0
    double evaluate_discriminant_Cylinder(Ray const & ray, Cylinder const & cylinder) {
      Vector const rc      = ray.origin() - cylinder.get_center();
      Vector const a_hat   = cylinder.get_axis().normalize();
      Vector const dr_perp = ray.direction() - (ray.direction().dot(a_hat)) * a_hat;
      Vector const rc_perp = rc - (rc.dot(a_hat)) * a_hat;
      double const a       = dr_perp.dot(dr_perp);
      // Si el rayo es paralelo al eje, 'a' es 0. No hay intersección lateral posible.
      if (fabs(a) < 1e-8) {
        return -1.0;
      }
      double const b = 2.0 * rc_perp.dot(dr_perp);
      double const c = rc_perp.dot(rc_perp) - cylinder.get_radius() * cylinder.get_radius();
      double const discriminant = b * b - 4.0 * a * c;
      if (discriminant < 0.0) {
        return -1.0;
      }
      double const sqrt_disc = sqrt(discriminant);
      double const t1        = (-b - sqrt_disc) / (2.0 * a);
      double const t2        = (-b + sqrt_disc) / (2.0 * a);
      double const h_half    = cylinder.get_axis().magnitude() / 2.0;
      double const tolerance = 1e-3;  // Según PDF 3.4
      auto is_valid          = [&](double t) {
        if (t < tolerance) {
          return false;
        }
        Vector const I    = ray.origin() + ray.direction() * t;
        double const dist = (I - cylinder.get_center()).dot(a_hat);
        return fabs(dist) <= h_half;
      };
      if (is_valid(t1)) {
        if (is_valid(t2) and t2 < t1) {
          return t2;
        }
        return t1;
      }
      if (is_valid(t2)) {
        return t2;
      }

      return -1.0;
    }

    // Calculate the orientation of the ray direction vector with respect to the normal at the
    // point (outward or inward)
    /*Vector orientation(Vector const & dr, Vector const & dn) {
      double const orientation = dr.dot(dn);
      if (orientation < 0) {
        return dn;  // outward
      }
      return dn * -1.0;  // inward
    }*/

  }  // anonymous namespace

  // Calculates the intersection of the ray with the lateral surface of the cylinder. Value of t > 0
  // if there is an intersection; -1.0 if there is no intersection
  double cylinder_lateral_intersection(Ray const & ray, Cylinder const & cylinder) {
    double const t = evaluate_discriminant_Cylinder(ray, cylinder);
    return t;
  }

  // Calculates the intersection of the ray with a base of the cylinder. upper true for the upper
  // base, false for the lower base. Value of t > 0 if there is an intersection; -1.0 if there is no
  // intersection
  // Calculates the intersection of the ray with a base of the cylinder.
  double cylinder_base_intersection(Ray const & ray, Cylinder const & cylinder, bool upper) {
    Vector const a_hat  = cylinder.get_axis().normalize();
    double const h_half = cylinder.get_axis().magnitude() / 2.0;

    // P = Centro de la tapa
    Vector const P = cylinder.get_center() + (upper ? 1.0 : -1.0) * h_half * a_hat;
    Vector const n = (upper ? a_hat : a_hat * -1.0);

    double const denom = ray.direction().dot(n);

    if (fabs(denom) < 1e-8) {
      return -1.0;
    }

    double const t = (P - ray.origin()).dot(n) / denom;

    // Tolerancia del PDF (NO LA TOCAMOS)
    if (t < 1e-3) {
      return -1.0;
    }

    Vector const I        = (ray.origin() + ray.direction() * t);
    Vector const v_radius = I - P;

    // Usamos 2e-3 para asegurar que coincide con el offset del rayo y sella el borde
    double const expanded_radius = cylinder.get_radius();
    double const r_sq            = expanded_radius * expanded_radius;

    // Si la distancia al cuadrado es mayor que el radio EXPANDIDO al cuadrado
    if (v_radius.dot(v_radius) > r_sq) {
      return -1.0;
    }

    return t;
  }

  Vector normal_cylinder(Vector const & point, Cylinder const & cylinder) {
    Vector const a_hat = cylinder.get_axis().normalize();  // Unit vector along the cylinder axis
    Vector const v     = point - cylinder.get_center();    // Vector from cylinder center to point
    Vector const n     = v - (v.dot(a_hat)) * a_hat;       // Perpendicular component to the axis
    return n.normalize();                                  // Normalized normal vector
  }

  namespace {

    // Intersect ray with all spheres in the scene
    // Intersect ray with all spheres in the scene
    bool intersect_spheres(Ray const & ray, SceneData const & scene, Intersection & hit,
                           double & closest_t) {
      bool found = false;
      for (auto const & s : scene.spheres) {
        double const t = evaluate_discriminant_Sphere(ray, s);
        // Nota: evaluate_discriminant_Sphere ya maneja la tolerancia 1e-3
        if (t > 0.0 and t < closest_t) {
          closest_t = t;
          hit.t     = t;
          hit.point = ray.origin() + ray.direction() * t;

          // Calcular normal geométrica (siempre hacia afuera del centro)
          Vector const geometric_normal = (hit.point - s.get_center()).normalize();

          // CORRECCIÓN VITAL: Determinar si entramos o salimos ANTES de invertir la normal
          // Si el rayo y la normal se oponen (dot < 0), estamos entrando (front_face = true)
          hit.front_face = ray.direction().dot(geometric_normal) < 0;

          // Orientar la normal siempre contra el rayo (según PDF 3.4.1)
          hit.normal = hit.front_face ? geometric_normal : geometric_normal * -1.0;

          hit.material = s.get_material();
          found        = true;
        }
      }
      return found;
    }

    // Intersect ray with all cylinders in the scene
    bool intersect_cylinders(Ray const & ray, SceneData const & scene, Intersection & hit,
                             double & closest_t) {
      bool found = false;
      for (auto const & c : scene.cylinders) {
        double const t_l = cylinder_lateral_intersection(ray, c);
        double const t_t = cylinder_base_intersection(ray, c, true);
        double const t_b = cylinder_base_intersection(ray, c, false);
        double t_best    = -1.0;
        int face         = -1;  // 0: Lat, 1: Top, 2: Bot
        // Lógica robusta de selección de cara
        if (t_l > 0.0) {
          t_best = t_l;
          face   = 0;
        }
        if (t_t > 0.0 and (t_best < 0.0 or t_t < t_best)) {
          t_best = t_t;
          face   = 1;
        }
        if (t_b > 0.0 and (t_best < 0.0 or t_b < t_best)) {
          t_best = t_b;
          face   = 2;
        }
        if (t_best > 0.0 and t_best < closest_t) {
          closest_t         = t_best;
          hit.t             = t_best;
          found             = true;
          hit.point         = ray.origin() + ray.direction() * t_best;
          hit.material      = c.get_material();
          Vector const axis = c.get_axis().normalize();
          // 1. Calcular normal geométrica según la cara
          Vector geom_normal = (face == 0) ? normal_cylinder(hit.point, c) : axis;
          if (face == 2) {
            geom_normal = axis * -1.0;
          }  // Bottom apunta abajo
          // 2. CORRECCIÓN VITAL: Determinar front_face ANTES de voltear
          hit.front_face = ray.direction().dot(geom_normal) < 0;
          // 3. Orientar normal contra el rayo
          hit.normal = hit.front_face ? geom_normal : geom_normal * -1.0;
        }
      }
      return found;
    }

  }  // namespace

  // Check ray intersection with all objects in the scene using helper functions defined above
  bool intersect_scene(Ray const & ray, SceneData const & scene, Intersection & hit) {
    bool found       = false;
    double closest_t = std::numeric_limits<double>::max();

    // check spheres
    if (intersect_spheres(ray, scene, hit, closest_t)) {
      found = true;
    }

    // check cylinders
    if (intersect_cylinders(ray, scene, hit, closest_t)) {
      found = true;
    }

    return found;
  }

}  // namespace render
