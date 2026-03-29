#include "optimizer.h"
#include <unordered_map>
#include <unordered_set>

namespace lumen {

IROptimizer::IROptimizer(IRFunction *function) : function(function) {}

bool IROptimizer::run_escape_analysis() {
  bool changed = false;
  // Map of Allocation Register ID -> Escapes Boolean
  std::unordered_map<int, bool> escape_map;
  std::vector<IRInst *> allocations;

  // Pass 1: Find all allocations
  for (auto &block : function->blocks) {
    for (auto &inst : block->instructions) {
      if (inst->op == IROp::CALL && inst->type == IRType::OBJ_PTR) {
        // CALL that returns an object is a 'potential' allocation if it's
        // like a NEW_INTERNAL op. For MVP, we treat CALL/ALLOC as escapes
        // by default but analyze their uses.
        escape_map[inst->id] = false;
        allocations.push_back(inst.get());
      }
    }
  }

  // Pass 2: Analyze uses to see if they escape
  for (auto &block : function->blocks) {
    for (auto &inst : block->instructions) {
      for (int arg_id : inst->args) {
        if (escape_map.count(arg_id)) {
          // If used in RETURN or a CALL as an argument, it escapes.
          // (In a more complex analyzer, we'd check if the callee
          // is known not to store the argument).
          if (inst->op == IROp::RETURN || inst->op == IROp::CALL ||
              inst->op == IROp::STORE_LOCAL) {
            escape_map[arg_id] = true;
          }
        }
      }
    }
  }

  // Pass 3: Tag allocations. (For MVP, we just print or set a flag if we had
  // one) Converting a heap-call to a stack-allocation would happen in CodeGen.
  return changed;
}

void IROptimizer::optimize() {
  bool changed;
  int iterations = 0;
  const int MAX_ITER = 10;

  do {
    changed = false;
    changed |= run_constant_folding();
    changed |= run_dead_code_elimination();
    changed |= run_escape_analysis();
    iterations++;
  } while (changed && iterations < MAX_ITER);
}

bool IROptimizer::run_constant_folding() {
  bool changed = false;
  // Map of known constants: SSA register ID -> Constant Instruction
  std::unordered_map<int, IRInst *> const_map;

  for (auto &block : function->blocks) {
    for (auto &inst : block->instructions) {
      // Record constants
      if (inst->op == IROp::CONST_I64 || inst->op == IROp::CONST_F64 ||
          inst->op == IROp::CONST_BOOL) {
        const_map[inst->id] = inst.get();
        continue;
      }

      // Attempt to fold arithmetic and comparison ops if arguments are known
      // constants
      bool lhs_known = const_map.count(inst->args[0]);
      bool rhs_known = inst->args.size() > 1 && const_map.count(inst->args[1]);

      if (lhs_known && rhs_known) {
        IRInst *lhs_const = const_map[inst->args[0]];
        IRInst *rhs_const = const_map[inst->args[1]];

        // 1. Integer Arithmetic Folding (Extend existing)
        if (lhs_const->op == IROp::CONST_I64 &&
            rhs_const->op == IROp::CONST_I64) {
          int64_t lhs = lhs_const->imm.i64, rhs = rhs_const->imm.i64;
          if (inst->op == IROp::ADD_I64) {
            inst->op = IROp::CONST_I64;
            inst->imm.i64 = lhs + rhs;
            changed = true;
          } else if (inst->op == IROp::SUB_I64) {
            inst->op = IROp::CONST_I64;
            inst->imm.i64 = lhs - rhs;
            changed = true;
          } else if (inst->op == IROp::MUL_I64) {
            inst->op = IROp::CONST_I64;
            inst->imm.i64 = lhs * rhs;
            changed = true;
          } else if (inst->op == IROp::DIV_I64 && rhs != 0) {
            inst->op = IROp::CONST_I64;
            inst->imm.i64 = lhs / rhs;
            changed = true;
          } else if (inst->op == IROp::CMP_LT_I64) {
            inst->op = IROp::CONST_BOOL;
            inst->imm.b = lhs < rhs;
            changed = true;
          } else if (inst->op == IROp::CMP_GT_I64) {
            inst->op = IROp::CONST_BOOL;
            inst->imm.b = lhs > rhs;
            changed = true;
          }
        }
        // 2. Floating-point Arithmetic Folding
        else if (lhs_const->op == IROp::CONST_F64 &&
                 rhs_const->op == IROp::CONST_F64) {
          double lhs = lhs_const->imm.f64, rhs = rhs_const->imm.f64;
          if (inst->op == IROp::ADD_F64) {
            inst->op = IROp::CONST_F64;
            inst->imm.f64 = lhs + rhs;
            changed = true;
          } else if (inst->op == IROp::SUB_F64) {
            inst->op = IROp::CONST_F64;
            inst->imm.f64 = lhs - rhs;
            changed = true;
          } else if (inst->op == IROp::MUL_F64) {
            inst->op = IROp::CONST_F64;
            inst->imm.f64 = lhs * rhs;
            changed = true;
          } else if (inst->op == IROp::DIV_F64) {
            inst->op = IROp::CONST_F64;
            inst->imm.f64 = lhs / rhs;
            changed = true;
          }
        }

        if (changed) {
          inst->args.clear();
          const_map[inst->id] = inst.get();
        }
      }
    }
  }

  return changed;
}

bool IROptimizer::run_dead_code_elimination() {
  bool changed = false;
  std::unordered_set<int> used_regs;

  // Pass 1: Gather all used virtual registers
  for (auto &block : function->blocks) {
    for (auto &inst : block->instructions) {
      for (int arg : inst->args) {
        used_regs.insert(arg);
      }
    }
  }

  // Pass 2: Remove instructions that define unused registers, provided they
  // have no side effects
  for (auto &block : function->blocks) {
    auto it = block->instructions.begin();
    while (it != block->instructions.end()) {
      IRInst *inst = it->get();

      // Side-effecting instructions can never be dead: jumps, returns, stores,
      // calls, guards
      bool has_side_effects =
          (inst->op == IROp::STORE_LOCAL || inst->op == IROp::RETURN ||
           inst->op == IROp::JUMP || inst->op == IROp::BRANCH ||
           inst->op == IROp::CALL || inst->op == IROp::GUARD_TYPE);

      if (!has_side_effects && used_regs.find(inst->id) == used_regs.end()) {
        // Register is never used and instruction has no side-effects
        it = block->instructions.erase(it);
        changed = true;
      } else {
        ++it;
      }
    }
  }

  return changed;
}

} // namespace lumen
