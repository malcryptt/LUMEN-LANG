#pragma once

#include "../compiler/bytecode.h"
#include "call_frame.h"
#include "capabilities.h"
#include "gc.h"
#include "object.h"
#include "value.h"
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace lumen {

enum class InterpretResult { OK, COMPILE_ERROR, RUNTIME_ERROR };

class VM {
public:
  VM();
  ~VM();

  InterpretResult interpret(const std::string &source);
  InterpretResult interpret(ObjFunction *function);

  // Core memory tracking
  GC gc;
  CapabilityManager caps;
  std::unordered_map<std::string, Value> globals;
  std::unordered_set<std::string> immutable_globals;

  // Extensibility logic
  void register_fn(const std::string &name,
                   Value (*native_fn)(int arg_count, Value *args));

  static VM *get_active();

private:
  std::vector<CallFrame> frames;
  std::vector<Value>
      registers; // The flat register file representing the execution call stack

  ObjClosure *current_closure;
  uint8_t *ip;
  int register_base; // Offset into `registers` for the current frame

  ObjString *read_string();
  void runtime_error(const char *format, ...);

  Value exception_object;

  bool is_falsy(Value value) const {
    return value.is_nil() || (value.is_bool() && !value.as_bool());
  }

  InterpretResult run();
};

// Builtin helper functions can declare extern signature wrapper
struct NativeFn {
  Value (*fn)(int arg_count, Value *args);
};

} // namespace lumen
