#include "../vm/vm.h"
#include <fcntl.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace lumen {
namespace stdlib {

// Very simple named pipe for MVP
Value ipc_mkfifo(int arg_count, Value *args) {
  if (arg_count != 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return BoolValue(false);
  }
  std::string path = as_string(args[0])->chars;
  int res = mkfifo(path.c_str(), 0666);
  return BoolValue(res == 0);
}

void register_ipc_lib(VM &vm) { vm.register_fn("ipc_mkfifo", ipc_mkfifo); }

} // namespace stdlib
} // namespace lumen
