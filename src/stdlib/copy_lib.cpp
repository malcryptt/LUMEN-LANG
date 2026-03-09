#include "../vm/vm.h"

namespace lumen {
namespace stdlib {

// For MVP, strings and numbers are already passed by value / immutable ref.
// Deep copy only matters when we implement Lists and Maps properly.
Value copy_shallow(int arg_count, Value *args) {
  if (arg_count != 1)
    return NilValue();
  return args[0]; // Stub
}

Value copy_deep(int arg_count, Value *args) {
  if (arg_count != 1)
    return NilValue();
  return args[0]; // Stub
}

void register_copy_lib(VM &vm) {
  vm.register_fn("copy_shallow", copy_shallow);
  vm.register_fn("copy_deep", copy_deep);
}

} // namespace stdlib
} // namespace lumen
