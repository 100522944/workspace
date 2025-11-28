#include "../common/include/cylinder.hpp"
#include "../common/include/material.hpp"
#include "../common/include/vector.hpp"
#include "gtest/gtest.h"
#include <stdexcept>

using render::Cylinder;
using render::Material;
using render::Vector;

// Test that the constructor and getters work
TEST(CylinderTest, ValidConstructionAndGetters) {
  Vector const center(0, 0, 0);
  Vector const axis(0, 5, 0);  // Axis and height
  Material const mat;

  Cylinder const cyl(center, 2.0, axis, mat);

  ASSERT_DOUBLE_EQ(cyl.get_radius(), 2.0);
  ASSERT_DOUBLE_EQ(cyl.get_center().get_y(), 0.0);

  // Test the height() utility function
  // Height should be the magnitude of the axis vector
  ASSERT_DOUBLE_EQ(cyl.height(), 5.0);
}

// Test that a zero or negative radius throws an error
TEST(CylinderTest, ThrowsOnInvalidRadius) {
  Vector const center(0, 0, 0);
  Vector const axis(0, 1, 0);
  Material const mat;

  // Test constructor with radius 0
  ASSERT_THROW(Cylinder const cyl(center, 0.0, axis, mat), std::invalid_argument);

  // Test constructor with radius -1.0
  ASSERT_THROW(Cylinder const cyl(center, -1.0, axis, mat), std::invalid_argument);
}

TEST(CylinderTest, SettersAndGettersForAxisAndMaterial) {
  Cylinder cyl;

  Vector const center(1.0, 2.0, 3.0);
  Vector const axis(0.0, 2.0, 0.0);
  Material const mat;  // You can tweak fields if needed

  cyl.set_center(center);
  cyl.set_axis(axis);
  cyl.set_material(mat);
  cyl.set_radius(2.0);

  EXPECT_DOUBLE_EQ(cyl.get_center().get_x(), 1.0);
  EXPECT_DOUBLE_EQ(cyl.get_axis().get_y(), 2.0);
  // Check height() again with this axis
  EXPECT_DOUBLE_EQ(cyl.height(), axis.magnitude());
  // Material getter called:
  (void) cyl.get_material();  // or compare some property if Material has accessors
}

// Test that the setter also validates the radius
TEST(CylinderTest, SetterThrowsOnInvalidRadius) {
  Cylinder cyl;  // Default constructor

  // Setting a valid radius should work
  ASSERT_NO_THROW(cyl.set_radius(10.0));
  ASSERT_DOUBLE_EQ(cyl.get_radius(), 10.0);

  // Setting an invalid radius should throw
  ASSERT_THROW(cyl.set_radius(0.0), std::invalid_argument);
  ASSERT_THROW(cyl.set_radius(-5.0), std::invalid_argument);
}
