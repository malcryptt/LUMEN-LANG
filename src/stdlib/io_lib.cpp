#include "../vm/vm.h"
#include <fstream>
#include <iostream>
#include <string>

namespace lumen {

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

void register_io_lib(VM *vm) {
  vm->register_fn("io_read", io_read);
  vm->register_fn("io_write", io_write);
}

} // namespace lumen
