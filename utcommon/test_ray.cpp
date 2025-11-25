#include "../common/include/ray.hpp"
#include "../common/include/vector.hpp"
#include <gtest/gtest.h>

// Test that the Ray constructor correctly normalizes the direction
TEST(RayTest, ConstructorNormalizesDirection) {
  render::Vector const origin(0.0, 0.0, 0.0);
  render::Vector const non_unit_direction(5.0, 0.0, 0.0);

  render::Ray const r(origin, non_unit_direction);

  // The direction should now be (1.0, 0.0, 0.0)
  ASSERT_DOUBLE_EQ(r.direction().get_x(), 1.0);
  ASSERT_DOUBLE_EQ(r.direction().get_y(), 0.0);
  ASSERT_DOUBLE_EQ(r.direction().get_z(), 0.0);
}
