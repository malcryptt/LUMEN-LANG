#include "../vm/vm.h"
#include <cmath>

namespace lumen {
namespace stdlib {

Value math_sqrt(int arg_count, Value *args) {
  if (arg_count == 0 || !args[0].is_number())
    return NilValue();
  return NumberValue(std::sqrt(args[0].as_number()));
}

Value math_pow(int arg_count, Value *args) {
  if (arg_count < 2 || !args[0].is_number() || !args[1].is_number())
    return NilValue();
  return NumberValue(std::pow(args[0].as_number(), args[1].as_number()));
}

Value math_round(int arg_count, Value *args) {
  if (arg_count == 0 || !args[0].is_number())
    return NilValue();
  return NumberValue(std::round(args[0].as_number()));
}

void register_math_lib(VM &vm) {
  vm.register_fn("math_sqrt", math_sqrt);
  vm.register_fn("math_pow", math_pow);
  vm.register_fn("math_round", math_round);
}

} // namespace stdlib
} // namespace lumen
