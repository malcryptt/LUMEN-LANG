#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_auth_verify(int arg_count, Value *args) { return BoolValue(true); }

void register_pixel_auth(VM &vm) {
  vm.register_fn("auth_verify", pixel_auth_verify);
}

} // namespace stdlib
} // namespace lumen
