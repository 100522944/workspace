#include <cmath>  // For std::sqrt
#include <gtest/gtest.h>
#include <sstream>

// Include the header for the code you are testing
#include "../common/include/vector.hpp"

using render::Vector;

// Test default constructor
TEST(VectorTest, DefaultConstructor) {
  Vector const v;
  ASSERT_EQ(v.get_x(), 0.0);
  ASSERT_EQ(v.get_y(), 0.0);
  ASSERT_EQ(v.get_z(), 0.0);
}

// Test value constructor
TEST(VectorTest, ValueConstructor) {
  Vector const v(1.0, 2.0, 3.0);
  ASSERT_EQ(v.get_x(), 1.0);
  ASSERT_EQ(v.get_y(), 2.0);
  ASSERT_EQ(v.get_z(), 3.0);
}

// Test Setters
TEST(VectorTest, Setters) {
  Vector v;
  v.set_x(10.0);
  v.set_y(20.0);
  v.set_z(30.0);
  ASSERT_EQ(v.get_x(), 10.0);
  ASSERT_EQ(v.get_y(), 20.0);
  ASSERT_EQ(v.get_z(), 30.0);
}

// Test Vector Addition (operator+)
TEST(VectorTest, OperatorAddition) {
  Vector const v1(1.0, 2.0, 3.0);
  Vector const v2(10.0, 20.0, 30.0);
  Vector const v_sum = v1 + v2;

  ASSERT_DOUBLE_EQ(v_sum.get_x(), 11.0);
  ASSERT_DOUBLE_EQ(v_sum.get_y(), 22.0);
  ASSERT_DOUBLE_EQ(v_sum.get_z(), 33.0);
}

// Test Vector Subtraction (operator-)
TEST(VectorTest, OperatorSubtraction) {
  Vector const v1(10.0, 20.0, 30.0);
  Vector const v2(1.0, 2.0, 3.0);
  Vector const v_diff = v1 - v2;

  ASSERT_DOUBLE_EQ(v_diff.get_x(), 9.0);
  ASSERT_DOUBLE_EQ(v_diff.get_y(), 18.0);
  ASSERT_DOUBLE_EQ(v_diff.get_z(), 27.0);
}

// Test Scalar Multiplication (operator*)
TEST(VectorTest, OperatorScalarMultiplication) {
  Vector const v1(1.0, 2.0, 3.0);
  Vector const v_scaled = v1 * 3.0;

  ASSERT_DOUBLE_EQ(v_scaled.get_x(), 3.0);
  ASSERT_DOUBLE_EQ(v_scaled.get_y(), 6.0);
  ASSERT_DOUBLE_EQ(v_scaled.get_z(), 9.0);
}

// Test Scalar Division (operator/)
TEST(VectorTest, OperatorScalarDivision) {
  Vector const v1(10.0, 20.0, 30.0);
  Vector const v_scaled = v1 / 10.0;

  ASSERT_DOUBLE_EQ(v_scaled.get_x(), 1.0);
  ASSERT_DOUBLE_EQ(v_scaled.get_y(), 2.0);
  ASSERT_DOUBLE_EQ(v_scaled.get_z(), 3.0);
}

// Test Dot Product
TEST(VectorTest, DotProduct) {
  Vector const v1(1.0, 2.0, 3.0);
  Vector const v2(4.0, 5.0, 6.0);
  // 1*4 + 2*5 + 3*6 = 4 + 10 + 18 = 32
  ASSERT_DOUBLE_EQ(v1.dot(v2), 32.0);
}

// Test Cross Product
TEST(VectorTest, CrossProduct) {
  Vector const v_x(1.0, 0.0, 0.0);
  Vector const v_y(0.0, 1.0, 0.0);
  Vector const v_z = v_x.cross(v_y);

  // X cross Y should be Z
  ASSERT_DOUBLE_EQ(v_z.get_x(), 0.0);
  ASSERT_DOUBLE_EQ(v_z.get_y(), 0.0);
  ASSERT_DOUBLE_EQ(v_z.get_z(), 1.0);
}

// Test Magnitude
TEST(VectorTest, Magnitude) {
  Vector const v(3.0, 4.0, 0.0);
  // mag = sqrt(3*3 + 4*4 + 0*0) = sqrt(9 + 16) = sqrt(25) = 5
  ASSERT_DOUBLE_EQ(v.magnitude(), 5.0);
}

// Test Normalization (Happy Path)
TEST(VectorTest, Normalize) {
  Vector const v(5.0, 0.0, 0.0);
  Vector const v_norm = v.normalize();

  ASSERT_DOUBLE_EQ(v_norm.get_x(), 1.0);
  ASSERT_DOUBLE_EQ(v_norm.get_y(), 0.0);
  ASSERT_DOUBLE_EQ(v_norm.get_z(), 0.0);
  ASSERT_DOUBLE_EQ(v_norm.magnitude(), 1.0);
}

// Test Normalization (Edge Case: Zero Vector)
TEST(VectorTest, NormalizeZeroVector) {
  Vector const v_zero(0.0, 0.0, 0.0);
  Vector const v_norm = v_zero.normalize();

  // A zero vector's "normalized" form should also be (0,0,0)
  // and should not result in NaN or a crash.
  ASSERT_DOUBLE_EQ(v_norm.get_x(), 0.0);
  ASSERT_DOUBLE_EQ(v_norm.get_y(), 0.0);
  ASSERT_DOUBLE_EQ(v_norm.get_z(), 0.0);
}

// Test parameterized constructor + getters
TEST(VectorTest, ParamConstructorAndGetters) {
  Vector const v(1.0, -2.5, 3.75);

  ASSERT_DOUBLE_EQ(v.get_x(), 1.0);
  ASSERT_DOUBLE_EQ(v.get_y(), -2.5);
  ASSERT_DOUBLE_EQ(v.get_z(), 3.75);
}

// Test setters (set_x, set_y, set_z)
TEST(VectorTest, SettersUpdateComponents) {
  Vector v;  // starts at (0,0,0)

  v.set_x(4.5);
  v.set_y(-1.25);
  v.set_z(2.0);

  ASSERT_DOUBLE_EQ(v.get_x(), 4.5);
  ASSERT_DOUBLE_EQ(v.get_y(), -1.25);
  ASSERT_DOUBLE_EQ(v.get_z(), 2.0);
}

// Test external scalar multiplication: scalar * Vector
TEST(VectorTest, ScalarOnLeftMultiplication) {
  Vector const v(1.0, 2.0, 3.0);

  Vector const scaled = 2.0 * v;  // tests the free function operator*(double, Vector)

  ASSERT_DOUBLE_EQ(scaled.get_x(), 2.0);
  ASSERT_DOUBLE_EQ(scaled.get_y(), 4.0);
  ASSERT_DOUBLE_EQ(scaled.get_z(), 6.0);
}

// Test stream output operator<<
TEST(VectorTest, StreamOutputFormat) {
  Vector const v(1.0, 2.0, 3.0);

  std::ostringstream oss;
  oss << v;

  // vector.hpp prints: '(' << x << ", " << y << ", " << z << ')'
  EXPECT_EQ(oss.str(), "(1, 2, 3)");
}
