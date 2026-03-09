#include "../lang/bytes.h"
#include "../vm/vm.h"

namespace lumen {
namespace stdlib {

Value buffer_alloc(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_number())
    return NilValue();
  int size = static_cast<int>(args[0].as_number());
  Bytes b(size);
  return ObjValue(new ObjString(
      b.to_string())); // Stub passing as string until full ObjBytes integrates
}

void register_buffer_lib(VM &vm) {
  vm.register_fn("buffer_alloc", buffer_alloc);
}

} // namespace stdlib
} // namespace lumen
