#include "../vm/vm.h"
#include <cmath>
#include <fstream>
#include <map>
#include <string>

namespace lumen {
namespace stdlib {

Value forensics_entropy(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return NumberValue(0.0);
  }

  std::string data = as_string(args[0])->chars;
  if (data.empty())
    return NumberValue(0.0);

  std::map<char, int> counts;
  for (char c : data)
    counts[c]++;

  double entropy = 0.0;
  double len = data.length();
  for (auto const &[c, count] : counts) {
    double p = count / len;
    entropy -= p * log2(p);
  }
  return NumberValue(entropy);
}

void register_forensics_lib(VM &vm) {
  vm.register_fn("forensics_entropy", forensics_entropy);
}

} // namespace stdlib
} // namespace lumen
