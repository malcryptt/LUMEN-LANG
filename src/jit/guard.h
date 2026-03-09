#pragma once

#include "../vm/vm.h"
#include "ir.h"
#include <vector>

namespace lumen {

class PointOfBailout {
public:
  int bytecode_offset;
  // Maps physical registers to expected VM virtual registers
  // So when we bail out, we can restore the interpreter `registers` array
  std::vector<int> register_map;
};

// Subroutine injected into the code cache per function that jumps back to Tier
// 0
extern "C" void deopt_handler(void *context);

class GuardManager {
public:
  // Insert jump to deopt handler if type doesn't match
  void emit_guard(class CodeGenX86 *codegen, int val_reg, IRType expected_type,
                  PointOfBailout meta);
};

// Compiles a Lumen function to Tier-3 (JIT) using the pipeline
bool compile_to_native(VM *vm, ObjFunction *function);

} // namespace lumen
