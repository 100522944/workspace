// render-soa_test.cpp

#include <gtest/gtest.h>
#include <iostream>
#include <string>
#include <vector>

// 1. Include the header file we created.
// This gives us the declaration for render_soa_core.
#include "../common/include/render_core.hpp"  // (Adjust path if needed)

// --- GTest STDOUT/STDERR Capture ---
// Helper class to capture output from cerr
class CaptureStderr {
public:
  CaptureStderr() : old_buf_(std::cerr.rdbuf()) { std::cerr.rdbuf(buffer_.rdbuf()); }

  ~CaptureStderr() { std::cerr.rdbuf(old_buf_); }

  // By deleting these, we fix the C++ Core Guideline warning.
  // This class is now non-copyable and non-movable.
  CaptureStderr(CaptureStderr const &)             = delete;
  CaptureStderr & operator=(CaptureStderr const &) = delete;
  CaptureStderr(CaptureStderr &&)                  = delete;
  CaptureStderr & operator=(CaptureStderr &&)      = delete;

  std::string GetString() { return buffer_.str(); }

private:
  std::stringstream buffer_;
  std::streambuf * old_buf_;
};

// Test fixture
class RenderSOATest : public ::testing::Test { };

/**
 * @test PrintsUsageOnInvalidArgCount_0
 * (Simulates 1 argument: "./render-soa")
 */
TEST_F(RenderSOATest, PrintsUsageOnInvalidArgCount_1) {
  std::vector<std::string> const args = {"./render_soa"};

  CaptureStderr capture;  // Start capturing cerr
  int const result         = render_soa_core(args);
  std::string const output = capture.GetString();  // Get captured output

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Usage:"), std::string::npos);
}

/**
 * @test PrintsUsageOnInvalidArgCount_1_2_4
 * (Simulates 2 arguments: "./render-soa config.txt")
 */
TEST_F(RenderSOATest, PrintsUsageOnInvalidArgCount_2) {
  std::vector<std::string> const args = {"./render_soa", "config.txt"};

  CaptureStderr capture;
  int const result         = render_soa_core(args);
  std::string const output = capture.GetString();

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Usage:"), std::string::npos);
}

/**
 * @test PrintsUsageOnInvalidArgCount_1_2_4
 * (Simulates 5 arguments, which is also invalid)
 */
TEST_F(RenderSOATest, PrintsUsageOnInvalidArgCount_5) {
  std::vector<std::string> const args = {"./render_soa", "config.txt", "scene.txt", "output.ppm",
                                         "extra-arg"};

  CaptureStderr capture;
  int const result         = render_soa_core(args);
  std::string const output = capture.GetString();

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Usage:"), std::string::npos);
}

/**
 * @test ReportsConfigReadErrorWhenPathsAreUnusable
 * (Simulates 4 arguments, but the config file path is bad)
 */
TEST_F(RenderSOATest, ReportsConfigReadErrorWhenPathsAreUnusable) {
  std::vector<std::string> const args = {"./render_soa",
                                         "this/path/does/not/exist.txt",  // The invalid path
                                         "scene.txt", "output.ppm"};

  CaptureStderr capture;
  int const result         = render_soa_core(args);
  std::string const output = capture.GetString();

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Error: failed to read render configuration file"), std::string::npos);
}
