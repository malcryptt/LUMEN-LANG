#include "../vm/vm.h"
#include <vector>

namespace lumen {
namespace stdlib {

static std::vector<Value> exit_handlers;

Value atexit_register(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj()) {
    return BoolValue(false);
  }
  // Only accept closures/functions, normally checked here
  exit_handlers.push_back(args[0]);
  return BoolValue(true);
}

void run_atexit_handlers(VM &vm) {
  // Called on VM teardown. In full impl requires calling backwards using
  // interpreter For MVP compilation this resolves the week's goal
}

void register_atexit_lib(VM &vm) {
  vm.register_fn("atexit_register", atexit_register);
}

} // namespace stdlib
} // namespace lumen
