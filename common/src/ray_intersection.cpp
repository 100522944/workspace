#include "../include/ray_intersection.hpp"
#include "../include/cylinder.hpp"
#include "../include/ray.hpp"
#include "../include/scene_descriptor_read.hpp"
#include "../include/sphere.hpp"
#include "../include/vector.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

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

  // Returns t >= 0 if there is an intersection with the sphere, -1.0 otherwise.
  double evaluate_discriminant_Sphere(Ray const & ray, Sphere const & sphere) {
    Vector const rc  = ray.origin() - sphere.get_center();
    double const rad = sphere.get_radius();

    // The ray is normalized: |D| = 1 -> a = 1
    double const b = 2.0 * rc.dot(ray.direction());
    double const c = rc.dot(rc) - rad * rad;

    double const discriminant = b * b - 4.0 * c;  // a = 1

    if (discriminant < 0.0) {
      return -1.0;
    }

    double const tolerance         = 1e-3;
    double const sqrt_discriminant = std::sqrt(discriminant);
    double const t1                = (-b - sqrt_discriminant) * 0.5;  // / (2*a) with a=1
    double const t2                = (-b + sqrt_discriminant) * 0.5;

    // Selects the closest positive t greater than the tolerance
    if (t1 > tolerance and t1 < t2) {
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
      // If the ray is parallel to the axis, 'a' is 0. No lateral intersection is possible.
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

    // P = bases center point
    Vector const P = cylinder.get_center() + (upper ? 1.0 : -1.0) * h_half * a_hat;
    Vector const n = (upper ? a_hat : a_hat * -1.0);

    double const denom = ray.direction().dot(n);

    if (fabs(denom) < 1e-8) {
      return -1.0;
    }

    double const t = (P - ray.origin()).dot(n) / denom;

    // tolerance
    if (t < 1e-3) {
      return -1.0;
    }

    Vector const I        = (ray.origin() + ray.direction() * t);
    Vector const v_radius = I - P;

    // we use 2e-3 to ensure that the ray offset coincides and it seals the border
    double const expanded_radius = cylinder.get_radius();
    double const r_sq            = expanded_radius * expanded_radius;

    // if the squared distance from the center to the intersection point is greater than radius^2,
    // there is no intersection
    if (v_radius.dot(v_radius) > r_sq) {
      return -1.0;
    }

    return t;
  }

  // Computes the normal at a point on the lateral surface of the cylinder
  Vector normal_cylinder(Vector const & point, Cylinder const & cylinder) {
    Vector const a_hat = cylinder.get_axis().normalize();  // Unit vector along the cylinder axis
    Vector const v     = point - cylinder.get_center();    // Vector from cylinder center to point
    Vector const n     = v - (v.dot(a_hat)) * a_hat;       // Perpendicular component to the axis
    return n;
  }

  namespace {

    // BVH structures and helpers
    enum class PrimitiveKind { Sphere, Cylinder };

    struct PrimitiveRef {
      PrimitiveKind kind;
      int index;
    };

    struct AABB {
      Vector min;
      Vector max;
    };

    struct BvhNode {
      AABB box{};
      int left{-1};
      int right{-1};
      int start{0};
      int count{0};
    };

    struct BvhData {
      std::vector<PrimitiveRef> prims;
      std::vector<BvhNode> nodes;
      SceneData const * scene_ptr{nullptr};
      std::size_t num_spheres{0};
      std::size_t num_cylinders{0};
      bool built{false};
    };

    struct BvhBuildContext {
      BvhData * bvh;
      SceneData const * scene;
    };

    struct BvhTraceContext {
      Ray const * ray;
      SceneData const * scene;
      BvhData const * bvh;
      Intersection * hit;
      double * closest_t;
    };

    // Create AABB for sphere and cylinder
    AABB make_sphere_box(Sphere const & s) {
      Vector const c = s.get_center();
      double const r = s.get_radius();
      return {Vector(c.get_x() - r, c.get_y() - r, c.get_z() - r),
              Vector(c.get_x() + r, c.get_y() + r, c.get_z() + r)};
    }

    // Create AABB for cylinder
    AABB make_cylinder_box(Cylinder const & c) {
      Vector const center = c.get_center();
      Vector const axis   = c.get_axis();
      double const half_h = axis.magnitude() * 0.5;
      Vector const a_hat  = axis.normalize();
      Vector const top    = center + a_hat * half_h;
      Vector const bottom = center - a_hat * half_h;
      double const r      = c.get_radius();

      double const min_x = std::min(top.get_x(), bottom.get_x()) - r;
      double const min_y = std::min(top.get_y(), bottom.get_y()) - r;
      double const min_z = std::min(top.get_z(), bottom.get_z()) - r;

      double const max_x = std::max(top.get_x(), bottom.get_x()) + r;
      double const max_y = std::max(top.get_y(), bottom.get_y()) + r;
      double const max_z = std::max(top.get_z(), bottom.get_z()) + r;

      return {Vector(min_x, min_y, min_z), Vector(max_x, max_y, max_z)};
    }

    // Get AABB for a primitive
    AABB primitive_box(PrimitiveRef const & p, SceneData const & scene) {
      if (p.kind == PrimitiveKind::Sphere) {
        Sphere const & s = scene.spheres[static_cast<std::size_t>(p.index)];
        return make_sphere_box(s);
      }
      Cylinder const & c = scene.cylinders[static_cast<std::size_t>(p.index)];
      return make_cylinder_box(c);
    }

    // Merge two AABBs into one that encompasses both
    AABB merge_boxes(AABB const & a, AABB const & b) {
      return {Vector(std::min(a.min.get_x(), b.min.get_x()), std::min(a.min.get_y(), b.min.get_y()),
                     std::min(a.min.get_z(), b.min.get_z())),
              Vector(std::max(a.max.get_x(), b.max.get_x()), std::max(a.max.get_y(), b.max.get_y()),
                     std::max(a.max.get_z(), b.max.get_z()))};
    }

    // Get the bounding box for a range of primitives
    AABB range_box(BvhBuildContext const & ctx, int start, int end) {
      PrimitiveRef const & first = ctx.bvh->prims[static_cast<std::size_t>(start)];
      AABB box                   = primitive_box(first, *ctx.scene);

      for (int i = start + 1; i < end; ++i) {
        PrimitiveRef const & p = ctx.bvh->prims[static_cast<std::size_t>(i)];
        box                    = merge_boxes(box, primitive_box(p, *ctx.scene));
      }
      return box;
    }

    // Get the center point of a primitive
    Vector primitive_center(PrimitiveRef const & p, SceneData const & scene) {
      if (p.kind == PrimitiveKind::Sphere) {
        return scene.spheres[static_cast<std::size_t>(p.index)].get_center();
      }
      return scene.cylinders[static_cast<std::size_t>(p.index)].get_center();
    }

    struct Extent {
      double x;
      double y;
      double z;
    };

    // Compute the extent of primitives along each axis
    Extent axis_extent(BvhBuildContext const & ctx, int start, int end) {
      double min_x = +1e30;
      double min_y = +1e30;
      double min_z = +1e30;
      double max_x = -1e30;
      double max_y = -1e30;
      double max_z = -1e30;

      for (int i = start; i < end; ++i) {
        PrimitiveRef const & p = ctx.bvh->prims[static_cast<std::size_t>(i)];
        Vector const c         = primitive_center(p, *ctx.scene);

        double const cx = c.get_x();
        double const cy = c.get_y();
        double const cz = c.get_z();

        min_x = std::min(min_x, cx);
        min_y = std::min(min_y, cy);
        min_z = std::min(min_z, cz);

        max_x = std::max(max_x, cx);
        max_y = std::max(max_y, cy);
        max_z = std::max(max_z, cz);
      }

      return {max_x - min_x, max_y - min_y, max_z - min_z};
    }

    // Choose the axis with the greatest extent for splitting
    int choose_split_axis(BvhBuildContext const & ctx, int start, int end) {
      Extent const ext = axis_extent(ctx, start, end);
      int axis         = 0;
      double max_e     = ext.x;

      if (ext.y > max_e) {
        axis  = 1;
        max_e = ext.y;
      }
      if (ext.z > max_e) {
        axis  = 2;
        max_e = ext.z;
      }
      return axis;
    }

    // Partition primitives around the median on the chosen axis
    int partition_prims(BvhBuildContext & ctx, int start, int end, int axis) {
      int const n   = end - start;
      int const mid = start + n / 2;

      auto center_on_axis = [&](PrimitiveRef const & p) {
        Vector const c = primitive_center(p, *ctx.scene);
        if (axis == 0) {
          return c.get_x();
        }
        if (axis == 1) {
          return c.get_y();
        }
        return c.get_z();
      };

      auto first  = ctx.bvh->prims.begin() + start;
      auto middle = ctx.bvh->prims.begin() + mid;
      auto last   = ctx.bvh->prims.begin() + end;

      std::nth_element(first, middle, last, [&](PrimitiveRef const & a, PrimitiveRef const & b) {
        return center_on_axis(a) < center_on_axis(b);
      });

      return mid;
    }

    int build_bvh_node(BvhBuildContext & ctx, int start, int end) {
      BvhNode node{};
      node.left  = -1;
      node.right = -1;
      node.start = start;
      node.count = end - start;
      node.box   = range_box(ctx, start, end);

      int const node_index = static_cast<int>(ctx.bvh->nodes.size());
      ctx.bvh->nodes.push_back(node);  // <<--- IMPORTANTE

      int const n = end - start;
      if (n <= 4) {
        return node_index;
      }

      int const axis = choose_split_axis(ctx, start, end);
      int const mid  = partition_prims(ctx, start, end, axis);

      if (mid == start or mid == end) {
        return node_index;
      }

      int const left  = build_bvh_node(ctx, start, mid);
      int const right = build_bvh_node(ctx, mid, end);

      BvhNode & stored = ctx.bvh->nodes[static_cast<std::size_t>(node_index)];
      stored.left      = left;
      stored.right     = right;
      stored.start     = -1;
      stored.count     = 0;

      return node_index;
    }

    // Build the BVH for the scene
    void build_bvh(BvhData & data, SceneData const & scene) {
      data.prims.clear();
      data.nodes.clear();

      data.scene_ptr     = &scene;
      data.num_spheres   = scene.spheres.size();
      data.num_cylinders = scene.cylinders.size();
      data.built         = true;

      for (std::size_t i = 0; i < scene.spheres.size(); ++i) {
        data.prims.push_back({PrimitiveKind::Sphere, static_cast<int>(i)});
      }
      for (std::size_t i = 0; i < scene.cylinders.size(); ++i) {
        data.prims.push_back({PrimitiveKind::Cylinder, static_cast<int>(i)});
      }
      if (data.prims.empty()) {
        return;
      }

      BvhBuildContext ctx{&data, &scene};
      build_bvh_node(ctx, 0, static_cast<int>(data.prims.size()));
    }

    // Get the BVH for the scene, building it if necessary
    BvhData & get_bvh(SceneData const & scene) {
      static BvhData data;
      bool const scene_changed = data.scene_ptr != &scene or
                                 data.num_spheres != scene.spheres.size() or
                                 data.num_cylinders != scene.cylinders.size();

      if (!data.built or scene_changed) {
        build_bvh(data, scene);
      }
      return data;
    }

    // Check if a ray intersects an axis-aligned bounding box (AABB)
    bool aabb_hit(AABB const & box, Ray const & r, double t_min, double t_max) {
      double const ox = r.origin().get_x();
      double const oy = r.origin().get_y();
      double const oz = r.origin().get_z();

      double const dx = r.direction().get_x();
      double const dy = r.direction().get_y();
      double const dz = r.direction().get_z();

      double const min_x = box.min.get_x();
      double const min_y = box.min.get_y();
      double const min_z = box.min.get_z();
      double const max_x = box.max.get_x();
      double const max_y = box.max.get_y();
      double const max_z = box.max.get_z();

      auto update_axis = [&](double origin, double dir, double bmin, double bmax) {
        double const inv_dir = 1.0 / dir;
        double t0            = (bmin - origin) * inv_dir;
        double t1            = (bmax - origin) * inv_dir;
        if (inv_dir < 0.0) {
          std::swap(t0, t1);
        }
        t_min = t0 > t_min ? t0 : t_min;
        t_max = t1 < t_max ? t1 : t_max;
      };
      update_axis(ox, dx, min_x, max_x);
      if (t_max <= t_min) {
        return false;
      }
      update_axis(oy, dy, min_y, max_y);
      if (t_max <= t_min) {
        return false;
      }
      update_axis(oz, dz, min_z, max_z);
      return t_max > t_min;
    }

    // Intersect a ray with a single sphere
    bool intersect_one_sphere(BvhTraceContext & ctx, int sphere_index) {
      Sphere const & s = ctx.scene->spheres[static_cast<std::size_t>(sphere_index)];
      double const t   = evaluate_discriminant_Sphere(*ctx.ray, s);
      if (t <= 0.0 or t >= *ctx.closest_t) {
        return false;
      }

      *ctx.closest_t = t;
      ctx.hit->t     = t;
      ctx.hit->point = ctx.ray->origin() + ctx.ray->direction() * t;

      Vector const geometric_normal = (ctx.hit->point - s.get_center()).normalize();

      ctx.hit->front_face = ctx.ray->direction().dot(geometric_normal) < 0.0;
      ctx.hit->normal     = ctx.hit->front_face ? geometric_normal : geometric_normal * -1.0;
      ctx.hit->material   = s.get_material();
      return true;
    }

    // Intersect a ray with a single cylinder
    bool intersect_one_cylinder(BvhTraceContext & ctx, int cylinder_index) {
      Cylinder const & c = ctx.scene->cylinders[static_cast<std::size_t>(cylinder_index)];

      double const t_l = cylinder_lateral_intersection(*ctx.ray, c);
      double const t_t = cylinder_base_intersection(*ctx.ray, c, true);
      double const t_b = cylinder_base_intersection(*ctx.ray, c, false);
      double t_best    = -1.0;
      int face         = -1;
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
      if (t_best <= 0.0 or t_best >= *ctx.closest_t) {
        return false;
      }
      *ctx.closest_t     = t_best;
      ctx.hit->t         = t_best;
      ctx.hit->point     = ctx.ray->origin() + ctx.ray->direction() * t_best;
      ctx.hit->material  = c.get_material();
      Vector const axis  = c.get_axis().normalize();
      Vector geom_normal = (face == 0) ? normal_cylinder(ctx.hit->point, c) : axis;
      if (face == 2) {
        geom_normal = axis * -1.0;
      }
      ctx.hit->front_face = ctx.ray->direction().dot(geom_normal) < 0.0;
      ctx.hit->normal     = ctx.hit->front_face ? geom_normal : geom_normal * -1.0;
      return true;
    }

    // Intersect a ray with a leaf node in the BVH
    bool intersect_leaf(BvhTraceContext & ctx, BvhNode const & node) {
      bool hit_any  = false;
      int const end = node.start + node.count;

      for (int i = node.start; i < end; ++i) {
        PrimitiveRef const & p = ctx.bvh->prims[static_cast<std::size_t>(i)];
        if (p.kind == PrimitiveKind::Sphere) {
          if (intersect_one_sphere(ctx, p.index)) {
            hit_any = true;
          }
        } else {
          if (intersect_one_cylinder(ctx, p.index)) {
            hit_any = true;
          }
        }
      }
      return hit_any;
    }

    // Recursively intersect BVH nodes
    bool intersect_bvh_node(BvhTraceContext & ctx, int node_index) {
      if (node_index < 0) {
        return false;
      }

      BvhNode const & node = ctx.bvh->nodes[static_cast<std::size_t>(node_index)];

      if (!aabb_hit(node.box, *ctx.ray, 1e-3, *ctx.closest_t)) {
        return false;
      }

      bool hit_any = false;

      if (node.left == -1 and node.right == -1) {
        return intersect_leaf(ctx, node);
      }

      if (node.left >= 0) {
        if (intersect_bvh_node(ctx, node.left)) {
          hit_any = true;
        }
      }
      if (node.right >= 0) {
        if (intersect_bvh_node(ctx, node.right)) {
          hit_any = true;
        }
      }
      return hit_any;
    }

  }  // namespace

  // Check ray intersection with all objects in the scene using BVH
  bool intersect_scene(Ray const & ray, SceneData const & scene, Intersection & hit) {
    if (scene.spheres.empty() and scene.cylinders.empty()) {
      return false;
    }

    BvhData const & data = get_bvh(scene);
    if (data.nodes.empty()) {
      return false;
    }

    double closest_t = std::numeric_limits<double>::max();
    BvhTraceContext ctx{&ray, &scene, &data, &hit, &closest_t};

    return intersect_bvh_node(ctx, 0);
  }

}  // namespace render
