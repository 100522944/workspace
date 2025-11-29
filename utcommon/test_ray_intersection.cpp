#include <cmath>
#include <gtest/gtest.h>
#include <string>

#include "../common/include/cylinder.hpp"
#include "../common/include/image_generation_read.hpp"
#include "../common/include/material.hpp"
#include "../common/include/ray.hpp"
#include "../common/include/ray_intersection.hpp"
#include "../common/include/scene_descriptor_read.hpp"
#include "../common/include/vector.hpp"

using render::Cylinder;
using render::intersect_scene;
using render::Intersection;
using render::Material;
using render::MaterialProperties;
using render::MaterialType;
using render::normal_cylinder;
using render::Ray;
using render::SceneData;
using render::Vector;
using ::RenderConfiguration;

// Helpers
namespace {

  Material make_matte(std::string const & name, double r = 1, double g = 1, double b = 1) {
    MaterialProperties p{};
    p.name       = name;
    p.type       = MaterialType::Matte;
    p.r          = r;
    p.g          = g;
    p.b          = b;
    p.diffusion  = 0.0;
    p.refraction = 1.0;
    return Material(p);
  }

  SceneData empty_scene() {
    SceneData sc;
    RenderConfiguration cfg{};
    cfg.image_width       = 8;
    cfg.aspect_ratio      = {4, 3};
    cfg.field_of_view     = 60.0;
    cfg.samples_per_pixel = 1;
    cfg.max_depth         = 1;
    cfg.gamma             = 2.2;
    cfg.camera_position   = {0, 0, 0};
    cfg.camera_target     = {0, 0, -1};
    cfg.camera_north      = {0, 1, 0};
    sc.config             = cfg;
    return sc;
  }

}  // namespace

// Check if there is no intersection in an empty scene
TEST(RayIntersection, EmptySceneReturnsFalse) {
  SceneData const sc = empty_scene();
  Ray const ray(Vector(0, 0, 5), Vector(0, 0, -1));

  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);

  // No spheres or cylinders in the scene → no intersection.
  EXPECT_FALSE(ok);
}

// Sphere tests
// Check intersection with a sphere in front of the ray origin
TEST(RayIntersection, Sphere_HitFront) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("m", 1, 0, 0);
  sc.spheres.emplace_back(Vector(0, 0, 0), 1.0, mat);

  Ray const ray(Vector(0, 0, 5), Vector(0, 0, -1));  // hacia el origen
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // t expected ~4 (from z=5 to z=1)
  EXPECT_NEAR(hit.t, 4.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_z(), 1.0, 1e-12);

  // normal outward (0,0,1) (orientation does not invert it because dr·n < 0)
  EXPECT_NEAR(hit.normal.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_z(), 1.0, 1e-12);
}

// Check intersection when tangent to the sphere
TEST(RayIntersection, Sphere_Tangent) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("m");
  sc.spheres.emplace_back(Vector(0, 0, 0), 1.0, mat);

  Ray const ray(Vector(1, 0, 5), Vector(0, 0, -1));
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // tangent: point (1,0,0), from z=5 -> t = 5
  EXPECT_NEAR(hit.t, 5.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 1.0, 1e-12);
  EXPECT_NEAR(hit.point.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_z(), 0.0, 1e-12);

  // normal ~ (-1,0,0)
  EXPECT_NEAR(hit.normal.get_x(), -1.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_z(), 0.0, 1e-12);
}

// Ray misses the sphere
TEST(RayIntersection, Sphere_Miss) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("m");
  sc.spheres.emplace_back(Vector(0, 0, 0), 1.0, mat);

  Ray const ray(Vector(0, 0, 5), Vector(0, 1, 0));  // paralelo al eje Y, lejos de la esfera
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  EXPECT_FALSE(ok);
}

// This test forzes the branch of evaluate_discriminant_Sphere where first root is positive and
// chooses the second
TEST(RayIntersection, Sphere_OriginInsidePicksExitIntersection) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("m");
  sc.spheres.emplace_back(Vector(0, 0, 0), 1.0, mat);

  // Ray starts inside the sphere and goes towards +Z.
  Ray const ray(Vector(0, 0, 0), Vector(0, 0, 1));
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // From the center to the surface along +Z  t ~= 1.0 at point (0,0,1).
  EXPECT_NEAR(hit.t, 1.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_z(), 1.0, 1e-12);

  // Normal is oriented against the ray direction (here along -Z).
  EXPECT_FALSE(hit.front_face);
  EXPECT_NEAR(hit.normal.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_z(), -1.0, 1e-12);
}

