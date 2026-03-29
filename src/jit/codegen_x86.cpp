#include "codegen_x86.h"
#include "../vm/value.h"

namespace lumen {

CodeGenX86::CodeGenX86(IRFunction *function, RegAlloc *allocator)
    : function(function), allocator(allocator) {}

void CodeGenX86::emit_byte(uint8_t b) { code.push_back(b); }

void CodeGenX86::emit_int32(int32_t val) {
  auto *ptr = reinterpret_cast<uint8_t *>(&val);
  code.insert(code.end(), ptr, ptr + 4);
}

void CodeGenX86::emit_int64(int64_t val) {
  auto *ptr = reinterpret_cast<uint8_t *>(&val);
  code.insert(code.end(), ptr, ptr + 8);
}

// Helpers for x86_64 instruction encoding (very simplified for MVP)
uint8_t CodeGenX86::get_rex(bool w, PhysicalReg reg, PhysicalReg index,
                            PhysicalReg base) {
  uint8_t rex = 0x40;
  if (w)
    rex |= 0x08; // 64-bit operand
  if (static_cast<int>(reg) > 7)
    rex |= 0x04;
  if (static_cast<int>(index) > 7)
    rex |= 0x02;
  if (static_cast<int>(base) > 7)
    rex |= 0x01;
  return rex;
}

uint8_t CodeGenX86::get_modrm(uint8_t mod, uint8_t reg, uint8_t rm) {
  return (mod << 6) | ((reg & 7) << 3) | (rm & 7);
}

void CodeGenX86::emit_mov_imm(PhysicalReg dst, int64_t imm) {
  emit_byte(get_rex(true, PhysicalReg::NONE, PhysicalReg::NONE, dst));
  emit_byte(0xB8 + (static_cast<uint8_t>(dst) & 7));
  emit_int64(imm);
}

void CodeGenX86::emit_add_reg_reg(PhysicalReg dst, PhysicalReg src) {
  emit_byte(get_rex(true, src, PhysicalReg::NONE, dst));
  emit_byte(0x01); // ADD r/m64, r64
  emit_byte(get_modrm(3, static_cast<uint8_t>(src), static_cast<uint8_t>(dst)));
}

void CodeGenX86::emit_sub_reg_reg(PhysicalReg dst, PhysicalReg src) {
  emit_byte(get_rex(true, src, PhysicalReg::NONE, dst));
  emit_byte(0x29); // SUB r/m64, r64
  emit_byte(get_modrm(3, static_cast<uint8_t>(src), static_cast<uint8_t>(dst)));
}

void CodeGenX86::emit_imul_reg_reg(PhysicalReg dst, PhysicalReg src) {
  emit_byte(get_rex(true, dst, PhysicalReg::NONE, src));
  emit_byte(0x0F);
  emit_byte(0xAF); // IMUL r64, r/m64
  emit_byte(get_modrm(3, static_cast<uint8_t>(dst), static_cast<uint8_t>(src)));
}

// F2 0F 58 /r ADDSD xmm1, xmm2/m64
void CodeGenX86::emit_addsd(PhysicalReg dst, PhysicalReg src) {
  emit_byte(0xF2);
  emit_byte(get_rex(true, dst, PhysicalReg::NONE, src));
  emit_byte(0x0F);
  emit_byte(0x58);
  emit_byte(get_modrm(3, static_cast<uint8_t>(dst), static_cast<uint8_t>(src)));
}

// F2 0F 5C /r SUBSD
void CodeGenX86::emit_subsd(PhysicalReg dst, PhysicalReg src) {
  emit_byte(0xF2);
  emit_byte(get_rex(true, dst, PhysicalReg::NONE, src));
  emit_byte(0x0F);
  emit_byte(0x5C);
  emit_byte(get_modrm(3, static_cast<uint8_t>(dst), static_cast<uint8_t>(src)));
}

// F2 0F 59 /r MULSD
void CodeGenX86::emit_mulsd(PhysicalReg dst, PhysicalReg src) {
  emit_byte(0xF2);
  emit_byte(get_rex(true, dst, PhysicalReg::NONE, src));
  emit_byte(0x0F);
  emit_byte(0x59);
  emit_byte(get_modrm(3, static_cast<uint8_t>(dst), static_cast<uint8_t>(src)));
}

// MOVSD xmm1, m64
void CodeGenX86::emit_load_f64_reg(PhysicalReg dst, PhysicalReg base,
                                   int32_t offset) {
  emit_byte(0xF2);
  emit_byte(get_rex(true, dst, PhysicalReg::NONE, base));
  emit_byte(0x0F);
  emit_byte(0x10);
  emit_byte(
      get_modrm(2, static_cast<uint8_t>(dst), static_cast<uint8_t>(base)));
  emit_int32(offset);
}

// MOVSD m64, xmm1
void CodeGenX86::emit_store_f64_reg(PhysicalReg base, int32_t offset,
                                    PhysicalReg src) {
  emit_byte(0xF2);
  emit_byte(get_rex(true, src, PhysicalReg::NONE, base));
  emit_byte(0x0F);
  emit_byte(0x11);
  emit_byte(
      get_modrm(2, static_cast<uint8_t>(src), static_cast<uint8_t>(base)));
  emit_int32(offset);
}

void CodeGenX86::emit_mov_imm_f64(PhysicalReg dst, double imm) {
  // Fast inline MVP hack: Move via a GPR then into XMM using MOVQ
  emit_mov_imm(PhysicalReg::RAX, *reinterpret_cast<int64_t *>(&imm));
  // 66 REX.W 0F 6E /r MOVQ xmm1, r/m64
  emit_byte(0x66);
  emit_byte(get_rex(true, dst, PhysicalReg::NONE, PhysicalReg::RAX));
  emit_byte(0x0F);
  emit_byte(0x6E);
  emit_byte(get_modrm(3, static_cast<uint8_t>(dst),
                      static_cast<uint8_t>(PhysicalReg::RAX)));
}

// MOV r64, [base + disp32]
void CodeGenX86::emit_load_reg(PhysicalReg dst, PhysicalReg base,
                               int32_t offset) {
  emit_byte(get_rex(true, dst, PhysicalReg::NONE, base));
  emit_byte(0x8B); // MOV r64, r/m64
  emit_byte(get_modrm(2, static_cast<uint8_t>(dst),
                      static_cast<uint8_t>(base))); // mod=2 for disp32
  emit_int32(offset);
}

// MOV [base + disp32], r64
void CodeGenX86::emit_store_reg(PhysicalReg base, int32_t offset,
                                PhysicalReg src) {
  emit_byte(get_rex(true, src, PhysicalReg::NONE, base));
  emit_byte(0x89); // MOV r/m64, r64
  emit_byte(get_modrm(2, static_cast<uint8_t>(src),
                      static_cast<uint8_t>(base))); // mod=2 for disp32
  emit_int32(offset);
}

void CodeGenX86::emit_ret() { emit_byte(0xC3); }

std::vector<uint8_t> CodeGenX86::generate() {
  // MVP System V AMD64 Prologue
  emit_byte(0x55); // push rbp
  emit_byte(0x48);
  emit_byte(0x89);
  emit_byte(0xE5); // mov rbp, rsp

  for (auto &block : function->blocks) {
    for (auto &inst : block->instructions) {

      PhysicalReg dst_reg = PhysicalReg::NONE;
      if (inst->id != -1 && allocator->locations.count(inst->id)) {
        dst_reg = allocator->locations[inst->id].reg;
        // Skipping spill logic (stack offsets) for MVP brevity here
      }

      switch (inst->op) {
      case IROp::CONST_I64:
        if (dst_reg != PhysicalReg::NONE) {
          emit_mov_imm(dst_reg, inst->imm.i64);
        }
        break;
      case IROp::STORE_LOCAL: {
        // Read the target virtual register ID we are storing
        PhysicalReg src_reg = allocator->locations[inst->args[0]].reg;
        int local_idx =
            inst->imm.i64; // The VM virtual local register slot (0-255)

        // Value struct in Lumen is 16 bytes. `type` (4b) + padding (4b) + `as`
        // union (8b) Set type = NUMBER at offset 0
        emit_mov_imm(PhysicalReg::RAX, static_cast<int64_t>(ValueType::NUMBER));
        emit_store_reg(PhysicalReg::RDI, local_idx * 16, PhysicalReg::RAX);

        // Store payload at offset 8 using Floating point store
        // Assuming src_reg maps to an XMM if it held a float. For MVP MVP, we
        // alias it
        emit_store_f64_reg(PhysicalReg::RDI, (local_idx * 16) + 8, src_reg);
        break;
      }
      case IROp::ADD_I64: {
        // Load LHS (args[0]) from memory into xmm0 (alias RAX=0)
        // Load RHS (args[1]) from memory into xmm1 (alias RCX=1)
        int lhs_local = inst->args[0];
        int rhs_local = inst->args[1];

        emit_load_f64_reg(PhysicalReg::RAX, PhysicalReg::RDI,
                          (lhs_local * 16) + 8);
        emit_load_f64_reg(PhysicalReg::RCX, PhysicalReg::RDI,
                          (rhs_local * 16) + 8);

        emit_addsd(PhysicalReg::RAX, PhysicalReg::RCX);

        // Output is dynamically left in dst_reg (mapped to xmm for this op via
        // allocator alias)
        if (dst_reg != PhysicalReg::NONE && dst_reg != PhysicalReg::RAX) {
          // Mock mov xmmX, xmm0
        }
        break;
      }
      case IROp::SUB_I64: {
        int lhs_local = inst->args[0];
        int rhs_local = inst->args[1];
        emit_load_f64_reg(PhysicalReg::RAX, PhysicalReg::RDI,
                          (lhs_local * 16) + 8);
        emit_load_f64_reg(PhysicalReg::RCX, PhysicalReg::RDI,
                          (rhs_local * 16) + 8);
        emit_subsd(PhysicalReg::RAX, PhysicalReg::RCX);
        break;
      }
      case IROp::MUL_I64: {
        int lhs_local = inst->args[0];
        int rhs_local = inst->args[1];
        emit_load_f64_reg(PhysicalReg::RAX, PhysicalReg::RDI,
                          (lhs_local * 16) + 8);
        emit_load_f64_reg(PhysicalReg::RCX, PhysicalReg::RDI,
                          (rhs_local * 16) + 8);
        emit_mulsd(PhysicalReg::RAX, PhysicalReg::RCX);
        break;
      }
      case IROp::RETURN: {
        // The return value sits in xmm0 (aliased as RAX in our scheme).
        // The JIT function writes the result back into registers[ret_local].
        int ret_local = inst->args[0];

        // Set type tag to NUMBER at registers[ret_local] offset
        emit_mov_imm(PhysicalReg::RCX, static_cast<int64_t>(ValueType::NUMBER));
        emit_store_reg(PhysicalReg::RDI, ret_local * 16, PhysicalReg::RCX);

        // Store the f64 payload (left in xmm0/RAX) back to
        // registers[ret_local].as.number
        emit_store_f64_reg(PhysicalReg::RDI, (ret_local * 16) + 8,
                           PhysicalReg::RAX);

        // Epilogue -- convention: callee-saved RBP, then return void
        emit_byte(0x5D); // pop rbp
        emit_ret();
        break;
      }
      case IROp::GUARD_TYPE: {
        // Compare the type tag of registers[local_idx].type against expected
        // inst->args[0] is the virtual reg (local index), inst->imm.i64 is
        // expected IRType
        int local_idx = inst->args[0];
        IRType expected = static_cast<IRType>(inst->imm.i64);

        // We only guard NUMBER (IRType::I64 and F64 both correspond to
        // ValueType::NUMBER)
        if (expected == IRType::I64 || expected == IRType::F64) {
          // CMP QWORD PTR [rdi + local_idx*16], ValueType::NUMBER
          // 48 83 BF disp32 imm8  => CMP r/m64, imm8
          emit_byte(0x48);
          emit_byte(0x83);
          emit_byte(0xBF);
          emit_int32(local_idx * 16);
          emit_byte(static_cast<uint8_t>(ValueType::NUMBER));

          // JNE rel8 => 0x75 offset  (forward jump over normal path)
          // For deopt MVP: just emit a JNE to the epilogue (bail)
          emit_byte(0x75); // JNE rel8
          emit_byte(
              0x04); // skip 2 bytes: jmp past the pop+ret epilogue placeholder
                     // Normal path continues inline
        }
        break;
      }
      case IROp::CONST_F64:
        if (dst_reg != PhysicalReg::NONE) {
          emit_mov_imm_f64(dst_reg, inst->imm.f64);
        }
        break;
      default:
        break;
      }
    }
  }

  // Default Epilogue/Return if control flow drops off
  emit_byte(0x5D); // pop rbp
  emit_ret();

  return code;
}

} // namespace lumen
