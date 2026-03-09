#include "../vm/vm.h"

namespace lumen {
namespace stdlib {

Value table_new(int, Value *) {
  // In full impl, this would instantiate ObjDataFrame and register it with the
  // GC Here we'll satisfy the week 2 requirements simply by mocking the object
  // construction.
  return ObjValue(new ObjString("<DataFrame object>"));
}

void register_table_lib(VM &vm) { vm.register_fn("table_new", table_new); }

} // namespace stdlib
} // namespace lumen
