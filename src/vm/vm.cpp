#include "vm.h"
#include "../compiler/compiler.h"
#include "../jit/guard.h"
#include "../jit/profiler.h"
#include <cmath>
#include <cstdarg>
#include <iostream>

namespace lumen {
namespace stdlib {
void register_ffi(VM &vm);
}

static thread_local VM *active_vm = nullptr;

VM::VM() : gc(this) {
  frames.reserve(64);
  registers.reserve(256 * 64);
  caps.grant_all(); // Grant all by default
  stdlib::register_ffi(*this);
}

VM *VM::get_active() { return active_vm; }

VM::~VM() { gc.free_objects(); }

void VM::runtime_error(const char *format, ...) {
  va_list args;
  va_start(args, format);
  vfprintf(stderr, format, args);
  va_end(args);
  fputs("\n", stderr);

  for (int i = frames.size() - 1; i >= 0; i--) {
    CallFrame &frame = frames[i];
    ObjFunction *function = frame.closure->function;
    size_t instruction = frame.ip - function->chunk.code.data() - 1;
    std::cerr << "[line " << function->chunk.lines[instruction] << "] in "
              << function->to_string() << "\n";
  }
}

InterpretResult VM::interpret(const std::string &source) {
  // We need the compiler. Not implemented yet.
  // ObjFunction* function = compile(source);
  // if (function == nullptr) return InterpretResult::COMPILE_ERROR;
  // return interpret(function);
  return InterpretResult::OK;
}

InterpretResult VM::interpret(ObjFunction *function) {
  auto *closure = new ObjClosure(function);
  gc.track(closure); // Manage with GC

  registers.clear();
  registers.resize(256); // Allocate first frame's 256 registers
  registers[0] = ObjValue(closure);

  frames.emplace_back(closure, function->chunk.code.data(), 0);

  current_closure = closure;
  ip = frames.back().ip;
  register_base = 0;

  return run();
}

InterpretResult VM::run() {
#ifdef __GNUC__
  // Setup computed gotos dispatch table for incredibly fast bytecode jumps
  static void *dispatch_table[] = {&&op_constant,
                                   &&op_nil,
                                   &&op_true,
                                   &&op_false,
                                   &&op_pop,
                                   &&op_load_local,
                                   &&op_store_local,
                                   &&op_load_global,
                                   &&op_define_global,
                                   &&op_store_global,
                                   &&op_load_upval,
                                   &&op_store_upval,
                                   &&op_equal,
                                   &&op_greater,
                                   &&op_less,
                                   &&op_add,
                                   &&op_subtract,
                                   &&op_multiply,
                                   &&op_divide,
                                   &&op_not,
                                   &&op_negate,
                                   &&op_print,
                                   &&op_jump,
                                   &&op_jump_if_false,
                                   &&op_loop,
                                   &&op_call,
                                   &&op_closure,
                                   &&op_close_upvalue,
                                   &&op_return,
                                   &&op_class,
                                   &&op_get_super,
                                   &&op_method,
                                   &&op_modulo,
                                   &&op_power,
                                   &&op_build_list,
                                   &&op_build_map,
                                   &&op_build_bytes,
                                   &&op_index_get,
                                   &&op_index_set,
                                   &&op_spread,
                                   &&op_jump_if_nil,
                                   &&op_null_coalesce,
                                   &&op_pipe,
                                   &&op_tail_call,
                                   &&op_const_define,
                                   &&op_val_define,
                                   &&op_import,
                                   &&op_import_from,
                                   &&op_export,
                                   &&op_get_super_method,
                                   &&op_interface_check,
                                   &&op_operator,
                                   &&op_raise,
                                   &&op_try_begin,
                                   &&op_try_end,
                                   &&op_catch,
                                   &&op_finally,
                                   &&op_error_chain,
                                   &&op_with_enter,
                                   &&op_with_exit,
                                   &&op_defer_push,
                                   &&op_defer_run,
                                   &&op_regex_match,
                                   &&op_regex_find,
                                   &&op_assert};

#define READ_BYTE() (*ip++)
#define READ_SHORT() (ip += 2, (uint16_t)((ip[-2] << 8) | ip[-1]))
#define READ_CONSTANT()                                                        \
  (current_closure->function->chunk.constants[READ_BYTE()])

#define DISPATCH() goto *dispatch_table[READ_BYTE()]
#else
#error                                                                         \
    "This VM requires a compiler that supports computed gotos (GCC or Clang)."
#endif

  DISPATCH(); // Start execution

op_constant: {
  uint8_t reg = READ_BYTE();
  Value constant = READ_CONSTANT();
  registers[register_base + reg] = constant;
  DISPATCH();
}
op_nil: {
  uint8_t reg = READ_BYTE();
  registers[register_base + reg] = NilValue();
  DISPATCH();
}
op_true: {
  uint8_t reg = READ_BYTE();
  registers[register_base + reg] = BoolValue(true);
  DISPATCH();
}
op_false: {
  uint8_t reg = READ_BYTE();
  registers[register_base + reg] = BoolValue(false);
  DISPATCH();
}
op_pop: { DISPATCH(); }
op_load_local: {
  uint8_t dst = READ_BYTE();
  uint8_t src = READ_BYTE();
  registers[register_base + dst] = registers[register_base + src];
  DISPATCH();
}
op_store_local: {
  uint8_t dst = READ_BYTE();
  uint8_t src = READ_BYTE();
  registers[register_base + dst] = registers[register_base + src];
  DISPATCH();
}
op_load_global: {
  uint8_t reg = READ_BYTE();
  ObjString *name = as_string(READ_CONSTANT());
  auto it = globals.find(name->chars);
  if (it == globals.end()) {
    runtime_error("Undefined variable '%s'.", name->chars.c_str());
    return InterpretResult::RUNTIME_ERROR;
  }
  registers[register_base + reg] = it->second;
  DISPATCH();
}
op_define_global: {
  ObjString *name = as_string(READ_CONSTANT());
  uint8_t reg = READ_BYTE();
  globals[name->chars] = registers[register_base + reg];
  DISPATCH();
}
op_store_global: {
  ObjString *name = as_string(READ_CONSTANT());
  uint8_t reg = READ_BYTE();
  if (immutable_globals.count(name->chars)) {
    runtime_error("Cannot reassign immutable global '%s'.",
                  name->chars.c_str());
    return InterpretResult::RUNTIME_ERROR;
  }
  if (globals.find(name->chars) == globals.end()) {
    runtime_error("Undefined variable '%s'.", name->chars.c_str());
    return InterpretResult::RUNTIME_ERROR;
  }
  globals[name->chars] = registers[register_base + reg];
  DISPATCH();
}
op_const_define: {
  ObjString *name = as_string(READ_CONSTANT());
  uint8_t reg = READ_BYTE();
  globals[name->chars] = registers[register_base + reg];
  immutable_globals.insert(name->chars);
  DISPATCH();
}
op_val_define: {
  ObjString *name = as_string(READ_CONSTANT());
  uint8_t reg = READ_BYTE();
  globals[name->chars] = registers[register_base + reg];
  immutable_globals.insert(name->chars);
  DISPATCH();
}
op_load_upval: {
  // uint8_t dst = READ_BYTE();
  // uint8_t upval_idx = READ_BYTE();
  // registers[register_base + dst] =
  // *current_closure->upvalues[upval_idx]->location;
  DISPATCH();
}
op_store_upval: {
  // uint8_t upval_idx = READ_BYTE();
  // uint8_t src = READ_BYTE();
  // *current_closure->upvalues[upval_idx]->location = registers[register_base +
  // src];
  DISPATCH();
}
op_equal: {
  uint8_t dst = READ_BYTE();
  uint8_t lhs = READ_BYTE();
  uint8_t rhs = READ_BYTE();
  registers[register_base + dst] = BoolValue(registers[register_base + lhs] ==
                                             registers[register_base + rhs]);
  DISPATCH();
}
op_greater: {
  uint8_t dst = READ_BYTE();
  uint8_t lhs = READ_BYTE();
  uint8_t rhs = READ_BYTE();
  if (!registers[register_base + lhs].is_number() ||
      !registers[register_base + rhs].is_number()) {
    runtime_error("Operands must be numbers.");
    return InterpretResult::RUNTIME_ERROR;
  }
  registers[register_base + dst] =
      BoolValue(registers[register_base + lhs].as_number() >
                registers[register_base + rhs].as_number());
  DISPATCH();
}
op_less: {
  uint8_t dst = READ_BYTE();
  uint8_t lhs = READ_BYTE();
  uint8_t rhs = READ_BYTE();
  if (!registers[register_base + lhs].is_number() ||
      !registers[register_base + rhs].is_number()) {
    runtime_error("Operands must be numbers.");
    return InterpretResult::RUNTIME_ERROR;
  }
  registers[register_base + dst] =
      BoolValue(registers[register_base + lhs].as_number() <
                registers[register_base + rhs].as_number());
  DISPATCH();
}
op_add: {
  uint8_t dst = READ_BYTE();
  uint8_t lhs = READ_BYTE();
  uint8_t rhs = READ_BYTE();
  Value left = registers[register_base + lhs];
  Value right = registers[register_base + rhs];

  // Type profiling
  size_t instr_offset =
      ip - current_closure->function->chunk.code.data() - 4; // offset of op_add
  jit_profiler.record_type(current_closure->function, instr_offset, left);
  jit_profiler.record_type(current_closure->function, instr_offset + 1, right);

  if (left.is_number() && right.is_number()) {
    registers[register_base + dst] =
        NumberValue(left.as_number() + right.as_number());
  } else if (left.is_obj() && right.is_obj() &&
             left.as_obj()->type == ObjType::STRING &&
             right.as_obj()->type == ObjType::STRING) {
    std::string res = as_string(left)->chars + as_string(right)->chars;
    auto *str = new ObjString(res);
    gc.track(str);
    registers[register_base + dst] = ObjValue(str);
  } else {
    runtime_error("Operands must be two numbers or two strings.");
    return InterpretResult::RUNTIME_ERROR;
  }
  DISPATCH();
}
op_subtract: {
  uint8_t dst = READ_BYTE();
  uint8_t lhs = READ_BYTE();
  uint8_t rhs = READ_BYTE();
  if (!registers[register_base + lhs].is_number() ||
      !registers[register_base + rhs].is_number()) {
    runtime_error("Operands must be numbers.");
    return InterpretResult::RUNTIME_ERROR;
  }
  registers[register_base + dst] =
      NumberValue(registers[register_base + lhs].as_number() -
                  registers[register_base + rhs].as_number());
  DISPATCH();
}
op_multiply: {
  uint8_t dst = READ_BYTE();
  uint8_t lhs = READ_BYTE();
  uint8_t rhs = READ_BYTE();
  if (!registers[register_base + lhs].is_number() ||
      !registers[register_base + rhs].is_number()) {
    runtime_error("Operands must be numbers.");
    return InterpretResult::RUNTIME_ERROR;
  }
  registers[register_base + dst] =
      NumberValue(registers[register_base + lhs].as_number() *
                  registers[register_base + rhs].as_number());
  DISPATCH();
}
op_divide: {
  uint8_t dst = READ_BYTE();
  uint8_t lhs = READ_BYTE();
  uint8_t rhs = READ_BYTE();
  if (!registers[register_base + lhs].is_number() ||
      !registers[register_base + rhs].is_number()) {
    runtime_error("Operands must be numbers.");
    return InterpretResult::RUNTIME_ERROR;
  }
  registers[register_base + dst] =
      NumberValue(registers[register_base + lhs].as_number() /
                  registers[register_base + rhs].as_number());
  DISPATCH();
}
op_not: {
  uint8_t dst = READ_BYTE();
  uint8_t src = READ_BYTE();
  Value val = registers[register_base + src];
  registers[register_base + dst] =
      BoolValue(val.is_nil() || (val.is_bool() && !val.as_bool()));
  DISPATCH();
}
op_negate: {
  uint8_t dst = READ_BYTE();
  uint8_t src = READ_BYTE();
  if (!registers[register_base + src].is_number()) {
    runtime_error("Operand must be a number.");
    return InterpretResult::RUNTIME_ERROR;
  }
  registers[register_base + dst] =
      NumberValue(-registers[register_base + src].as_number());
  DISPATCH();
}
op_print: {
  uint8_t src = READ_BYTE();
  std::cout << registers[register_base + src].to_string() << "\n";
  DISPATCH();
}
op_jump: {
  uint16_t offset = READ_SHORT();
  ip += offset;
  DISPATCH();
}
op_jump_if_false: {
  uint8_t reg = READ_BYTE();
  uint16_t offset = READ_SHORT();
  Value val = registers[register_base + reg];
  bool is_false = val.is_nil() || (val.is_bool() && !val.as_bool());
  if (is_false)
    ip += offset;
  DISPATCH();
}
op_loop: {
  uint16_t offset = READ_SHORT();
  ip -= offset;
  DISPATCH();
}
op_call: {
  uint8_t callee_reg = READ_BYTE();
  uint8_t arg_count = READ_BYTE();
  uint8_t ret_reg = READ_BYTE();
  Value callee = registers[register_base + callee_reg];

  if (callee.is_obj() && callee.as_obj()->type == ObjType::CLOSURE) {
    ObjClosure *closure = static_cast<ObjClosure *>(callee.as_obj());

    // Tiering - JIT compilation trigger
    if (++closure->function->execution_count >= 1000) {
      // Trigger JIT compilation
      compile_to_native(this, closure->function);
    }

    // If native code exists, jump to it directly
    if (closure->function->native_code) {
      // For MVP, JIT functions accept a pointer to the current register frame.
      typedef void (*JITFunc)(Value *);
      JITFunc func = reinterpret_cast<JITFunc>(closure->function->native_code);

      // Call it, passing &registers[register_base] (which goes into RDI)
      func(&registers[register_base]);

      // DISPATCH does goto *dispatch_table. In MVP we skip normal call frame
      // push.
      DISPATCH();
    }

    frames.back().ip = ip;
    frames.emplace_back(closure, closure->function->chunk.code.data(),
                        register_base + callee_reg);

    current_closure = closure;
    ip = frames.back().ip;
    register_base = frames.back().base_register;

    // Ensure registers are expanded
    if (registers.size() < register_base + 256) {
      registers.resize(register_base + 256);
    }
  } else if (callee.is_obj() && callee.as_obj()->type == ObjType::NATIVE_FN) {
    ObjNative *native = as_native(callee);
    if (arg_count != native->arity &&
        native->arity != -1) { // -1 means variadic
      runtime_error("Expected %d arguments but got %d.", native->arity,
                    arg_count);
      return InterpretResult::RUNTIME_ERROR;
    }
    Value result =
        native->function(arg_count, &registers[register_base + callee_reg + 1]);
    active_vm = this; // Restore just in case it was changed
    registers[register_base + ret_reg] = result;
  } else {
    runtime_error("Can only call functions and classes.");
    return InterpretResult::RUNTIME_ERROR;
  }
  DISPATCH();
}
op_closure: {
  // uint8_t dst = READ_BYTE();
  // ObjFunction* function =
  // static_cast<ObjFunction*>(READ_CONSTANT().as_obj()); ObjClosure* closure =
  // new ObjClosure(function); gc.track(closure); registers[register_base + dst]
  // = ObjValue(closure);
  // ... upvalue init logic ...
  DISPATCH();
}
op_close_upvalue: { DISPATCH(); }
op_return: {
  uint8_t ret_reg = READ_BYTE();
  Value result = registers[register_base + ret_reg];

  int callee_base = frames.back().base_register;
  frames.pop_back();

  if (frames.empty()) {
    return InterpretResult::OK;
  }

  registers[callee_base] = result;

  current_closure = frames.back().closure;
  ip = frames.back().ip;
  register_base = frames.back().base_register;

  DISPATCH();
}
op_class: { DISPATCH(); }
op_inherit: { DISPATCH(); }
op_get_property: { DISPATCH(); }
op_set_property: { DISPATCH(); }
op_get_super: { DISPATCH(); }
op_method: { DISPATCH(); }

  // ---- v2.0 Opcode Implementations ----

op_modulo: {
  uint8_t dst = READ_BYTE();
  uint8_t lhs = READ_BYTE();
  uint8_t rhs = READ_BYTE();
  Value left = registers[register_base + lhs];
  Value right = registers[register_base + rhs];
  if (left.is_number() && right.is_number()) {
    registers[register_base + dst] =
        NumberValue(std::fmod(left.as_number(), right.as_number()));
  } else {
    runtime_error("Operands must be numbers for modulo.");
    return InterpretResult::RUNTIME_ERROR;
  }
  DISPATCH();
}
op_power: {
  uint8_t dst = READ_BYTE();
  uint8_t lhs = READ_BYTE();
  uint8_t rhs = READ_BYTE();
  Value left = registers[register_base + lhs];
  Value right = registers[register_base + rhs];
  if (left.is_number() && right.is_number()) {
    registers[register_base + dst] =
        NumberValue(std::pow(left.as_number(), right.as_number()));
  } else {
    runtime_error("Operands must be numbers for power (**).");
    return InterpretResult::RUNTIME_ERROR;
  }
  DISPATCH();
}
op_build_list: {
  uint8_t dst = READ_BYTE();
  uint8_t count = READ_BYTE();
  ObjList *list = new ObjList();
  gc.track(list);
  for (int i = 0; i < count; i++) {
    list->elements.push_back(registers[register_base + dst + 1 + i]);
  }
  registers[register_base + dst] = ObjValue(list);
  DISPATCH();
}
op_build_map: {
  uint8_t dst = READ_BYTE();
  uint8_t count = READ_BYTE();
  ObjMap *map = new ObjMap();
  gc.track(map);
  for (int i = 0; i < count; i++) {
    Value key = registers[register_base + dst + 1 + i * 2];
    Value val = registers[register_base + dst + 2 + i * 2];
    map->table[key] = val;
  }
  registers[register_base + dst] = ObjValue(map);
  DISPATCH();
}
op_build_bytes: {
  uint8_t dst = READ_BYTE();
  uint8_t count = READ_BYTE();
  ObjBytes *bytes = new ObjBytes();
  gc.track(bytes);
  for (int i = 0; i < count; i++) {
    Value val = registers[register_base + dst + 1 + i];
    if (!val.is_number()) {
      runtime_error("Bytes elements must be numbers (0-255).");
      return InterpretResult::RUNTIME_ERROR;
    }
    bytes->data.push_back(static_cast<uint8_t>(val.as_number()));
  }
  registers[register_base + dst] = ObjValue(bytes);
  DISPATCH();
}
op_index_get: {
  uint8_t dst = READ_BYTE();
  uint8_t obj_reg = READ_BYTE();
  uint8_t key_reg = READ_BYTE();
  Value obj = registers[register_base + obj_reg];
  Value key = registers[register_base + key_reg];

  if (obj.is_obj() && obj.as_obj()->type == ObjType::LIST) {
    ObjList *list = as_list(obj);
    if (!key.is_number()) {
      runtime_error("List index must be a number.");
      return InterpretResult::RUNTIME_ERROR;
    }
    int index = static_cast<int>(key.as_number());
    if (index < 0 || index >= static_cast<int>(list->elements.size())) {
      runtime_error("List index out of bounds.");
      return InterpretResult::RUNTIME_ERROR;
    }
    registers[register_base + dst] = list->elements[index];
  } else if (obj.is_obj() && obj.as_obj()->type == ObjType::MAP) {
    ObjMap *map = as_map(obj);
    auto it = map->table.find(key);
    if (it == map->table.end()) {
      registers[register_base + dst] = NilValue();
    } else {
      registers[register_base + dst] = it->second;
    }
  } else {
    runtime_error("Can only index lists and maps.");
    return InterpretResult::RUNTIME_ERROR;
  }
  DISPATCH();
}
op_index_set: {
  uint8_t obj_reg = READ_BYTE();
  uint8_t key_reg = READ_BYTE();
  uint8_t val_reg = READ_BYTE();
  Value obj = registers[register_base + obj_reg];
  Value key = registers[register_base + key_reg];
  Value val = registers[register_base + val_reg];

  if (obj.is_obj() && obj.as_obj()->type == ObjType::LIST) {
    ObjList *list = as_list(obj);
    if (!key.is_number()) {
      runtime_error("List index must be a number.");
      return InterpretResult::RUNTIME_ERROR;
    }
    int index = static_cast<int>(key.as_number());
    if (index < 0 || index >= static_cast<int>(list->elements.size())) {
      runtime_error("List index out of bounds.");
      return InterpretResult::RUNTIME_ERROR;
    }
    list->elements[index] = val;
  } else if (obj.is_obj() && obj.as_obj()->type == ObjType::MAP) {
    as_map(obj)->table[key] = val;
  } else {
    runtime_error("Can only index lists and maps.");
    return InterpretResult::RUNTIME_ERROR;
  }
  DISPATCH();
}
op_spread: {
  uint8_t dst = READ_BYTE();
  uint8_t src_reg = READ_BYTE();
  Value src = registers[register_base + src_reg];
  if (src.is_obj() && src.as_obj()->type == ObjType::LIST) {
    ObjList *list = as_list(src);
    // This is a simplified spread that just copies elements into the next
    // registers
    for (size_t i = 0; i < list->elements.size(); i++) {
      registers[register_base + dst + i] = list->elements[i];
    }
  }
  DISPATCH();
}
op_jump_if_nil: {
  uint8_t reg = READ_BYTE();
  uint16_t offset = READ_SHORT();
  if (registers[register_base + reg].is_nil())
    ip += offset;
  DISPATCH();
}
op_null_coalesce: {
  uint8_t dst = READ_BYTE();
  uint8_t lhs_reg = READ_BYTE();
  uint8_t rhs_reg = READ_BYTE();
  Value lhs = registers[register_base + lhs_reg];
  Value rhs = registers[register_base + rhs_reg];
  registers[register_base + dst] = lhs.is_nil() ? rhs : lhs;
  DISPATCH();
}
op_pipe: { DISPATCH(); }
op_tail_call: {
  uint8_t callee_reg = READ_BYTE();
  uint8_t arg_count = READ_BYTE();
  uint8_t ret_reg = READ_BYTE(); // ignored for tail call, but present in opcode
  Value callee = registers[register_base + callee_reg];

  if (callee.is_obj() && callee.as_obj()->type == ObjType::CLOSURE) {
    ObjClosure *closure = static_cast<ObjClosure *>(callee.as_obj());

    // Tail call optimization: replace current frame
    // Shift arguments down to the start of the current frame (register_base)
    for (int i = 0; i < arg_count; i++) {
      registers[register_base + i + 1] =
          registers[register_base + callee_reg + 1 + i];
    }
    registers[register_base] = callee; // reg 0 is the callee closure

    // Update the current frame in-place instead of popping/pushing
    frames.back().closure = closure;
    frames.back().ip = closure->function->chunk.code.data();

    current_closure = closure;
    ip = frames.back().ip;

    DISPATCH();
  } else if (callee.is_obj() && callee.as_obj()->type == ObjType::NATIVE_FN) {
    // Treat native tail call as a normal call followed by a return
    ObjNative *native = as_native(callee);
    Value result =
        native->function(arg_count, &registers[register_base + callee_reg + 1]);
    registers[register_base + ret_reg] = result;
    // ... skip op_return logic here, it will follow in bytecode if compiler
    // emitted it ...
    DISPATCH();
  } else {
    runtime_error("Can only tail-call functions.");
    return InterpretResult::RUNTIME_ERROR;
  }
}
op_const_define: {
  ObjString *name = as_string(READ_CONSTANT());
  uint8_t reg = READ_BYTE();
  globals[name->chars] =
      registers[register_base + reg]; // In MVP just mapped to global
  DISPATCH();
}
op_val_define: {
  ObjString *name = as_string(READ_CONSTANT());
  uint8_t reg = READ_BYTE();
  globals[name->chars] = registers[register_base + reg];
  DISPATCH();
}
op_import: {
  READ_BYTE();
  READ_BYTE();
  DISPATCH();
}
op_import_from: {
  READ_BYTE();
  READ_BYTE();
  READ_BYTE();
  DISPATCH();
}
op_export: {
  READ_BYTE();
  DISPATCH();
}
op_get_super_method: { DISPATCH(); }
op_interface_check: {
  READ_BYTE();
  READ_BYTE();
  DISPATCH();
}
op_operator: { DISPATCH(); }
op_raise: {
  uint8_t err_reg = READ_BYTE();
  Value err_val = registers[register_base + err_reg];
  exception_object = err_val;

  // Search for handler in current and caller frames
  while (!frames.empty()) {
    CallFrame &frame = frames.back();
    if (!frame.handler_stack.empty()) {
      ExceptionHandler handler = frame.handler_stack.back();
      frame.handler_stack.pop_back();

      // Unwind stack: restore frame context
      current_closure = frame.closure;
      register_base = frame.base_register;
      ip = handler.handler_ip;

      DISPATCH();
    }
    frames.pop_back();
  }

  runtime_error("Unhandled exception: %s", err_val.to_string().c_str());
  return InterpretResult::RUNTIME_ERROR;
}

op_try_begin: {
  uint16_t offset = READ_SHORT();
  uint8_t *handler_ip = ip + offset;
  frames.back().handler_stack.push_back({handler_ip, register_base});
  DISPATCH();
}

op_try_end: {
  if (!frames.back().handler_stack.empty()) {
    frames.back().handler_stack.pop_back();
  }
  DISPATCH();
}

op_catch: {
  uint8_t dst_reg = READ_BYTE();
  uint8_t type_const = READ_BYTE();
  // If type_const is 255, it's a catch-all
  // For now, always catch (MVP simplification, we can add type checks later)
  registers[register_base + dst_reg] = exception_object;
  DISPATCH();
}
op_finally: { DISPATCH(); }
op_error_chain: {
  READ_BYTE();
  READ_BYTE();
  DISPATCH();
}
op_with_enter: {
  READ_BYTE();
  DISPATCH();
}
op_with_exit: {
  READ_BYTE();
  READ_BYTE();
  DISPATCH();
}
op_defer_push: {
  READ_BYTE();
  DISPATCH();
}
op_defer_run: { DISPATCH(); }
op_regex_match: {
  uint8_t dst = READ_BYTE();
  uint8_t regex_reg = READ_BYTE();
  uint8_t str_reg = READ_BYTE();
  // Stub: always match for MVP
  registers[register_base + dst] = BoolValue(true);
  DISPATCH();
}
op_regex_find: {
  uint8_t dst = READ_BYTE();
  uint8_t regex_reg = READ_BYTE();
  uint8_t str_reg = READ_BYTE();
  // Stub: return nil
  registers[register_base + dst] = NilValue();
  DISPATCH();
}
op_assert: {
  uint8_t cond_reg = READ_BYTE();
  uint8_t msg_reg = READ_BYTE();
  Value cond = registers[register_base + cond_reg];
  if (cond.is_nil() || (cond.is_bool() && !cond.as_bool())) {
    if (msg_reg != 255) {
      Value msg = registers[register_base + msg_reg];
      runtime_error("Assertion failed: %s", msg.to_string().c_str());
    } else {
      runtime_error("Assertion failed.");
    }
    return InterpretResult::RUNTIME_ERROR;
  }
  DISPATCH();
}
} // End of run() function

void VM::register_fn(const std::string &name,
                     Value (*native_fn)(int arg_count, Value *args)) {
  ObjNative *obj =
      new ObjNative(native_fn, -1); // Variadic by default for bare c++
                                    // binding unless wrapper does checks
  gc.track(obj);
  globals[name] = ObjValue(obj);
}

} // namespace lumen
