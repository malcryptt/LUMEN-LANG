#include "../vm/vm.h"
#include <iostream>
#include <string>

namespace lumen {
namespace stdlib {

Value ssh_exec(int arg_count, Value *args) {
  if (arg_count != 4)
    return BoolValue(false);
  std::cout << "[SSH] Executing command remotely...\n";
  return BoolValue(true);
}

void register_ssh_lib(VM &vm) { vm.register_fn("ssh_exec", ssh_exec); }

} // namespace stdlib
} // namespace lumen
