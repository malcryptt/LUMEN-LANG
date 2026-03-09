#include "../vm/vm.h"
#include <string>

namespace lumen {
namespace stdlib {

Value inspect_type_of(int arg_count, Value *args) {
  if (arg_count != 1)
    return NilValue();
  Value v = args[0];
  if (v.is_nil())
    return ObjValue(new ObjString("nil"));
  if (v.is_bool())
    return ObjValue(new ObjString("bool"));
  if (v.is_number())
    return ObjValue(new ObjString("number"));
  if (v.is_obj()) {
    switch (v.as_obj()->type) {
    case ObjType::STRING:
      return ObjValue(new ObjString("string"));
    case ObjType::FUNCTION:
      return ObjValue(new ObjString("function"));
    case ObjType::CLOSURE:
      return ObjValue(new ObjString("closure"));
    case ObjType::CLASS:
      return ObjValue(new ObjString("class"));
    case ObjType::INSTANCE:
      return ObjValue(new ObjString("instance"));
    case ObjType::NATIVE_FN:
      return ObjValue(new ObjString("native"));
    default:
      return ObjValue(new ObjString("object"));
    }
  }
  return ObjValue(new ObjString("unknown"));
}

Value inspect_source(int arg_count, Value *args) {
  if (arg_count != 1)
    return NilValue();
  if (args[0].is_obj() && args[0].as_obj()->type == ObjType::CLOSURE) {
    ObjClosure *closure = static_cast<ObjClosure *>(args[0].as_obj());
    // Simple mock returning the function name since we don't store source yet
    return ObjValue(
        new ObjString("source of " + closure->function->to_string()));
  }
  return NilValue();
}

void register_inspect_lib(VM &vm) {
  vm.register_fn("inspect_type_of", inspect_type_of);
  vm.register_fn("inspect_source", inspect_source);
}

} // namespace stdlib
} // namespace lumen
