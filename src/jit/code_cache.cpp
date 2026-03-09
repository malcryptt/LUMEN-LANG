#include "code_cache.h"
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <sys/mman.h>

namespace lumen {

CodeCache jit_code_cache;

CodeCache::CodeCache() {
  capacity = 1024 * 1024 * 4; // 4MB JIT cache for MVP
  allocated = 0;

  // Allocate W^X compatible block (RW at first, then RX)
  memory =
      static_cast<uint8_t *>(mmap(nullptr, capacity, PROT_READ | PROT_WRITE,
                                  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));

  if (memory == MAP_FAILED) {
    throw std::runtime_error("Failed to allocate executable memory for JIT.");
  }
}

CodeCache::~CodeCache() {
  if (memory != MAP_FAILED) {
    munmap(memory, capacity);
  }
}

void *CodeCache::commit_code(const std::vector<uint8_t> &code) {
  if (allocated + code.size() > capacity) {
    throw std::runtime_error("JIT Code Cache exhaustion.");
  }

  void *ptr = memory + allocated;

  // Switch to WRITABLE
  mprotect(memory, capacity, PROT_READ | PROT_WRITE);

  // Copy code bytes
  std::memcpy(ptr, code.data(), code.size());

  // Switch to EXECUTABLE
  mprotect(memory, capacity, PROT_READ | PROT_EXEC);

  allocated += code.size();
  return ptr;
}

} // namespace lumen
