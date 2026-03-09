#include "../vm/vm.h"
#include <string>

namespace lumen {
namespace stdlib {

// In lumen, replacing {{ key }} with value
Value template_render(int arg_count, Value *args) {
  if (arg_count != 2 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return NilValue();
  }
  // Simple mock return
  std::string templ = as_string(args[0])->chars;
  return ObjValue(
      new ObjString(templ)); // Returns unmodified due to lack of Map
}

void register_template_lib(VM &vm) {
  vm.register_fn("template_render", template_render);
}

} // namespace stdlib
} // namespace lumen
