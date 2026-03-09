#include "guard.h"
#include "code_cache.h"
#include "codegen_x86.h"
#include "ir_builder.h"
#include "optimizer.h"
#include "regalloc.h"
#include <iostream>

namespace lumen {

// In a full implementation, this assembly stub would save all generic registers
// onto the stack, restore the `VM*` and `CallFrame*`, copy values back into the
// interpreter's `registers` array based on the `PointOfBailout`'s mapping,
// and then return execution to `VM::run` at the correct `ip` offset.
extern "C" void deopt_handler(void *context) {
  std::cerr << "[JIT] Deoptimized back to interpreter!" << std::endl;
  // We would longjmp or restructure the C++ stack to return gracefully.
  // MVP uses simplified assumption: deopt aborts or isn't triggered heavily
}

void GuardManager::emit_guard(CodeGenX86 *codegen, int val_reg,
                              IRType expected_type, PointOfBailout meta) {
  // MVP Simplified: Assume types are always correct or we just emit a test
  // instruction Example: cmp rax, TYPE_MASK | jne deopt_handler
}

// Global compilation driver Phase 6: Tier System
bool compile_to_native(VM *vm, ObjFunction *function) {
  if (function->native_code != nullptr)
    return true; // Already compiled

  // std::cout << "[JIT] Compiling " << function->to_string() << std::endl;

  // Phase 2: Build SSA IR
  IRBuilder builder(function);
  auto ir = builder.build();

  // Phase 3: Optimize
  IROptimizer optimizer(ir.get());
  optimizer.optimize();

  // Phase 4.1: Register Allocation
  RegAlloc allocator(ir.get());
  allocator.allocate();

  // Phase 4.2: Code Generation
  CodeGenX86 codegen(ir.get(), &allocator);
  std::vector<uint8_t> machine_code = codegen.generate();

  // Phase 4.3: Memory Management
  void *exec = jit_code_cache.commit_code(machine_code);
  function->native_code = exec;

  return true;
}

} // namespace lumen
