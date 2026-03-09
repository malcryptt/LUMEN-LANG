#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

// Simple mock for MVP
Value pixel_redis_set(int arg_count, Value *args) {
  if (arg_count != 2)
    return BoolValue(false);
  return BoolValue(true);
}

Value pixel_redis_get(int arg_count, Value *args) {
  if (arg_count != 1)
    return NilValue();
  return ObjValue(new ObjString("mock_redis_value"));
}

void register_pixel_redis(VM &vm) {
  vm.register_fn("redis_set", pixel_redis_set);
  vm.register_fn("redis_get", pixel_redis_get);
}

} // namespace stdlib
} // namespace lumen
