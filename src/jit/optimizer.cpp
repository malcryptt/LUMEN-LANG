#include "optimizer.h"
#include <unordered_map>
#include <unordered_set>

namespace lumen {

IROptimizer::IROptimizer(IRFunction *function) : function(function) {}

void IROptimizer::optimize() {
  bool changed;
  int iterations = 0;
  const int MAX_ITER = 10;

  do {
    changed = false;
    changed |= run_constant_folding();
    changed |= run_dead_code_elimination();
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

      // Attempt to fold arithmetic ops if arguments are known constants
      if (inst->op == IROp::ADD_I64 || inst->op == IROp::SUB_I64 ||
          inst->op == IROp::MUL_I64 || inst->op == IROp::DIV_I64) {

        int lhs_id = inst->args[0];
        int rhs_id = inst->args[1];

        if (const_map.count(lhs_id) && const_map.count(rhs_id)) {
          IRInst *lhs_const = const_map[lhs_id];
          IRInst *rhs_const = const_map[rhs_id];

          if (lhs_const->op == IROp::CONST_I64 &&
              rhs_const->op == IROp::CONST_I64) {
            int64_t lhs_val = lhs_const->imm.i64;
            int64_t rhs_val = rhs_const->imm.i64;
            int64_t result = 0;

            switch (inst->op) {
            case IROp::ADD_I64:
              result = lhs_val + rhs_val;
              break;
            case IROp::SUB_I64:
              result = lhs_val - rhs_val;
              break;
            case IROp::MUL_I64:
              result = lhs_val * rhs_val;
              break;
            case IROp::DIV_I64:
              // Simplified zero-check bypass for MVP
              if (rhs_val != 0)
                result = lhs_val / rhs_val;
              else
                continue; // Don't fold if it would divide by zero
              break;
            default:
              break;
            }

            // Fold instruction into a CONST_I64
            inst->op = IROp::CONST_I64;
            inst->imm.i64 = result;
            inst->args.clear();

            const_map[inst->id] = inst.get();
            changed = true;
          }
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
