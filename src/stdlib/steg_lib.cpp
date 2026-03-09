#include "../vm/vm.h"
#include <string>

namespace lumen {
namespace stdlib {

// Very naive LSB extract for MVP
Value steg_extract_lsb(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return NilValue();
  }
  std::string data = as_string(args[0])->chars;
  std::string extracted = "";

  for (size_t i = 0; i + 8 <= data.size(); i += 8) {
    char c = 0;
    for (int j = 0; j < 8; j++) {
      c |= ((data[i + j] & 1) << (7 - j));
    }
    if (c == '\0')
      break;
    extracted += c;
  }
  return ObjValue(new ObjString(extracted));
}

void register_steg_lib(VM &vm) {
  vm.register_fn("steg_extract_lsb", steg_extract_lsb);
}

} // namespace stdlib
} // namespace lumen