// Cylinder
// Ray hits the lateral surface of the cylinder
TEST(RayIntersection, Cylinder_LateralHit) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("c");
  // radius 1, axis (0,2,0) => height 2 (y in [-1,1])
  sc.cylinders.emplace_back(Vector(0, 0, 0), 1.0, Vector(0, 2, 0), mat);

  Ray const ray(Vector(3, 0, 0), Vector(-1, 0, 0));  // hacia -X
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // Lateral intersection expected at x=1 => t = 2
  EXPECT_NEAR(hit.t, 2.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 1.0, 1e-9);
  EXPECT_NEAR(hit.point.get_y(), 0.0, 1e-9);
  EXPECT_NEAR(hit.point.get_z(), 0.0, 1e-9);

  // Lateral normal (1,0,0), oriented outward (dr·n = -1 < 0 is not inverted)
  EXPECT_NEAR(hit.normal.get_x(), 1.0, 1e-9);
  EXPECT_NEAR(hit.normal.get_y(), 0.0, 1e-9);
  EXPECT_NEAR(hit.normal.get_z(), 0.0, 1e-9);
}

// Ray hits the top base of the cylinder
TEST(RayIntersection, Cylinder_TopBaseHit) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("c");
  sc.cylinders.emplace_back(Vector(0, 0, 0), 1.0, Vector(0, 2, 0), mat);  // top en y=+1

  Ray const ray(Vector(0, 5, 0), Vector(0, -1, 0));
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // Intersection with top base (y=1): t = 4
  EXPECT_NEAR(hit.t, 4.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_y(), 1.0, 1e-12);
  EXPECT_NEAR(hit.point.get_z(), 0.0, 1e-12);

  // Normal of the top base: +Y, y dr = (0,-1,0) -> outward, not inverted
  EXPECT_NEAR(hit.normal.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_y(), 1.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_z(), 0.0, 1e-12);
}

// This test exercises the branch face == 2 in intersect_one_cylinder and confirms that the normal
// is taken as -axis for the bottom base.
TEST(RayIntersection, Cylinder_BottomBaseHit) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("c");
  // Radius 1, axis (0,2,0) -> height 2, bases at y = -1 and y = +1.
  sc.cylinders.emplace_back(Vector(0, 0, 0), 1.0, Vector(0, 2, 0), mat);

  // Ray from below, pointing upwards to the bottom base at y = -1.
  Ray const ray(Vector(0, -5, 0), Vector(0, 1, 0));
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // Intersection with bottom base (y = -1): t = 4
  EXPECT_NEAR(hit.t, 4.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_y(), -1.0, 1e-12);
  EXPECT_NEAR(hit.point.get_z(), 0.0, 1e-12);

  // Bottom base geometric normal should be -Y.
  EXPECT_NEAR(hit.normal.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_y(), -1.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_z(), 0.0, 1e-12);
}

// Ray misses the cylinder because it is outside the height limits
TEST(RayIntersection, Cylinder_Miss_OutsideHeight) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("c");
  sc.cylinders.emplace_back(Vector(0, 0, 0), 1.0, Vector(0, 2, 0), mat);  // height 2

  // Ray at y=2 (outside [-1,1]) parallel to the X axis: would hit infinite cylinder, but
  // height limit should discard it.
  Ray const ray(Vector(2, 2, 0), Vector(-1, 0, 0));
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  EXPECT_FALSE(ok);
}

// Closest object and Material propagation
TEST(RayIntersection, ChoosesClosestAndPropagatesMaterial) {
  SceneData sc = empty_scene();
  auto matS    = make_matte("sphere_mat", 1, 0, 0);
  auto matC    = make_matte("cyl_mat", 0, 1, 0);

  // Closest sphere (center at (0,0,-3), r = 1 -> first hit at z = -2)
  sc.spheres.emplace_back(Vector(0, 0, -3), 1.0, matS);
  // Farther away cylinder (center at (0,0,-8), r = 1, h = 2)
  sc.cylinders.emplace_back(Vector(0, 0, -8), 1.0, Vector(0, 2, 0), matC);

  Ray const ray(Vector(0, 0, 0), Vector(0, 0, -1));
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // The sphere should be chosen (t ~= 2.0 to z = -2.0)
  EXPECT_NEAR(hit.t, 2.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 0.0, 1e-9);
  EXPECT_NEAR(hit.point.get_y(), 0.0, 1e-9);
  EXPECT_NEAR(hit.point.get_z(), -2.0, 1e-9);

  // Material name should be that of the sphere
  EXPECT_EQ(hit.material.get_name(), std::string("sphere_mat"));
}

// -----------------  normal helpers -----------------

TEST(RayIntersection, NormalCylinder_LateralPoint) {
  auto const mat = make_matte("c");
  Cylinder const cyl(Vector(0, 0, 0), 1.0, Vector(0, 2, 0), mat);  // lateral en x=1, y=0
  Vector const p(1, 0, 0);
  Vector const n = normal_cylinder(p, cyl);
  EXPECT_NEAR(n.get_x(), 1.0, 1e-12);
  EXPECT_NEAR(n.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(n.get_z(), 0.0, 1e-12);
}
