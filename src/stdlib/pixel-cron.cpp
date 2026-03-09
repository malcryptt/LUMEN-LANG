#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_cron_schedule(int arg_count, Value *args) {
  return BoolValue(true);
}

void register_pixel_cron(VM &vm) {
  vm.register_fn("cron_schedule", pixel_cron_schedule);
}

} // namespace stdlib
} // namespace lumen
