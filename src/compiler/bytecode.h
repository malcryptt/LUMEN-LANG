#pragma once

#include "../vm/value.h"
#include <cstdint>
#include <vector>

namespace lumen {

enum OpCode : uint8_t {
  // ---- Phase 1 (original) ----
  OP_CONSTANT,
  OP_NIL,
  OP_TRUE,
  OP_FALSE,
  OP_POP,
  OP_LOAD_LOCAL,
  OP_STORE_LOCAL,
  OP_LOAD_GLOBAL,
  OP_DEFINE_GLOBAL,
  OP_STORE_GLOBAL,
  OP_LOAD_UPVAL,
  OP_STORE_UPVAL,
  OP_EQUAL,
  OP_GREATER,
  OP_LESS,
  OP_ADD,
  OP_SUBTRACT,
  OP_MULTIPLY,
  OP_DIVIDE,
  OP_NOT,
  OP_NEGATE,
  OP_PRINT,
  OP_JUMP,
  OP_JUMP_IF_FALSE,
  OP_LOOP,
  OP_CALL,
  OP_CLOSURE,
  OP_CLOSE_UPVALUE,
  OP_RETURN,
  OP_CLASS,
  OP_INHERIT,
  OP_GET_PROPERTY,
  OP_SET_PROPERTY,
  OP_GET_SUPER,
  OP_METHOD,

  // ---- v2.0 arithmetic ----
  OP_MODULO, // %
  OP_POWER,  // **

  // ---- v2.0 data structures ----
  OP_BUILD_LIST,  // [1,2,3] -- operand = count
  OP_BUILD_MAP,   // {k:v,...} -- operand = pair_count
  OP_BUILD_BYTES, // bytes([...])
  OP_INDEX_GET,   // obj[key]
  OP_INDEX_SET,   // obj[key] = val
  OP_SPREAD,      // ...expr (unpack into call/list/map)

  // ---- v2.0 control flow ----
  OP_JUMP_IF_NIL,   // for optional chaining ?.
  OP_NULL_COALESCE, // ?? -- if TOS is nil, replace with next
  OP_PIPE,          // |> (call forwarding; rewritten by compiler)
  OP_TAIL_CALL,     // tail-call-optimised OP_CALL

  // ---- v2.0 bindings ----
  OP_CONST_DEFINE, // const -- compiles like DEFINE_GLOBAL but flagged immutable
  OP_VAL_DEFINE,   // val   -- define deep-immutable binding
  OP_IMPORT,       // import module
  OP_IMPORT_FROM,  // import { X, Y } from module
  OP_EXPORT,       // export { X }

  // ---- v2.0 OOP ----
  OP_GET_SUPER_METHOD, // super.method lookup with MRO
  OP_INTERFACE_CHECK,  // expr is Interface -- structural type check
  OP_OPERATOR,         // dispatch overloaded operator method

  // ---- v2.0 exceptions ----
  OP_RAISE,       // raise ErrorType(...)
  OP_TRY_BEGIN,   // begin try block, operand = catch IP offset
  OP_TRY_END,     // end try block
  OP_CATCH,       // begin catch, operand = type filter const idx
  OP_FINALLY,     // begin finally
  OP_ERROR_CHAIN, // raise with cause=

  // ---- v2.0 scoping ----
  OP_WITH_ENTER, // call obj.enter(), push context
  OP_WITH_EXIT,  // call obj.exit(error_or_nil)
  OP_DEFER_PUSH, // push deferred expr onto defer stack
  OP_DEFER_RUN,  // run all deferred exprs (LIFO)

  // ---- v2.0 regex ----
  OP_REGEX_MATCH, // /pattern/.test(str)
  OP_REGEX_FIND,  // /pattern/.match(str)

  // ---- v2.0 assertions ----
  OP_ASSERT, // assert condition, message
};

struct Chunk {
  std::vector<uint8_t> code;
  std::vector<Value> constants;
  std::vector<int> lines;

  void write(uint8_t byte, int line) {
    code.push_back(byte);
    lines.push_back(line);
  }

  int add_constant(Value value) {
    constants.push_back(value);
    return static_cast<int>(constants.size()) - 1;
  }
};

} // namespace lumen
