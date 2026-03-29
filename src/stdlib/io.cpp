#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value io_write(int arg_count, Value *args) {
  if (!VM::get_active()->caps.allows("io")) {
    VM::get_active()->runtime_error("Capability 'io' is required to write.");
    return NilValue();
  }
  if (arg_count > 0) {
    std::cout << args[0].to_string();
  }
  return NilValue();
}

void register_io(VM &vm) {
  if (vm.caps.allows("io")) {
    vm.register_fn("io_write", io_write);
  }
}

} // namespace stdlib
} // namespace lumen
