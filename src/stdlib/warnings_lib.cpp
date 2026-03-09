#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value warnings_warn(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return NilValue();
  }
  std::cerr << "Warning: " << as_string(args[0])->chars << "\n";
  return NilValue();
}

void register_warnings_lib(VM &vm) {
  vm.register_fn("warnings_warn", warnings_warn);
}

} // namespace stdlib
} // namespace lumen
