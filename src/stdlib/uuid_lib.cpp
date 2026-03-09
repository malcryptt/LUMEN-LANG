#include "../vm/vm.h"
#include <iomanip>
#include <random>
#include <sstream>

namespace lumen {
namespace stdlib {

Value uuid_v4(int, Value *) {
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<> dis(0, 15);
  std::uniform_int_distribution<> dis2(8, 11);

  std::stringstream ss;
  ss << std::hex << std::setfill('0');
  for (int i = 0; i < 8; i++)
    ss << dis(gen);
  ss << "-";
  for (int i = 0; i < 4; i++)
    ss << dis(gen);
  ss << "-4";
  for (int i = 0; i < 3; i++)
    ss << dis(gen);
  ss << "-";
  ss << dis2(gen);
  for (int i = 0; i < 3; i++)
    ss << dis(gen);
  ss << "-";
  for (int i = 0; i < 12; i++)
    ss << dis(gen);

  return ObjValue(new ObjString(ss.str()));
}

void register_uuid_lib(VM &vm) { vm.register_fn("uuid_v4", uuid_v4); }

} // namespace stdlib
} // namespace lumen
