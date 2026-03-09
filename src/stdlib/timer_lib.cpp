#include "../vm/vm.h"
#include <chrono>
#include <thread>

namespace lumen {
namespace stdlib {

Value timer_sleep(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_number()) {
    return BoolValue(false); // bad args
  }

  double seconds = args[0].as_number();
  std::this_thread::sleep_for(std::chrono::duration<double>(seconds));
  return BoolValue(true);
}

Value timer_now_ns(int arg_count, Value *args) {
  auto now = std::chrono::high_resolution_clock::now();
  auto duration = now.time_since_epoch();
  double ns =
      std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count();
  return NumberValue(ns);
}

void register_timer_lib(VM &vm) {
  vm.register_fn("sleep", timer_sleep);
  vm.register_fn("now_ns", timer_now_ns);
}

} // namespace stdlib
} // namespace lumen
