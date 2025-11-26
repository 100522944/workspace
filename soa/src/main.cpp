#include "../../common/include/render_core.hpp"
#include <string>
#include <vector>

using namespace std;

// --- 'main' is now OUTSIDE the anonymous namespace ---
// It must have external linkage to be the program entry point.
int main(int argc, char * argv[]) {  // <-- Ignore C-array warning here
  // Convert (argc, argv) into a std::vector<std::string>
  std::vector<std::string> const args(argv, argv + argc);

  // Pass the new vector to the core function
  return render_soa_core(args);
}
