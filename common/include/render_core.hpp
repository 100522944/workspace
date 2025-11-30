#pragma once

#include <string>
#include <vector>

/// Rendering function for the Array-Of-Structures (AOS) implementation.
///
/// This is the function invoked by main() and by the test suite.
/// It parses the command-line arguments, loads the scene and launches the renderer.
int render_aos_core(std::vector<std::string> const & args);

/// Rendering function for the Structure-Of-Arrays (SOA) implementation.
///
/// This is the function invoked by main() and by the test suite.
/// It parses the command-line arguments, loads the scene and launches the renderer.
int render_soa_core(std::vector<std::string> const & args);
