#pragma once

#include "ir.h"
#include <unordered_map>
#include <vector>

namespace lumen {

// x86_64 Physical Registers commonly used in System V AMD64 ABI
enum class PhysicalReg {
  RAX = 0,
  RCX = 1,
  RDX = 2,
  RBX = 3,
  RSP = 4,
  RBP = 5,
  RSI = 6,
  RDI = 7,
  R8 = 8,
  R9 = 9,
  R10 = 10,
  R11 = 11,
  R12 = 12,
  R13 = 13,
  R14 = 14,
  R15 = 15,
  NONE = -1
};

struct AllocationInfo {
  PhysicalReg reg = PhysicalReg::NONE;
  int stack_offset = 0; // If spilled
  bool is_spilled = false;
};

class RegAlloc {
public:
  explicit RegAlloc(IRFunction *function);

  // Assigns physical registers to all IRInsts, or spills them to the native
  // stack
  void allocate();

  // Maps Virtual Register ID to Physical Location
  std::unordered_map<int, AllocationInfo> locations;

private:
  IRFunction *function;
  std::vector<PhysicalReg> free_regs;

  // Very simplified MVP linear scanner logic
  void spill(int vid);
  PhysicalReg get_free_reg();
  void free_old_regs(int current_inst_index);
};

} // namespace lumen
