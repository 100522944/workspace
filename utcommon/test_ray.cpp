#include "../common/include/ray.hpp"
#include "../common/include/vector.hpp"
#include <cmath>
#include <gtest/gtest.h>

using render::Ray;
using render::Vector;

// Test that the Ray constructor correctly normalizes the direction
TEST(RayTest, ConstructorNormalizesDirection) {
  Vector const origin(0.0, 0.0, 0.0);
  Vector const non_unit_direction(5.0, 0.0, 0.0);

  Ray const r(origin, non_unit_direction);

  // The direction should now be (1.0, 0.0, 0.0)
  ASSERT_DOUBLE_EQ(r.direction().get_x(), 1.0);
  ASSERT_DOUBLE_EQ(r.direction().get_y(), 0.0);
  ASSERT_DOUBLE_EQ(r.direction().get_z(), 0.0);
}

// Test that the direction is normalized even for a non axis-aligned vector
TEST(RayTest, DirectionIsNormalizedForNonAxisAlignedVector) {
  Vector const origin(1.0, 2.0, 3.0);
  Vector const dir(3.0, 4.0, 0.0);  // length = 5

  Ray const r(origin, dir);

  Vector const d = r.direction();
  double const len =
      std::sqrt(d.get_x() * d.get_x() + d.get_y() * d.get_y() + d.get_z() * d.get_z());

  // Length of the stored direction should be 1
  EXPECT_NEAR(len, 1.0, 1e-12);
}

// Test that origin() returns the origin passed in the constructor
TEST(RayTest, OriginIsStoredCorrectly) {
  Vector const origin(1.0, -2.0, 3.5);
  Vector const dir(0.0, 1.0, 0.0);

  Ray const r(origin, dir);

  EXPECT_DOUBLE_EQ(r.origin().get_x(), 1.0);
  EXPECT_DOUBLE_EQ(r.origin().get_y(), -2.0);
  EXPECT_DOUBLE_EQ(r.origin().get_z(), 3.5);
}
