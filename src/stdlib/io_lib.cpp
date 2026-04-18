#include "../vm/vm.h"
#include <fstream>
#include <iostream>
#include <string>

namespace lumen {
namespace stdlib {

Value io_read(int arg_count, Value *args) {
  if (arg_count < 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return NilValue();
  }
  std::string path = as_string(args[0])->chars;
  std::ifstream file(path);
  if (!file.is_open()) {
    return NilValue();
  }
  std::string content((std::istreambuf_iterator<char>(file)),
                      std::istreambuf_iterator<char>());
  return ObjValue(new ObjString(content));
}

Value io_write(int arg_count, Value *args) {
  if (arg_count < 2 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING || !args[1].is_obj() ||
      args[1].as_obj()->type != ObjType::STRING) {
    return BoolValue(false);
  }
  std::string path = as_string(args[0])->chars;
  std::string content = as_string(args[1])->chars;
  std::ofstream file(path);
  if (!file.is_open()) {
    return BoolValue(false);
  }
  file << content;
  return BoolValue(true);
}

Value io_println(int arg_count, Value *args) {
  for (int i = 0; i < arg_count; i++) {
    std::cout << args[i].to_string();
    if (i < arg_count - 1)
      std::cout << " ";
  }
  std::cout << std::endl;
  return NilValue();
}

void register_io_lib(VM &vm) {
  vm.register_fn("io_read", io_read);
  vm.register_fn("io_write", io_write);
  vm.register_fn("io_println", io_println);
}

} // namespace stdlib
} // namespace lumen
