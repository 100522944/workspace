#include "../common/include/material.hpp"
#include "../common/include/vector.hpp"
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
using render::Material;
using render::MaterialProperties;
using render::MaterialType;

// Test that the default constructor sets reasonable default values
TEST(MaterialTest, DefaultConstructorSetsReasonableDefaults) {
  Material const m;

  //  As material.cpp: name = "default", type = Matte
  EXPECT_EQ(m.get_name(), std::string("default"));
  EXPECT_EQ(m.get_type(), MaterialType::Matte);

  // Initialize the remainining values to zero
  render::Vector const refl = m.get_reflectance();
  EXPECT_DOUBLE_EQ(refl.get_x(), 0.0);
  EXPECT_DOUBLE_EQ(refl.get_y(), 0.0);
  EXPECT_DOUBLE_EQ(refl.get_z(), 0.0);

  render::Vector const diff = m.get_diffusion();
  EXPECT_DOUBLE_EQ(diff.get_x(), 0.0);
  EXPECT_DOUBLE_EQ(diff.get_y(), 0.0);
  EXPECT_DOUBLE_EQ(diff.get_z(), 0.0);

  EXPECT_DOUBLE_EQ(m.get_refraction_index(), 1.0);
}

// Test that the delegating constructor correctly sets all properties
TEST(MaterialTest, DelegatingConstructorMatchesProperties) {
  // Old constructor: Material(std::string, MaterialType, r, g, b, diffusion, refraction)
  Material const m("Metallic", MaterialType::Metal, 0.2, 0.3, 0.4,  // RGB
                   0.5,   // diffusion >= 0 is valid for Metal
                   1.0);  // refraction (it is not used for Metal in validations)

  EXPECT_EQ(m.get_name(), std::string("Metallic"));
  EXPECT_EQ(m.get_type(), MaterialType::Metal);

  render::Vector const refl = m.get_reflectance();
  EXPECT_DOUBLE_EQ(refl.get_x(), 0.2);
  EXPECT_DOUBLE_EQ(refl.get_y(), 0.3);
  EXPECT_DOUBLE_EQ(refl.get_z(), 0.4);

  render::Vector const diff = m.get_diffusion();
  EXPECT_DOUBLE_EQ(diff.get_x(), 0.5);
  EXPECT_DOUBLE_EQ(diff.get_y(), 0.5);
  EXPECT_DOUBLE_EQ(diff.get_z(), 0.5);
}

TEST(MaterialTest, ToStringIncludesNameAndType) {
  MaterialProperties props;
  props.name = "TestMatte";
  props.type = MaterialType::Matte;
  props.r    = 0.5;
  props.g    = 0.5;
  props.b    = 0.5;

  Material const mat(props);

  std::string const s = mat.to_string();

  // Check if the string reffers to the name and type
  EXPECT_NE(s.find("Material[TestMatte]"), std::string::npos);
  EXPECT_NE(s.find("Type=Matte"), std::string::npos);
}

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

// Test that getters return the stored values
TEST(MaterialTest, GettersReturnStoredValues) {
  MaterialProperties props{};
  props.name       = "Glass";
  props.type       = MaterialType::Refractive;
  props.r          = 0.1;
  props.g          = 0.2;
  props.b          = 0.3;
  props.diffusion  = 0.0;
  props.refraction = 1.5;

  Material const mat(props);

  // Name and type
  EXPECT_EQ(mat.get_name(), std::string("Glass"));
  EXPECT_EQ(mat.get_type(), MaterialType::Refractive);

  // Reflectance stored as a Vector
  render::Vector const refl = mat.get_reflectance();
  EXPECT_DOUBLE_EQ(refl.get_x(), 0.1);
  EXPECT_DOUBLE_EQ(refl.get_y(), 0.2);
  EXPECT_DOUBLE_EQ(refl.get_z(), 0.3);

  // Diffusion stored as a Vector (same value in all components)
  render::Vector const diff = mat.get_diffusion();
  EXPECT_DOUBLE_EQ(diff.get_x(), 0.0);
  EXPECT_DOUBLE_EQ(diff.get_y(), 0.0);
  EXPECT_DOUBLE_EQ(diff.get_z(), 0.0);

  // Refraction index
  EXPECT_DOUBLE_EQ(mat.get_refraction_index(), 1.5);
}
