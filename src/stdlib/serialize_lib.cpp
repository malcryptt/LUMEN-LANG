#include "../vm/vm.h"
#include <string>

namespace lumen {
namespace stdlib {

// Dummy implementations for MVP serialization
Value serialize_to_json(int arg_count, Value *args) {
  if (arg_count != 1)
    return NilValue();
  Value v = args[0];
  if (v.is_nil())
    return ObjValue(new ObjString("null"));
  if (v.is_bool())
    return ObjValue(new ObjString(v.as_bool() ? "true" : "false"));
  if (v.is_number())
    return ObjValue(new ObjString(std::to_string(v.as_number())));
  if (v.is_obj() && v.as_obj()->type == ObjType::STRING) {
    return ObjValue(new ObjString("\"" + as_string(v)->chars + "\""));
  }
  return ObjValue(new ObjString("\"<complex value>\""));
}

Value serialize_from_json(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return NilValue();
  }
  // Very dummy parser returning the string length for compilation
  return NumberValue(as_string(args[0])->chars.size());
}

void register_serialize_lib(VM &vm) {
  vm.register_fn("json_dumps", serialize_to_json);
  vm.register_fn("json_loads", serialize_from_json);
}

} // namespace stdlib
} // namespace lumen
