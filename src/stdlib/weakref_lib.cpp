#include "../vm/vm.h"

namespace lumen {
namespace stdlib {

// Stub, requires deep ObjType::WEAK_REF tracking inside GC mark phase to clear
// if unmarked
Value weakref_new(int arg_count, Value *args) {
  if (arg_count != 1)
    return NilValue();
  return ObjValue(new ObjString("<WeakRef>"));
}

void register_weakref_lib(VM &vm) { vm.register_fn("weakref", weakref_new); }

} // namespace stdlib
} // namespace lumen
