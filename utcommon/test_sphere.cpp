#include <gtest/gtest.h>
#include <stdexcept>

// Includes for classes used by Sphere
#include "../common/include/material.hpp"
#include "../common/include/sphere.hpp"
#include "../common/include/vector.hpp"

using render::Material;
using render::MaterialProperties;
using render::MaterialType;
using render::Sphere;
using render::Vector;

// Test that the default constructor
TEST(SphereTest, DefaultConstructorSetsReasonableDefaults) {
  Sphere const sph;

  // Default center should be at the origin
  EXPECT_DOUBLE_EQ(sph.get_center().get_x(), 0.0);
  EXPECT_DOUBLE_EQ(sph.get_center().get_y(), 0.0);
  EXPECT_DOUBLE_EQ(sph.get_center().get_z(), 0.0);

  // Default radius should be positive (implementation uses 1.0)
  EXPECT_DOUBLE_EQ(sph.get_radius(), 1.0);

  // Default material should be a valid Material instance
  // (we do not assert on name/type here to keep this test lightweight)
  (void) sph.get_material();
}

// Test that the constructor and getters work
TEST(SphereTest, ValidConstructionAndGetters) {
  Vector const center(1.0, 2.0, 3.0);
  Material const mat;

  Sphere const sph(center, 10.0, mat);

  ASSERT_DOUBLE_EQ(sph.get_radius(), 10.0);
  ASSERT_DOUBLE_EQ(sph.get_center().get_x(), 1.0);
  ASSERT_DOUBLE_EQ(sph.get_center().get_y(), 2.0);
  ASSERT_DOUBLE_EQ(sph.get_center().get_z(), 3.0);
}

// Test that a zero or negative radius throws an error
TEST(SphereTest, ThrowsOnInvalidRadius) {
  Vector const center(0, 0, 0);
  Material const mat;

  // Test constructor with radius 0
  ASSERT_THROW(Sphere const sph(center, 0.0, mat), std::invalid_argument);

  // Test constructor with radius -1.0
  ASSERT_THROW(Sphere const sph(center, -1.0, mat), std::invalid_argument);
}

// Test that the setter also validates the radius
TEST(SphereTest, SetterThrowsOnInvalidRadius) {
  // Assuming a default constructor and set_radius() exist
  Sphere sph;

  // Setting a valid radius should work
  ASSERT_NO_THROW(sph.set_radius(10.0));
  ASSERT_DOUBLE_EQ(sph.get_radius(), 10.0);

  // Setting an invalid radius should throw
  ASSERT_THROW(sph.set_radius(0.0), std::invalid_argument);
  ASSERT_THROW(sph.set_radius(-5.0), std::invalid_argument);
}

// Test setters for center and material together
TEST(SphereTest, SetCenterAndMaterialUpdateState) {
  Sphere sph;

  Vector const new_center(4.0, -1.0, 2.5);

  MaterialProperties props;
  props.name = "sphere_mat";
  props.type = MaterialType::Matte;
  props.r    = 0.3;
  props.g    = 0.4;
  props.b    = 0.5;
  Material const mat(props);

  sph.set_center(new_center);
  sph.set_material(mat);

  EXPECT_DOUBLE_EQ(sph.get_center().get_x(), 4.0);
  EXPECT_DOUBLE_EQ(sph.get_center().get_y(), -1.0);
  EXPECT_DOUBLE_EQ(sph.get_center().get_z(), 2.5);

  EXPECT_EQ(sph.get_material().get_name(), std::string("sphere_mat"));
}
