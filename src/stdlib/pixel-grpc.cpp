#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_grpc_call(int arg_count, Value *args) { return BoolValue(true); }

void register_pixel_grpc(VM &vm) {
  vm.register_fn("grpc_call", pixel_grpc_call);
}

} // namespace stdlib
} // namespace lumen
