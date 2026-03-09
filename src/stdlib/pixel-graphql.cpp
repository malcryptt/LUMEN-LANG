#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_graphql_query(int arg_count, Value *args) {
  return ObjValue(new ObjString("<graphql response>"));
}

void register_pixel_graphql(VM &vm) {
  vm.register_fn("graphql_query", pixel_graphql_query);
}

} // namespace stdlib
} // namespace lumen
