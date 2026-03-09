#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_mail_send_bulk(int arg_count, Value *args) {
  return NumberValue(1); // sent count
}

void register_pixel_mail(VM &vm) {
  vm.register_fn("mail_send_bulk", pixel_mail_send_bulk);
}

} // namespace stdlib
} // namespace lumen
