#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_metrics_inc(int arg_count, Value *args) { return BoolValue(true); }

Value pixel_metrics_observe(int arg_count, Value *args) {
  return BoolValue(true);
}

void register_pixel_metrics(VM &vm) {
  vm.register_fn("metrics_inc", pixel_metrics_inc);
  vm.register_fn("metrics_observe", pixel_metrics_observe);
}

} // namespace stdlib
} // namespace lumen
