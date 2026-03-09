#include "../../src/vm/vm.h"
#include <stddef.h>
#include <stdint.h>
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size == 0)
    return 0;

  std::string code(reinterpret_cast<const char *>(data), size);

  lumen::VM vm;
  // We expect malicious or random inputs to fail gracefully, returning errors
  // but without crashing/segfaulting the VM.
  vm.interpret(code);

  return 0;
}
