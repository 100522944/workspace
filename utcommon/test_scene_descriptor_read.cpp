#include <filesystem>  // For fs::path and file operations
#include <fstream>     // For std::ofstream
#include <gtest/gtest.h>
#include <stdexcept>     // For std::runtime_error
#include <string>        // For std::string
#include <system_error>  // For std::error_code
#include <vector>        // For std::vector

// Include all the necessary headers for your scene
#include "../common/include/image_generation_read.hpp"
#include "../common/include/scene_descriptor_read.hpp"

namespace fs = std::filesystem;

// Use the global RenderConfiguration
using ::RenderConfiguration;
// Use the types from your 'render' namespace
using render::load_scene_from_file;
using render::SceneData;

// Test Fixture for creating/deleting temporary files
class SceneParserFileTest : public ::testing::Test {
protected:
  RenderConfiguration config;
  std::vector<fs::path> temp_files;  // Keep track of files to delete

  // This helper function creates a temp file and writes content to it
  fs::path create_temp_scene_file(std::string const & content) {
    // Create a unique-ish filename
    std::string const filename = "test_scene_" + std::to_string(temp_files.size()) + ".txt";
    fs::path path              = fs::temp_directory_path() / filename;

    // Write the content to the file
    std::ofstream out_file(path);
    out_file << content;
    out_file.close();  // Flush and close

    // Add to our list for cleanup
    temp_files.push_back(path);
    return path;
  }

  // TearDown is called after each test
  void TearDown() override {
    // Delete all temporary files we created
    for (auto const & path : temp_files) {
      std::error_code ec;  // To prevent exceptions on failure
      fs::remove(path, ec);
    }
  }
};

// Test 1: The "Happy Path" - a valid scene file
TEST_F(SceneParserFileTest, ParseValidScene) {
  std::string const content = "matte: Ground 0.8 0.8 0.0\n"
                              "metal: SphereMat 0.7 0.6 0.5 0.2\n"
                              "refractive: Glass 1.5\n"
                              "\n"       // Blank line
                              "  \t \n"  // Whitespace line
                              "sphere: 0 -1000.5 -1 1000 Ground\n"
                              "sphere: 0 1 0 1.0 Glass\n"
                              "cylinder: -2 1 -2 0.5 0 2 0 SphereMat\n";

  fs::path const file = create_temp_scene_file(content);

  SceneData scene;
  ASSERT_NO_THROW(scene = load_scene_from_file(file.string(), config));

  // Check that everything was loaded correctly
  ASSERT_EQ(scene.materials.size(), 3);
  ASSERT_EQ(scene.spheres.size(), 2);
  ASSERT_EQ(scene.cylinders.size(), 1);
  ASSERT_TRUE(scene.materials.count("Ground"));
  ASSERT_DOUBLE_EQ(scene.spheres[0].get_radius(), 1000.0);
}

// Test 2: Throw on an unknown label
TEST_F(SceneParserFileTest, ThrowOnUnknownLabel) {
  fs::path const file = create_temp_scene_file("triangle: 0 0 0 1 1 0 Mat\n");
  ASSERT_THROW(load_scene_from_file(file.string(), config), std::runtime_error);
}

// Test 3: Throw on duplicate material names
TEST_F(SceneParserFileTest, ThrowOnDuplicateMaterial) {
  std::string const content = "matte: MyMat 0.5 0.5 0.5\n"
                              "metal: MyMat 0.8 0.8 0.8 0.1\n";  // Duplicate
  fs::path const file       = create_temp_scene_file(content);
  ASSERT_THROW(load_scene_from_file(file.string(), config), std::runtime_error);
}

// Test 4: Throw when an object uses a missing material
TEST_F(SceneParserFileTest, ThrowOnMissingMaterial) {
  std::string const content = "matte: Ground 0.8 0.8 0.8\n"
                              "sphere: 0 0 0 1 Sky\n";  // "Sky" material is not defined
  fs::path const file       = create_temp_scene_file(content);
  ASSERT_THROW(load_scene_from_file(file.string(), config), std::runtime_error);
}

// Test 5: Throw when there is extra data on a line
TEST_F(SceneParserFileTest, ThrowOnExtraData) {
  std::string const content = "matte: Ground 0.8 0.8 0.8 extra_token\n";
  fs::path const file       = create_temp_scene_file(content);
  ASSERT_THROW(load_scene_from_file(file.string(), config), std::runtime_error);
}

// Test 6: Throw on missing parameters
TEST_F(SceneParserFileTest, ThrowOnMissingParameters) {
  std::string const content = "metal: Shiny 0.8 0.8 0.8\n";  // Metal missing diffusion
  fs::path const file       = create_temp_scene_file(content);
  ASSERT_THROW(load_scene_from_file(file.string(), config), std::runtime_error);
}

// Test 7: Throw on invalid values (like negative radius)
TEST_F(SceneParserFileTest, ThrowOnInvalidValues) {
  std::string const content = "matte: Ground 0.8 0.8 0.8\n"
                              "sphere: 0 0 0 -5.0 Ground\n";  // Invalid radius
  fs::path const file       = create_temp_scene_file(content);

  // The parser check will throw std::runtime_error
  ASSERT_THROW(load_scene_from_file(file.string(), config), std::runtime_error);
}

// Test 8: Cylinder using a missing material should also fail
TEST_F(SceneParserFileTest, ThrowOnMissingMaterialForCylinder) {
  std::string const content = "matte: Ground 0.8 0.8 0.8\n"
                              // "MetalMat" is not defined
                              "cylinder: 0 0 0 1.0 0 1 0 MetalMat\n";
  fs::path const file = create_temp_scene_file(content);
  ASSERT_THROW(load_scene_from_file(file.string(), config), std::runtime_error);
}

// Test 9: Extra data after a sphere definition should be rejected
TEST_F(SceneParserFileTest, ThrowOnSphereExtraData) {
  std::string const content = "matte: Ground 0.8 0.8 0.8\n"
                              "sphere: 0 0 0 1.0 Ground extra\n";
  fs::path const file       = create_temp_scene_file(content);
  ASSERT_THROW(load_scene_from_file(file.string(), config), std::runtime_error);
}

// Test 10: Extra data after a cylinder definition should be rejected
TEST_F(SceneParserFileTest, ThrowOnCylinderExtraData) {
  std::string const content = "matte: Ground 0.8 0.8 0.8\n"
                              "cylinder: 0 0 0 1.0 0 1 0 Ground extra\n";
  fs::path const file       = create_temp_scene_file(content);
  ASSERT_THROW(load_scene_from_file(file.string(), config), std::runtime_error);
}

// Test 11: Invalid cylinder radius (<= 0) should throw
TEST_F(SceneParserFileTest, ThrowOnInvalidCylinderRadius) {
  std::string const content = "matte: Ground 0.8 0.8 0.8\n"
                              "cylinder: 0 0 0 -1.0 0 1 0 Ground\n";  // Negative radius
  fs::path const file       = create_temp_scene_file(content);
  ASSERT_THROW(load_scene_from_file(file.string(), config), std::runtime_error);
}

// Test 12: Loading from a non-existing file should throw immediately
TEST_F(SceneParserFileTest, ThrowWhenSceneFileDoesNotExist) {
  fs::path const non_existing =
      fs::temp_directory_path() / "scene_file_that_does_not_exist_12345.txt";

  ASSERT_THROW(load_scene_from_file(non_existing.string(), config), std::runtime_error);
}
