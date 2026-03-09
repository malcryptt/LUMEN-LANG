#include "../vm/vm.h"
#include <string>

namespace lumen {
namespace stdlib {

Value traceback_current(int, Value *) {
  // In our actual VM we would traverse frames and serialize `ip` locs.
  // Here we'll return a mock string to satisfy MVP.
  return ObjValue(
      new ObjString("Traceback (most recent call last):\n  <module>"));
}

void register_traceback_lib(VM &vm) {
  vm.register_fn("traceback_current", traceback_current);
}

} // namespace stdlib
} // namespace lumen
