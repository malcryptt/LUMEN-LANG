#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_i18n_translate(int arg_count, Value *args) {
  if (arg_count != 2)
    return NilValue();
  return args[0]; // just return key for stub
}

void register_pixel_i18n(VM &vm) {
  vm.register_fn("i18n_translate", pixel_i18n_translate);
}

} // namespace stdlib
} // namespace lumen
