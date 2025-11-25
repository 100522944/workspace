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

// ----------------- helpers -----------------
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

// ----------------- sphere -----------------

TEST(RayIntersection, Sphere_HitFront) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("m", 1, 0, 0);
  sc.spheres.emplace_back(Vector(0, 0, 0), 1.0, mat);

  Ray const ray(Vector(0, 0, 5), Vector(0, 0, -1));  // hacia el origen
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // t esperado ~4 (desde z=5 hasta z=1)
  EXPECT_NEAR(hit.t, 4.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_z(), 1.0, 1e-12);

  // normal outward (0,0,1) (orientation no la invierte porque dr·n < 0)
  EXPECT_NEAR(hit.normal.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_z(), 1.0, 1e-12);
}

TEST(RayIntersection, Sphere_Tangent) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("m");
  sc.spheres.emplace_back(Vector(0, 0, 0), 1.0, mat);

  Ray const ray(Vector(1, 0, 5), Vector(0, 0, -1));
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // tangente: punto (1,0,0), desde z=5 -> t = 5
  EXPECT_NEAR(hit.t, 5.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 1.0, 1e-12);
  EXPECT_NEAR(hit.point.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_z(), 0.0, 1e-12);

  // normal ~ (-1,0,0)
  EXPECT_NEAR(hit.normal.get_x(), -1.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_z(), 0.0, 1e-12);
}

TEST(RayIntersection, Sphere_Miss) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("m");
  sc.spheres.emplace_back(Vector(0, 0, 0), 1.0, mat);

  Ray const ray(Vector(0, 0, 5), Vector(0, 1, 0));  // paralelo al eje Y, lejos de la esfera
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  EXPECT_FALSE(ok);
}

// ----------------- cylinder -----------------

TEST(RayIntersection, Cylinder_LateralHit) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("c");
  // radio 1, eje (0,2,0) => altura 2 (y in [-1,1])
  sc.cylinders.emplace_back(Vector(0, 0, 0), 1.0, Vector(0, 2, 0), mat);

  Ray const ray(Vector(3, 0, 0), Vector(-1, 0, 0));  // hacia -X
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // Intersección lateral esperada en x=1 => t = 2
  EXPECT_NEAR(hit.t, 2.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 1.0, 1e-9);
  EXPECT_NEAR(hit.point.get_y(), 0.0, 1e-9);
  EXPECT_NEAR(hit.point.get_z(), 0.0, 1e-9);

  // normal lateral (1,0,0), orientada outward (dr·n = -1 < 0 -> no se invierte)
  EXPECT_NEAR(hit.normal.get_x(), 1.0, 1e-9);
  EXPECT_NEAR(hit.normal.get_y(), 0.0, 1e-9);
  EXPECT_NEAR(hit.normal.get_z(), 0.0, 1e-9);
}

TEST(RayIntersection, Cylinder_TopBaseHit) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("c");
  sc.cylinders.emplace_back(Vector(0, 0, 0), 1.0, Vector(0, 2, 0), mat);  // top en y=+1

  Ray const ray(Vector(0, 5, 0), Vector(0, -1, 0));
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // Intersección con base superior (y=1): t = 4
  EXPECT_NEAR(hit.t, 4.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.point.get_y(), 1.0, 1e-12);
  EXPECT_NEAR(hit.point.get_z(), 0.0, 1e-12);

  // normal de la base superior: +Y, y dr = (0,-1,0) => outward, no invertir
  EXPECT_NEAR(hit.normal.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_y(), 1.0, 1e-12);
  EXPECT_NEAR(hit.normal.get_z(), 0.0, 1e-12);
}

TEST(RayIntersection, Cylinder_Miss_OutsideHeight) {
  SceneData sc = empty_scene();
  auto mat     = make_matte("c");
  sc.cylinders.emplace_back(Vector(0, 0, 0), 1.0, Vector(0, 2, 0), mat);  // altura 2

  // Ray a y=2 (fuera de [-1,1]) paralelo al eje X: tocaría cilindro infinito, pero
  // la cota de altura debe descartarlo.
  Ray const ray(Vector(2, 2, 0), Vector(-1, 0, 0));
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  EXPECT_FALSE(ok);
}

// ----------------- closest object + material -----------------

TEST(RayIntersection, ChoosesClosestAndPropagatesMaterial) {
  SceneData sc = empty_scene();
  auto matS    = make_matte("sphere_mat", 1, 0, 0);
  auto matC    = make_matte("cyl_mat", 0, 1, 0);

  // Esfera más cerca (centro en (0,0,-3), r=1 => primer impacto ~ z=-2)
  sc.spheres.emplace_back(Vector(0, 0, -3), 1.0, matS);
  // Cilindro más lejos (centro en (0,0,-8), radio=1, altura=2)
  sc.cylinders.emplace_back(Vector(0, 0, -8), 1.0, Vector(0, 2, 0), matC);

  Ray const ray(Vector(0, 0, 0), Vector(0, 0, -1));
  Intersection hit{};
  bool const ok = intersect_scene(ray, sc, hit);
  ASSERT_TRUE(ok);

  // Debe elegir la esfera (t ~ 2.0 hasta z=-2.0)
  EXPECT_NEAR(hit.t, 2.0, 1e-9);
  EXPECT_NEAR(hit.point.get_x(), 0.0, 1e-9);
  EXPECT_NEAR(hit.point.get_y(), 0.0, 1e-9);
  EXPECT_NEAR(hit.point.get_z(), -2.0, 1e-9);

  // Material debe ser el de la esfera (por nombre)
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
