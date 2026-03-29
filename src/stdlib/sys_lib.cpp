#include "../vm/vm.h"
#include <string>

#ifdef __linux__
#define PLATFORM "linux"
#elif _WIN32
#define PLATFORM "windows"
#elif __APPLE__
#define PLATFORM "macos"
#else
#define PLATFORM "unknown"
#endif

namespace lumen {
namespace stdlib {

Value sys_version(int, Value *) {
  return ObjValue(new ObjString("Lumen 2.0.0 MVP"));
}

Value sys_platform(int, Value *) { return ObjValue(new ObjString(PLATFORM)); }

Value sys_gc_collect(int, Value *args) { return NilValue(); }

Value sys_capability_check(int, Value *args) {
  if (args[0].is_obj() && args[0].as_obj()->type == ObjType::STRING) {
    std::string cap = as_string(args[0])->chars;
    return BoolValue(VM::get_active()->caps.allows(cap));
  }
  return BoolValue(false);
}

void register_sys_lib(VM &vm) {
  vm.register_fn("sys_version", sys_version);
  vm.register_fn("sys_platform", sys_platform);
  vm.register_fn("sys_gc_collect", sys_gc_collect);
  vm.register_fn("sys_capability_check", sys_capability_check);
}

} // namespace stdlib
} // namespace lumen
