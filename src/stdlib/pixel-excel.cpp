#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_excel_read(int arg_count, Value *args) {
  return ObjValue(new ObjString("<excel grid>"));
}

void register_pixel_excel(VM &vm) {
  vm.register_fn("excel_read", pixel_excel_read);
}

} // namespace stdlib
} // namespace lumen
