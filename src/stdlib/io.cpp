#pragma once
#include "../vm/value.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value print(int arg_count, Value* args) {
    if (arg_count == 0) return NilValue();
    std::cout << args[0].to_string() << "\n";
    return NilValue();
}

} // namespace stdlib
} // namespace lumen
