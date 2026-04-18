#include "../../src/stdlib/stdlib.h"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace lumen;

void install_package(const std::string &pkg) {
  std::cout << "Lumen Package Manager v0.1\n";
  std::cout << "Resolving package: " << pkg << "...\n";

  // Simulation of downloading from marketplace
  std::string url = "https://lumen-platform-beta.vercel.app/api/pkg/" + pkg;
  std::cout << "Downloading from " << url << "...\n";

  // Real implementation would use http_get or curl via FFI
  std::cout << "Installed: " << pkg << " to .lumen/packages/" << pkg << "\n";
}

int main(int argc, char **argv) {
  if (argc < 2) {
    std::cout << "Usage: lumen install <package-name>\n";
    return 1;
  }

  install_package(argv[1]);
  return 0;
}
