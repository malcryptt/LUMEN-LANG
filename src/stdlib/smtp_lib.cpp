#include "../vm/vm.h"
#include <iostream>
#include <string>

namespace lumen {
namespace stdlib {

Value smtp_send(int arg_count, Value *args) {
  if (arg_count != 4 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING || // server
      !args[1].is_obj() || args[1].as_obj()->type != ObjType::STRING || // from
      !args[2].is_obj() || args[2].as_obj()->type != ObjType::STRING || // to
      !args[3].is_obj() || args[3].as_obj()->type != ObjType::STRING) { // body
    return BoolValue(false);
  }

  // In full impl we map to libcurl or raw sockets with OpenSSL
  std::string server = as_string(args[0])->chars;
  std::string to_addr = as_string(args[2])->chars;
  std::cout << "[SMTP] Connecting to " << server << " to send to " << to_addr
            << "\n";
  return BoolValue(true);
}

void register_smtp_lib(VM &vm) { vm.register_fn("smtp_send", smtp_send); }

} // namespace stdlib
} // namespace lumen
