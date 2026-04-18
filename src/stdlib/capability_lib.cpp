#include "../vm/vm.h"
#include <string>

namespace lumen {
namespace stdlib {

Value capability_supports(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return BoolValue(false);
  }
  std::string cap = as_string(args[0])->chars;
  // Basic implementation: support "net", "io", "math", "crypto"
  if (cap == "net" || cap == "io" || cap == "math" || cap == "crypto") {
    return BoolValue(true);
  }
  return BoolValue(false);
}

void register_capability_lib(VM &vm) {
  vm.register_fn("capability_supports", capability_supports);
}

} // namespace stdlib
} // namespace lumen
