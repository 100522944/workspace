#include <gtest/gtest.h>

#include "../common/include/color_contribution.hpp"  // render::ray_color, render::reflect, render::refract
#include "../common/include/material.hpp"
#include "../common/include/ray.hpp"                    // render::Ray
#include "../common/include/scene_descriptor_read.hpp"  // render::SceneData
#include "../common/include/sphere.hpp"
#include "../common/include/vector.hpp"  // render::Vector
#include <array>

namespace {

  using render::Material;
  using render::MaterialProperties;
  using render::MaterialType;
  using render::Ray;
  using render::ray_color;
  using render::reflect;
  using render::refract;
  using render::SceneData;
  using render::Sphere;
  using render::Vector;

  // Minimal scene with only background colors set.
  // With empty geometry, intersect_scene() will return false → sky path in ray_color().
  SceneData make_scene_with_bg(std::array<double, 3> dark, std::array<double, 3> light) {
    SceneData scene{};
    scene.config.background_dark_color  = dark;
    scene.config.background_light_color = light;
    return scene;
  }

  // Scene with a single matte sphere in front of the camera.
  SceneData make_scene_with_matte_sphere() {
    SceneData scene{};
    scene.config.background_dark_color  = {0.0, 0.0, 0.0};
    scene.config.background_light_color = {0.0, 0.0, 0.0};

    MaterialProperties props;
    props.name = "m1";
    props.type = MaterialType::Matte;
    props.r    = 1.0;
    props.g    = 0.0;
    props.b    = 0.0;
    // The rest of the fields have valid default values

    Material const matte(props);
    scene.materials.emplace(props.name, matte);

    // Sphere in front of the camera at (0,0,-1) with radius 0.5
    Sphere const sphere(Vector(0.0, 0.0, -1.0), 0.5, matte);
    scene.spheres.push_back(sphere);

    return scene;
  }

}  // namespace

// ray_color (no hits -> sky)
// Test that depth = 0 always returns black
TEST(ColorContribution, ReturnsBlackWhenDepthIsZero) {
  auto scene = make_scene_with_bg({0.1, 0.2, 0.3}, {0.9, 0.8, 0.7});
  Ray const ray(Vector(0.0, 0.0, 0.0), Vector(1.0, 0.0, 0.0));
  Vector const c = ray_color(ray, scene, /*depth=*/0);
  EXPECT_NEAR(c.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(c.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(c.get_z(), 0.0, 1e-12);
}

// No-hit rays: m = 0.5 * (normalize(dir).y + 1)
// Color = (1 - m) * Light + m * Dark
TEST(ColorContribution, SkyGradient_LightAtBottom_BlackAtTop) {
  // We define: Dark = (0,0,0), Light = (1,1,1)
  auto scene = make_scene_with_bg({0.0, 0.0, 0.0}, {1.0, 1.0, 1.0});

  // Case 1: (y = -1) -> m = 0
  // c = (1-0)*Light + 0*Dark = LIGHT (1.0)
  {
    Ray const ray(Vector(0.0, 0.0, 0.0), Vector(0.0, -1.0, 0.0));
    Vector const c = ray_color(ray, scene, /*depth=*/10);

    // We expect 1.0 (Light/white), no 0.0
    EXPECT_NEAR(c.get_x(), 1.0, 1e-12);
    EXPECT_NEAR(c.get_y(), 1.0, 1e-12);
    EXPECT_NEAR(c.get_z(), 1.0, 1e-12);
  }

  // horizont (y = 0) -> m = 0.5 (mix 50/50)
  {
    Ray const ray(Vector(0.0, 0.0, 0.0), Vector(0.0, 0.0, 1.0));
    Vector const c = ray_color(ray, scene, /*depth=*/10);
    EXPECT_NEAR(c.get_x(), 0.5, 1e-12);
    EXPECT_NEAR(c.get_y(), 0.5, 1e-12);
    EXPECT_NEAR(c.get_z(), 0.5, 1e-12);
  }

  // (y = +1) -> m = 1
  //  c = (1-1)*Light + 1*Dark = DARK (0.0)
  {
    Ray const ray(Vector(0.0, 0.0, 0.0), Vector(0.0, 1.0, 0.0));
    Vector const c = ray_color(ray, scene, /*depth=*/10);

    // We expect 0.0 (Dark/Black), no 1.0
    EXPECT_NEAR(c.get_x(), 0.0, 1e-12);
    EXPECT_NEAR(c.get_y(), 0.0, 1e-12);
    EXPECT_NEAR(c.get_z(), 0.0, 1e-12);
  }
}

// Test that a hit with depth = 1 returns black for a matte material
TEST(ColorContribution, HitWithDepthOneReturnsBlackForMatte) {
  auto scene = make_scene_with_matte_sphere();

  // Ray from the origin towards the sphere at (0,0,-1)
  Ray const ray(Vector(0.0, 0.0, 0.0), Vector(0.0, 0.0, -1.0));

  // depth = 1 → the first bounce calls ray_color(..., depth-1 = 0),
  // which always returns black, regardless of randomness.
  Vector const c = ray_color(ray, scene, /*depth=*/1);

  EXPECT_NEAR(c.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(c.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(c.get_z(), 0.0, 1e-12);
}

// Helpers
// Test that a reflection vector is correctly computed
TEST(ColorContributionHelpers, ReflectMirrorsAroundNormal) {
  // Incoming vector at 45 degrees to normal (z-axis)
  Vector const v = Vector(1.0, 0.0, -1.0).normalize();
  Vector const n = Vector(0.0, 0.0, 1.0);  // unit normal (z+)
  Vector const r = reflect(v, n);

  // Reflection should flip the z component and keep x the same magnitude.
  EXPECT_NEAR(r.get_x(), v.get_x(), 1e-12);
  EXPECT_NEAR(r.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(r.get_z(), -v.get_z(), 1e-12);
}

// Test refraction vector computation for edge cases
TEST(ColorContributionHelpers, RefractSnellLawEdgeCases) {
  // Ray entering from air (n1=1) into glass (n2=1.5): eta = n1/n2 = 2/3 ~ 0.6667
  Vector const n  = Vector(0.0, 0.0, 1.0);   // surface normal
  Vector const uv = Vector(0.0, 0.0, -1.0);  // unit vector towards surface

  Vector const t = refract(uv, n, /*eta_ratio=*/1.0 / 1.5);

  // For normal incidence, refraction stays along -z (no lateral component).
  EXPECT_NEAR(t.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(t.get_y(), 0.0, 1e-12);
  // Direction remains into the surface (negative z).
  EXPECT_LT(t.get_z(), 0.0);
}
