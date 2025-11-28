// render_aos_test.cpp

#include <gtest/gtest.h>
#include <iostream>
#include <string>
#include <vector>

// 1. Include the header file we created.
// This gives us the declaration for render_aos_core.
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
class RenderAosTest : public ::testing::Test { };

/**
 * @test PrintsUsageOnInvalidArgCount_1_2_4
 * (Simulates 1 argument: "./render_aos")
 */
TEST_F(RenderAosTest, PrintsUsageOnInvalidArgCount_1) {
  std::vector<std::string> const args = {"./render_aos"};

  CaptureStderr capture;  // Start capturing cerr
  int const result         = render_aos_core(args);
  std::string const output = capture.GetString();  // Get captured output

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Usage:"), std::string::npos);
}

/**
 * @test PrintsUsageOnInvalidArgCount_1_2_4
 * (Simulates 2 arguments: "./render_aos config.txt")
 */
TEST_F(RenderAosTest, PrintsUsageOnInvalidArgCount_2) {
  std::vector<std::string> const args = {"./render_aos", "config.txt"};

  CaptureStderr capture;
  int const result         = render_aos_core(args);
  std::string const output = capture.GetString();

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Usage:"), std::string::npos);
}

/**
 * @test PrintsUsageOnInvalidArgCount_1_2_4
 * (Simulates 5 arguments, which is also invalid)
 */
TEST_F(RenderAosTest, PrintsUsageOnInvalidArgCount_5) {
  std::vector<std::string> const args = {"./render_aos", "config.txt", "scene.txt", "output.ppm",
                                         "extra-arg"};

  CaptureStderr capture;
  int const result         = render_aos_core(args);
  std::string const output = capture.GetString();

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Usage:"), std::string::npos);
}

/**
 * @test ReportsConfigReadErrorWhenPathsAreUnusable
 * (Simulates 4 arguments, but the config file path is bad)
 */
TEST_F(RenderAosTest, ReportsConfigReadErrorWhenPathsAreUnusable) {
  std::vector<std::string> const args = {"./render_aos",
                                         "this/path/does/not/exist.txt",  // The invalid path
                                         "scene.txt", "output.ppm"};

  CaptureStderr capture;
  int const result         = render_aos_core(args);
  std::string const output = capture.GetString();

  EXPECT_EQ(result, 1);
  EXPECT_NE(output.find("Error: failed to read render configuration file"), std::string::npos);
}
