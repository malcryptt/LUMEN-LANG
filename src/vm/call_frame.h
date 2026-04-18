#pragma once

#include "../compiler/bytecode.h"
#include "object.h"
#include <memory>
#include <vector>

namespace lumen {

class ObjClosure; // Forward decl

struct ExceptionHandler {
  uint8_t *handler_ip;
  int stack_top; // Registry base at time of try
};

struct CallFrame {
  ObjClosure *closure;
  uint8_t *ip;
  int base_register;
  uint8_t return_register;
  std::vector<ExceptionHandler> handler_stack;

  CallFrame(ObjClosure *closure, uint8_t *ip, int base_register,
            uint8_t return_register)
      : closure(closure), ip(ip), base_register(base_register),
        return_register(return_register) {}
};

// Function and closure definitions to support call frames
class ObjFunction : public Obj {
public:
  int arity;
  int upvalue_count;
  Chunk chunk;
  ObjString *name;

  // JIT specific fields
  int execution_count;
  void *native_code;

  explicit ObjFunction(ObjString *name)
      : Obj(ObjType::FUNCTION), arity(0), upvalue_count(0), name(name),
        execution_count(0), native_code(nullptr) {}

  [[nodiscard]] std::string to_string() const override {
    if (name == nullptr)
      return "<script>";
    return "<fn " + name->chars + ">";
  }
};

class ObjClosure : public Obj {
public:
  ObjFunction *function;
  std::vector<Value *>
      upvalues; // Pointers into the register file or parent upvalues

  explicit ObjClosure(ObjFunction *function)
      : Obj(ObjType::CLOSURE), function(function) {
    upvalues.resize(function->upvalue_count, nullptr);
  }

  [[nodiscard]] std::string to_string() const override {
    return function->to_string();
  }
};

} // namespace lumen
