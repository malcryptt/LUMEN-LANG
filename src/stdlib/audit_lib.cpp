#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value audit_log(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return BoolValue(false);
  }
  // Append to read-only tamper evident log or emit event
  std::cout << "[AUDIT] " << as_string(args[0])->chars << "\n";
  return BoolValue(true);
}

void register_audit_lib(VM &vm) { vm.register_fn("audit_log", audit_log); }

} // namespace stdlib
} // namespace lumen
