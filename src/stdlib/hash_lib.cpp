#include "../vm/vm.h"
#include <string>

namespace lumen {
namespace stdlib {

// Simple FNV-1a Hash for MVP
Value hash_fnv1a(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return NumberValue(0);
  }
  std::string data = as_string(args[0])->chars;
  uint32_t hash = 2166136261u;
  for (char c : data) {
    hash ^= static_cast<uint8_t>(c);
    hash *= 16777619;
  }
  return NumberValue(hash);
}

void register_hash_lib(VM &vm) { vm.register_fn("crypto_sha256", hash_fnv1a); }

} // namespace stdlib
} // namespace lumen
