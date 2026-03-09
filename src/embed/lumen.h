#pragma once

#include <map>
#include <string>
#include <vector>

namespace lumen {

class VM;

// Structure representing the embedding runtime
class Runtime {
public:
  Runtime();
  ~Runtime();

  // Execute code block
  bool execute(const std::string &code);

  // Inject a native function as a global
  void bind_function(const std::string &name, void *fn_ptr);

  // Allow or deny capabilities (for sandbox VM)
  void allow_io(bool allowed);
  void allow_net(bool allowed);
  void allow_ffi(bool allowed);

private:
  VM *vm;
  bool io_enabled = true;
  bool net_enabled = true;
  bool ffi_enabled = true;
};

} // namespace lumen
