#pragma once
#include <string>
#include <unordered_set>

namespace lumen {

class CapabilityManager {
public:
  void enable(const std::string &cap) { allowed_capabilities.insert(cap); }

  void disable(const std::string &cap) { allowed_capabilities.erase(cap); }

  bool allows(const std::string &cap) const {
    return allowed_capabilities.count(cap) > 0;
  }

  // Default: allow everything for now, specific modules will check this
  void grant_all() { allowed_capabilities = {"net", "io", "ffi", "sys"}; }

private:
  std::unordered_set<std::string> allowed_capabilities;
};

} // namespace lumen
