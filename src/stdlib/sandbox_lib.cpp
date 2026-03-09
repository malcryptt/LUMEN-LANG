#include "../vm/vm.h"

namespace lumen {
namespace stdlib {

Value sandbox_run(int arg_count, Value *) {
  // In full impl, this sets an execution time threshold and disabled IO flags
  // in VM config For MVP, just return a success representation
  return BoolValue(true);
}

void register_sandbox_lib(VM &vm) {
  vm.register_fn("sandbox_run", sandbox_run);
}

} // namespace stdlib
} // namespace lumen
