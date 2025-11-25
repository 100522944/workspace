#include <gtest/gtest.h>

#include "../common/include/color_contribution.hpp"  // render::ray_color, render::reflect, render::refract
#include "../common/include/ray.hpp"                 // render::Ray
#include "../common/include/scene_descriptor_read.hpp"  // render::SceneData
#include "../common/include/vector.hpp"                 // render::Vector
#include <array>

namespace {

  using render::Ray;
  using render::ray_color;
  using render::reflect;
  using render::refract;
  using render::SceneData;
  using render::Vector;

  // Minimal scene with only background colors set.
  // With empty geometry, intersect_scene() will return false → sky path in ray_color().
  SceneData make_scene_with_bg(std::array<double, 3> dark, std::array<double, 3> light) {
    SceneData scene{};
    scene.config.background_dark_color  = dark;
    scene.config.background_light_color = light;
    return scene;
  }

}  // namespace

// -------------------- ray_color (no hits → sky) --------------------

TEST(ColorContribution, ReturnsBlackWhenDepthIsZero) {
  auto scene = make_scene_with_bg({0.1, 0.2, 0.3}, {0.9, 0.8, 0.7});
  Ray const ray(Vector(0.0, 0.0, 0.0), Vector(1.0, 0.0, 0.0));
  Vector const c = ray_color(ray, scene, /*depth=*/0);
  EXPECT_NEAR(c.get_x(), 0.0, 1e-12);
  EXPECT_NEAR(c.get_y(), 0.0, 1e-12);
  EXPECT_NEAR(c.get_z(), 0.0, 1e-12);
}

// In your code, for no-hit rays: t = 0.5 * (normalize(dir).y + 1)
// color = (1 - t) * dark + t * light
TEST(ColorContribution, SkyGradient_UsesDarkAtBottom_LightAtTop) {
  // Definimos: Dark = (0,0,0), Light = (1,1,1)
  auto scene = make_scene_with_bg({0.0, 0.0, 0.0}, {1.0, 1.0, 1.0});

  // CASO 1: Abajo (y = -1) -> m = 0
  // Según PDF Eq 610: c = (1-0)*Light + 0*Dark = LIGHT (1.0)
  {
    Ray const ray(Vector(0.0, 0.0, 0.0), Vector(0.0, -1.0, 0.0));
    Vector const c = ray_color(ray, scene, /*depth=*/10);

    // CAMBIO: Esperamos 1.0 (Light/Blanco), no 0.0
    EXPECT_NEAR(c.get_x(), 1.0, 1e-12);
    EXPECT_NEAR(c.get_y(), 1.0, 1e-12);
    EXPECT_NEAR(c.get_z(), 1.0, 1e-12);
  }

  // CASO 2: Horizonte (y = 0) -> m = 0.5 (Mezcla 50/50)
  {
    Ray const ray(Vector(0.0, 0.0, 0.0), Vector(0.0, 0.0, 1.0));
    Vector const c = ray_color(ray, scene, /*depth=*/10);
    EXPECT_NEAR(c.get_x(), 0.5, 1e-12);
    EXPECT_NEAR(c.get_y(), 0.5, 1e-12);
    EXPECT_NEAR(c.get_z(), 0.5, 1e-12);
  }

  // CASO 3: Arriba (y = +1) -> m = 1
  // Según PDF Eq 610: c = (1-1)*Light + 1*Dark = DARK (0.0)
  {
    Ray const ray(Vector(0.0, 0.0, 0.0), Vector(0.0, 1.0, 0.0));
    Vector const c = ray_color(ray, scene, /*depth=*/10);

    // CAMBIO: Esperamos 0.0 (Dark/Negro), no 1.0
    EXPECT_NEAR(c.get_x(), 0.0, 1e-12);
    EXPECT_NEAR(c.get_y(), 0.0, 1e-12);
    EXPECT_NEAR(c.get_z(), 0.0, 1e-12);
  }
}

// -------------------- Pure math helpers --------------------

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
