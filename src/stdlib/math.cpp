#pragma once
#include "../vm/value.h"
#include <cmath>

namespace lumen {
namespace stdlib {

Value sqrt_fn(int arg_count, Value* args) {
    if (arg_count == 0 || !args[0].is_number()) return NilValue();
    return NumberValue(std::sqrt(args[0].as_number()));
}

Value pow_fn(int arg_count, Value* args) {
    if (arg_count < 2 || !args[0].is_number() || !args[1].is_number()) return NilValue();
    return NumberValue(std::pow(args[0].as_number(), args[1].as_number()));
}

} // namespace stdlib
} // namespace lumen
