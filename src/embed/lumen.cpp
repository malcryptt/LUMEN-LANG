#include "lumen.h"
#include "../stdlib/stdlib.h"
#include "../vm/vm.h"

namespace lumen {

Runtime::Runtime() {
  vm = new VM();
  // Mount all v2.0 standard library functions globally by default
  stdlib::register_all_stdlib(*vm);
}

Runtime::~Runtime() { delete vm; }

bool Runtime::execute(const std::string &code) {
  // Requires hooking up Compiler here instead of executing dummy string
  InterpretResult res = vm->interpret(code);
  return res == InterpretResult::OK;
}

// Stub - properly expects a lumen NativeFunction signature
void Runtime::bind_function(const std::string &name, void *fn_ptr) {
  vm->register_fn(name, reinterpret_cast<Value (*)(int, Value *)>(fn_ptr));
}

void Runtime::allow_io(bool allowed) { io_enabled = allowed; }
void Runtime::allow_net(bool allowed) { net_enabled = allowed; }
void Runtime::allow_ffi(bool allowed) { ffi_enabled = allowed; }

} // namespace lumen
