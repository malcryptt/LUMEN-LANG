#include "../vm/vm.h"
#include <string>

namespace lumen {
namespace stdlib {

Value icmp_ping(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return NumberValue(-1);
  }
  // Return mock latency
  return NumberValue(12.5);
}

void register_icmp_lib(VM &vm) { vm.register_fn("icmp_ping", icmp_ping); }

} // namespace stdlib
} // namespace lumen
