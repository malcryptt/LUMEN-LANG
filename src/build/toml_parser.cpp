#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>

namespace lumen {
namespace build {

// Basic MVP lumen.toml [build] section parser
std::unordered_map<std::string, std::string>
parse_lumen_toml(const std::string &filepath) {
  std::unordered_map<std::string, std::string> config;
  std::ifstream file(filepath);
  if (!file.is_open())
    return config;

  std::string line;
  bool in_build_section = false;

  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#')
      continue;

    if (line[0] == '[') {
      in_build_section = (line.find("[build]") != std::string::npos);
      continue;
    }

    if (in_build_section) {
      auto pos = line.find('=');
      if (pos != std::string::npos) {
        std::string key = line.substr(0, pos);
        std::string val = line.substr(pos + 1);

        // Trim
        key.erase(0, key.find_first_not_of(" \t\"'"));
        key.erase(key.find_last_not_of(" \t\"'") + 1);
        val.erase(0, val.find_first_not_of(" \t\"'"));
        val.erase(val.find_last_not_of(" \t\"'") + 1);

        config[key] = val;
      }
    }
  }
  return config;
}

} // namespace build
} // namespace lumen
