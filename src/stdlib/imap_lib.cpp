#include "../vm/vm.h"
#include <iostream>
#include <string>

namespace lumen {
namespace stdlib {

Value imap_fetch(int arg_count, Value *args) {
  if (arg_count != 4)
    return BoolValue(false);
  std::cout << "[IMAP] Fetching emails...\n";
  // Mocks return a single message struct ID
  return NumberValue(1);
}

void register_imap_lib(VM &vm) { vm.register_fn("imap_fetch", imap_fetch); }

} // namespace stdlib
} // namespace lumen
