// render-aos.hpp
#pragma once

#include <string>
#include <vector>

/** * Core rendering entry point.
 * This is the function we will test.
 */
int render_aos_core(std::vector<std::string> const & args);
int render_soa_core(std::vector<std::string> const & args);
