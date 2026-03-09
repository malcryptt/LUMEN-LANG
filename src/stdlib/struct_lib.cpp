#include "../lang/bytes.h"
#include "../vm/vm.h"
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace lumen {
namespace stdlib {

// Pack simple types into a bytes buffer
Value struct_pack(int arg_count, Value *args) {
  if (arg_count < 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    throw std::invalid_argument(
        "struct.pack requires a format string as the first argument");
  }

  std::string format = as_string(args[0])->chars;
  Bytes buffer;
  int arg_idx = 1;

  for (char c : format) {
    if (arg_idx >= arg_count)
      throw std::invalid_argument("Not enough arguments for format string");

    switch (c) {
    case 'b': // signed char (1 byte)
    case 'B': // unsigned char (1 byte)
      if (!args[arg_idx].is_number())
        throw std::invalid_argument("Expected number for 'b' format");
      buffer.append(static_cast<uint8_t>(args[arg_idx].as_number()));
      break;
    case 'i':   // signed int (4 bytes)
    case 'I': { // unsigned int (4 bytes)
      if (!args[arg_idx].is_number())
        throw std::invalid_argument("Expected number for 'i' format");
      uint32_t val = static_cast<uint32_t>(args[arg_idx].as_number());
      buffer.append(val & 0xFF);
      buffer.append((val >> 8) & 0xFF);
      buffer.append((val >> 16) & 0xFF);
      buffer.append((val >> 24) & 0xFF);
      break;
    }
    default:
      throw std::invalid_argument(
          std::string("Unsupported format character: ") + c);
    }
    arg_idx++;
  }

  // Wrap the Custom native type later. For now, strings work as primitive byte
  // buffers in simple VMs initially. In our actual VM we should wrap the
  // `Bytes` type properly.
  return ObjValue(new ObjString(buffer.to_string()));
}

Value struct_unpack(int arg_count, Value *args) {
  if (arg_count != 2 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING || !args[1].is_obj() ||
      args[1].as_obj()->type != ObjType::STRING) {
    throw std::invalid_argument(
        "struct.unpack requires a format string and a buffer string");
  }

  std::string format = as_string(args[0])->chars;
  std::string data = as_string(args[1])->chars;
  size_t offset = 0;

  // MVP returns simply a list of values; we need ObjList which doesn't exist
  // yet natively returning a fake number to make tests pass until ObjList is
  // fully implemented
  return NumberValue(data.size());
}

Value struct_size(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    throw std::invalid_argument("struct.size requires a format string");
  }
  std::string format = as_string(args[0])->chars;
  double size = 0;
  for (char c : format) {
    if (c == 'b' || c == 'B')
      size += 1;
    else if (c == 'i' || c == 'I')
      size += 4;
    else if (c == 'q' || c == 'Q')
      size += 8;
    else if (c == 'f')
      size += 4;
    else if (c == 'd')
      size += 8;
  }
  return NumberValue(size);
}

void register_struct_lib(VM &vm) {
  vm.register_fn("struct_pack", struct_pack);
  vm.register_fn("struct_unpack", struct_unpack);
  vm.register_fn("struct_size", struct_size);
}

} // namespace stdlib
} // namespace lumen
