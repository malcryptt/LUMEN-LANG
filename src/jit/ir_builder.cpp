#include "ir_builder.h"
#include <unordered_set>

namespace lumen {

IRBuilder::IRBuilder(ObjFunction *function) : function(function) {
  profile = jit_profiler.get_profile(function);
  locals.resize(256, -1);
}

// ----- Type helpers -----

IRType IRBuilder::to_ir_type(ValueType vt) {
  switch (vt) {
  case ValueType::NUMBER:
    return IRType::F64; // Lumen numbers are doubles
  case ValueType::BOOL:
    return IRType::BOOL;
  case ValueType::OBJ:
    return IRType::OBJ_PTR;
  default:
    return IRType::NONE;
  }
}

IRType IRBuilder::get_profiled_type(size_t offset) {
  auto it = profile.find(offset);
  if (it != profile.end())
    return to_ir_type(it->second.type);
  return IRType::NONE;
}

// ----- Emission helpers -----

int IRBuilder::emit(IROp op, IRType type, std::vector<int> args) {
  int id = ir_fn->alloc_reg();
  auto inst = std::make_unique<IRInst>(op, type, id);
  inst->args = std::move(args);
  current_block->add_inst(std::move(inst));
  return id;
}

int IRBuilder::emit_const_i64(int64_t val) {
  int id = emit(IROp::CONST_I64, IRType::I64);
  current_block->instructions.back()->imm.i64 = val;
  return id;
}

int IRBuilder::emit_const_f64(double val) {
  int id = emit(IROp::CONST_F64, IRType::F64);
  current_block->instructions.back()->imm.f64 = val;
  return id;
}

int IRBuilder::emit_const_bool(bool val) {
  int id = emit(IROp::CONST_BOOL, IRType::BOOL);
  current_block->instructions.back()->imm.b = val;
  return id;
}

void IRBuilder::emit_guard(int val_id, IRType expected_type) {
  emit(IROp::GUARD_TYPE, IRType::NONE, {val_id});
  current_block->instructions.back()->imm.i64 =
      static_cast<int64_t>(expected_type);
}

// ----- 2-Pass CFG Builder -----

std::unique_ptr<IRFunction> IRBuilder::build() {
  ir_fn = std::make_unique<IRFunction>();

  uint8_t *bytecode = function->chunk.code.data();
  size_t len = function->chunk.code.size();

  // ---- Pass 1: Identify basic-block leaders ----
  std::unordered_set<size_t> leaders;
  leaders.insert(0); // Entry is always a leader

  for (size_t i = 0; i < len;) {
    uint8_t op = bytecode[i];
    size_t instr_start = i;
    i++;

    switch (op) {
    case OP_JUMP:
    case OP_JUMP_IF_FALSE:
    case OP_LOOP: {
      // For JUMP_IF_FALSE: reg (1 byte) + offset (2 bytes)
      // For JUMP / LOOP: offset (2 bytes)
      uint8_t r = 0;
      if (op == OP_JUMP_IF_FALSE) {
        r = bytecode[i++];
      }
      uint16_t offset = (bytecode[i] << 8) | bytecode[i + 1];
      i += 2;

      // Fall-through is a new leader
      leaders.insert(i);
      // Jump target is a new leader
      if (op == OP_LOOP)
        leaders.insert(instr_start - offset + 1); // back-edge
      else
        leaders.insert(i + offset);
      break;
    }
    case OP_RETURN:
      i++; // ret_reg
      leaders.insert(i);
      break;
    // Opcodes that consume extra bytes:
    case OP_CONSTANT:
      i += 2;
      break; // dst + const_idx
    case OP_LOAD_LOCAL:
      i += 2;
      break; // dst + src
    case OP_ADD:
    case OP_SUBTRACT:
    case OP_MULTIPLY:
    case OP_DIVIDE:
    case OP_EQUAL:
    case OP_LESS:
    case OP_GREATER:
      i += 3;
      break; // dst + lhs + rhs
    case OP_NOT:
    case OP_NEGATE:
      i += 2;
      break;
    case OP_PRINT:
      i += 1;
      break;
    case OP_CALL:
      i += 3;
      break; // callee + argc + ret
    case OP_NIL:
    case OP_TRUE:
    case OP_FALSE:
    case OP_POP:
      break;
    default:
      break;
    }
  }

  // ---- Allocate one IRBlock per leader, keyed by bytecode offset ----
  // Map: bytecode_offset -> IRBlock*
  std::unordered_map<size_t, IRBlock *> offset_to_block;
  for (size_t leader : leaders) {
    IRBlock *blk = ir_fn->create_block();
    offset_to_block[leader] = blk;
  }

  // ---- Pass 2: Translate bytecode instructions into SSA IR ----
  current_block = offset_to_block[0];

  for (size_t i = 0; i < len;) {
    // Switch block at every leader boundary
    if (offset_to_block.count(i) && offset_to_block[i] != current_block) {
      current_block = offset_to_block[i];
    }

    size_t offset = i;
    uint8_t instruction = bytecode[i++];

    switch (instruction) {
    case OP_CONSTANT: {
      uint8_t reg = bytecode[i++];
      uint8_t const_idx = bytecode[i++];
      Value constant = function->chunk.constants[const_idx];
      int id = -1;

      if (constant.is_number()) {
        // Use F64 since Lumen numbers are doubles
        id = emit_const_f64(constant.as_number());
      } else if (constant.is_bool()) {
        id = emit_const_bool(constant.as_bool());
      }

      if (id != -1) {
        int store = emit(IROp::STORE_LOCAL, IRType::NONE, {id});
        current_block->instructions.back()->imm.i64 = reg;
        locals[reg] = id;
      }
      break;
    }
    case OP_LOAD_LOCAL: {
      uint8_t dst = bytecode[i++];
      uint8_t src = bytecode[i++];
      locals[dst] = locals[src]; // SSA value propagation
      // Emit a copy so regalloc can track liveness
      if (locals[src] != -1) {
        emit(IROp::STORE_LOCAL, IRType::NONE, {locals[src]});
        current_block->instructions.back()->imm.i64 = dst;
      }
      break;
    }
    case OP_ADD:
    case OP_SUBTRACT:
    case OP_MULTIPLY: {
      uint8_t dst = bytecode[i++];
      uint8_t lhs = bytecode[i++];
      uint8_t rhs = bytecode[i++];

      IRType ltype = get_profiled_type(offset);
      IRType rtype = get_profiled_type(offset + 1);

      int lid = locals[lhs];
      int rid = locals[rhs];

      if (lid != -1 && rid != -1) {
        // Preference for F64 as primary Lumen number type
        emit_guard(lid, IRType::F64);
        emit_guard(rid, IRType::F64);

        IROp math_op;
        if (ltype == IRType::F64 || rtype == IRType::F64) {
          math_op = (instruction == OP_ADD)        ? IROp::ADD_F64
                    : (instruction == OP_SUBTRACT) ? IROp::SUB_F64
                                                   : IROp::MUL_F64;
        } else {
          math_op = (instruction == OP_ADD)        ? IROp::ADD_I64
                    : (instruction == OP_SUBTRACT) ? IROp::SUB_I64
                                                   : IROp::MUL_I64;
        }

        int res = emit(math_op, IRType::F64, {lid, rid});
        locals[dst] = res;
        emit(IROp::STORE_LOCAL, IRType::NONE, {res});
        current_block->instructions.back()->imm.i64 = dst;
      }
      break;
    }
    case OP_CALL:
    case OP_TAIL_CALL: {
      uint8_t callee_reg = bytecode[i++];
      uint8_t argc = bytecode[i++];
      uint8_t ret_reg = bytecode[i++];

      int callee_id = locals[callee_reg];
      if (callee_id != -1) {
        std::vector<int> args = {callee_id};
        for (int a = 0; a < argc; a++) {
          int arg_id = locals[callee_reg + 1 + a];
          if (arg_id != -1)
            args.push_back(arg_id);
        }

        // Simplified Inlining: If we had a table of 'small' IRFunctions,
        // we would splice their blocks here. For now, we emit an IR CALL.
        int res = emit(IROp::CALL, IRType::NONE, args);
        locals[ret_reg] = res;
        emit(IROp::STORE_LOCAL, IRType::NONE, {res});
        current_block->instructions.back()->imm.i64 = ret_reg;

        if (instruction == OP_TAIL_CALL) {
          emit(IROp::RETURN, IRType::NONE, {res});
        }
      }
      break;
    }
    case OP_RETURN: {
      uint8_t ret_reg = bytecode[i++];
      int ret_id = locals[ret_reg];
      if (ret_id != -1)
        emit(IROp::RETURN, IRType::NONE, {ret_id});
      break;
    }
    case OP_NOT: {
      uint8_t dst = bytecode[i++];
      uint8_t src = bytecode[i++];
      // MVP: skip boolean NOT for now (no XOR emitter yet)
      break;
    }
    case OP_JUMP: {
      uint16_t jmp_offset = (bytecode[i] << 8) | bytecode[i + 1];
      i += 2;
      size_t target = i + jmp_offset;
      emit(IROp::JUMP, IRType::NONE);
      // Wire successor
      if (offset_to_block.count(target))
        current_block->successors.push_back(offset_to_block[target]->id);
      break;
    }
    case OP_JUMP_IF_FALSE: {
      uint8_t reg = bytecode[i++];
      uint16_t jmp_offset = (bytecode[i] << 8) | bytecode[i + 1];
      i += 2;
      size_t fall_through = i;
      size_t taken = i + jmp_offset;
      int rid = locals[reg];
      if (rid != -1)
        emit(IROp::BRANCH, IRType::NONE, {rid});
      if (offset_to_block.count(fall_through))
        current_block->successors.push_back(offset_to_block[fall_through]->id);
      if (offset_to_block.count(taken))
        current_block->successors.push_back(offset_to_block[taken]->id);
      break;
    }
    case OP_LOOP: {
      uint16_t jmp_offset = (bytecode[i] << 8) | bytecode[i + 1];
      i += 2;
      // back-edge; for now just emit a JUMP placeholder
      emit(IROp::JUMP, IRType::NONE);
      break;
    }
    // Skip unknown / unimplemented opcodes -- they fall through to the
    // interpreter
    default:
      break;
    }
  }

  return std::move(ir_fn);
}

} // namespace lumen
