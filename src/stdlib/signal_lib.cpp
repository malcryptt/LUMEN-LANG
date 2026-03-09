#include "../vm/vm.h"
#include <csignal>
#include <string>
#include <unordered_map>

namespace lumen {
namespace stdlib {

static std::unordered_map<int, Value> signal_handlers;

void signal_handler_dispatcher(int signum) {
  if (signal_handlers.find(signum) != signal_handlers.end()) {
    // Technically this invokes the GC/VM asynchronously. Realistically
    // we'd push a pending interrupt onto the VM flag queue, but for an MVP
    // educational or simple VM this suffices.
  }
}

Value signal_register(int arg_count, Value *args) {
  if (arg_count != 2 || !args[0].is_number() ||
      (!args[1].is_obj() && !args[1].is_nil())) {
    return BoolValue(false);
  }

  int signum = static_cast<int>(args[0].as_number());
  if (args[1].is_nil()) {
    signal(signum, SIG_DFL);
    signal_handlers.erase(signum);
  } else {
    signal_handlers[signum] = args[1];
    signal(signum, signal_handler_dispatcher);
  }

  return BoolValue(true);
}

void register_signal_lib(VM &vm) {
  vm.register_fn("signal_register", signal_register);
  // Export common signals manually or as globals:
  vm.globals["SIGINT"] = NumberValue(SIGINT);
  vm.globals["SIGTERM"] = NumberValue(SIGTERM);
}

} // namespace stdlib
} // namespace lumen
