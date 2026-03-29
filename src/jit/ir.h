#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace lumen {

// Basic SSA Value types
enum class IRType { NONE, I64, F64, OBJ_PTR, BOOL };

// IR Instruction Opcodes mapped to higher-level concepts than x86_64 but lower
// than Bytecode
enum class IROp {
  // Constants
  CONST_I64,
  CONST_F64,
  CONST_BOOL,

  // Arithmetic (Typed)
  ADD_I64,
  SUB_I64,
  MUL_I64,
  DIV_I64, // Needs zero-check trap
  ADD_F64,
  SUB_F64,
  MUL_F64,
  DIV_F64,

  // Comparison
  CMP_EQ_I64,
  CMP_LT_I64,
  CMP_GT_I64,
  CMP_EQ_F64,
  CMP_LT_F64,
  CMP_GT_F64,

  // Runtime interactions
  PARAM,  // Function parameter (Input)
  RETURN, // Return from function
  CALL,   // Call another compiled function or VM builtin

  // Guards
  GUARD_TYPE, // Bailout to interpreter if type doesn't match

  // Memory
  LOAD_LOCAL,
  STORE_LOCAL,

  // Control Flow
  BRANCH, // Conditional branch
  JUMP    // Unconditional jump
};

struct IRValue {
  int id; // Virtual register ID or unique assignment ID
  IRType type;
};

// Represents a single SSA Instruction
class IRInst {
public:
  IROp op;
  IRType type; // Result type
  int id;      // Result ID (virtual register ID for SSA def)
  std::vector<int>
      args; // Virtual Register IDs this instruction uses (SSA uses)

  // Immediate values (for constants)
  union {
    int64_t i64;
    double f64;
    bool b;
  } imm;

  // For branches
  int true_block = -1;
  int false_block = -1;

  explicit IRInst(IROp op, IRType type, int id) : op(op), type(type), id(id) {
    imm.i64 = 0;
  }

  [[nodiscard]] std::string to_string() const;
};

// Basic Block: Sequence of straight-line code
class IRBlock {
public:
  int id;
  std::vector<std::unique_ptr<IRInst>> instructions;

  std::vector<int> predecessors;
  std::vector<int> successors;

  explicit IRBlock(int id) : id(id) {}
  void add_inst(std::unique_ptr<IRInst> inst) {
    instructions.push_back(std::move(inst));
  }
};

// Top-level IR Container for a function being JIT compiled
class IRFunction {
public:
  std::vector<std::unique_ptr<IRBlock>> blocks;
  int next_reg = 0;
  int next_block = 0;

  IRBlock *create_block() {
    blocks.push_back(std::make_unique<IRBlock>(next_block++));
    return blocks.back().get();
  }

  int alloc_reg() { return next_reg++; }

  [[nodiscard]] std::string to_string() const;
};

} // namespace lumen
