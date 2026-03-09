#pragma once

#include "ir.h"
#include "regalloc.h"
#include <cstdint>
#include <vector>

namespace lumen {

class CodeGenX86 {
public:
  CodeGenX86(IRFunction *function, RegAlloc *allocator);

  std::vector<uint8_t> generate();

private:
  IRFunction *function;
  RegAlloc *allocator;
  std::vector<uint8_t> code;

  void emit_byte(uint8_t b);
  void emit_int32(int32_t val);
  void emit_int64(int64_t val);

  // x86_64 instruction emitters
  void emit_mov_imm(PhysicalReg dst, int64_t imm);
  void emit_add_reg_reg(PhysicalReg dst, PhysicalReg src);
  void emit_sub_reg_reg(PhysicalReg dst, PhysicalReg src);
  void emit_imul_reg_reg(PhysicalReg dst, PhysicalReg src);

  // SSE/Floating Point Math (xmm0-xmm7 map mapped through PhysicalReg 0-7)
  void emit_addsd(PhysicalReg dst, PhysicalReg src);
  void emit_subsd(PhysicalReg dst, PhysicalReg src);
  void emit_mulsd(PhysicalReg dst, PhysicalReg src);
  void emit_mov_imm_f64(PhysicalReg dst, double imm);

  // Helpers to interact with `Value* registers` passed in RDI
  void emit_load_reg(PhysicalReg dst, PhysicalReg base, int32_t offset);
  void emit_load_f64_reg(PhysicalReg dst, PhysicalReg base, int32_t offset);
  void emit_store_reg(PhysicalReg base, int32_t offset, PhysicalReg src);
  void emit_store_f64_reg(PhysicalReg base, int32_t offset, PhysicalReg src);

  void emit_ret();

  // MVP Helper to get physical register encoding encoding
  uint8_t get_rex(bool w, PhysicalReg reg, PhysicalReg index, PhysicalReg base);
  uint8_t get_modrm(uint8_t mod, uint8_t reg, uint8_t rm);
};

} // namespace lumen
