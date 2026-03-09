#include "regalloc.h"

namespace lumen {

RegAlloc::RegAlloc(IRFunction *function) : function(function) {
  // Initializer free pool: avoiding RSP, RBP, and preserving some volatile for
  // calls Using simple pool for MVP: RAX, RCX, RDX, RSI, RDI, R8, R9, R10, R11
  free_regs = {PhysicalReg::RAX, PhysicalReg::RCX, PhysicalReg::RDX,
               PhysicalReg::RSI, PhysicalReg::RDI, PhysicalReg::R8,
               PhysicalReg::R9,  PhysicalReg::R10, PhysicalReg::R11};
}

PhysicalReg RegAlloc::get_free_reg() {
  if (free_regs.empty())
    return PhysicalReg::NONE;
  PhysicalReg r = free_regs.back();
  free_regs.pop_back();
  return r;
}

void RegAlloc::allocate() {
  // Basic MVP block-local allocator (no full liveness analysis)
  int stack_slots = 0;

  for (auto &block : function->blocks) {
    // Reset pool per block in MVP straight-line assumptions
    free_regs = {PhysicalReg::RAX, PhysicalReg::RCX, PhysicalReg::RDX,
                 PhysicalReg::RSI, PhysicalReg::RDI, PhysicalReg::R8,
                 PhysicalReg::R9,  PhysicalReg::R10, PhysicalReg::R11};

    for (auto &inst : block->instructions) {
      // Allocate for destination if instruction produces a value
      if (inst->id != -1 && inst->op != IROp::STORE_LOCAL &&
          inst->op != IROp::BRANCH && inst->op != IROp::JUMP) {
        PhysicalReg reg = get_free_reg();
        if (reg == PhysicalReg::NONE) {
          // Spill
          stack_slots += 8;
          locations[inst->id] = {PhysicalReg::NONE, -stack_slots, true};
        } else {
          locations[inst->id] = {reg, 0, false};
        }
      }

      // Reclaim registers from arguments used for the last time
      // Requires liveness analysis for exactness. MVP simplistically reclaims
      // constants immediately.
    }
  }
}

} // namespace lumen
