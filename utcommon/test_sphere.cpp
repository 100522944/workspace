#include <gtest/gtest.h>
#include <stdexcept>

// Includes for classes used by Sphere
#include "../common/include/material.hpp"
#include "../common/include/sphere.hpp"  // <-- You must have this file
#include "../common/include/vector.hpp"

using render::Material;
using render::Sphere;
using render::Vector;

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
