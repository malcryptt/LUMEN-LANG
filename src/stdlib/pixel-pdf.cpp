#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_pdf_from_html(int arg_count, Value *args) {
  return ObjValue(new ObjString("<pdf bytes>"));
}

void register_pixel_pdf(VM &vm) {
  vm.register_fn("pdf_from_html", pixel_pdf_from_html);
}

} // namespace stdlib
} // namespace lumen
