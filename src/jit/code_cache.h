#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace lumen {

class CodeCache {
public:
  CodeCache();
  ~CodeCache();

  // Copies machine code into executable memory and returns function pointer
  void *commit_code(const std::vector<uint8_t> &code);

private:
  uint8_t *memory;
  size_t capacity;
  size_t allocated;
};

// Global code cache instance for the VM
extern CodeCache jit_code_cache;

} // namespace lumen
