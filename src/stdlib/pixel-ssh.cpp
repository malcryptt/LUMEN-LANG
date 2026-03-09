#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_ssh_deploy(int arg_count, Value *args) { return BoolValue(true); }

void register_pixel_ssh(VM &vm) {
  vm.register_fn("ssh_deploy", pixel_ssh_deploy);
}

} // namespace stdlib
} // namespace lumen
