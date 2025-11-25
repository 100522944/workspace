#include "../common/include/material.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

using render::Material;
using render::MaterialProperties;
using render::MaterialType;

// Test that a valid material can be constructed
TEST(MaterialTest, ValidConstruction) {
  MaterialProperties props;
  props.name = "TestMatte";
  props.type = MaterialType::Matte;
  props.r    = 0.5;
  props.g    = 0.5;
  props.b    = 0.5;

  // This should NOT throw an exception
  ASSERT_NO_THROW(Material const mat(props));
}

// Test that out-of-range RGB values throw an error
TEST(MaterialTest, ThrowsOnInvalidRGB) {
  MaterialProperties props;
  props.name = "BadMatte";
  props.type = MaterialType::Matte;
  props.r    = 1.5;  // Invalid value
  props.g    = 0.5;
  props.b    = 0.5;

  // We EXPECT this constructor call to throw std::invalid_argument
  ASSERT_THROW(Material const mat(props), std::invalid_argument);
}

// Test that negative diffusion on Metal throws an error
TEST(MaterialTest, ThrowsOnInvalidMetalDiffusion) {
  MaterialProperties props;
  props.name      = "BadMetal";
  props.type      = MaterialType::Metal;
  props.r         = 0.8;
  props.g         = 0.8;
  props.b         = 0.8;
  props.diffusion = -0.1;  // Invalid value

  ASSERT_THROW(Material const mat(props), std::invalid_argument);
}

// Test that non-positive refraction index throws an error
TEST(MaterialTest, ThrowsOnInvalidRefraction) {
  MaterialProperties props;
  props.name       = "BadGlass";
  props.type       = MaterialType::Refractive;
  props.refraction = 0.0;  // Invalid value (must be positive)

  ASSERT_THROW(Material const mat(props), std::invalid_argument);
}
