#include "disassembler.h"
#include "../vm/vm.h"
#include <iomanip>
#include <iostream>

namespace lumen {

void Disassembler::disassemble_chunk(const Chunk &chunk,
                                     std::string_view name) {
  std::cout << "== " << name << " ==\n";

  for (int offset = 0; offset < chunk.code.size();) {
    offset = disassemble_instruction(chunk, offset);
  }

  for (const Value &constant : chunk.constants) {
    if (constant.is_obj() && constant.as_obj()->type == ObjType::FUNCTION) {
      ObjFunction *func = static_cast<ObjFunction *>(constant.as_obj());
      disassemble_chunk(func->chunk, func->name->chars);
    }
  }
}

#define CHECK_BOUNDS(n)                                                        \
  if (offset + (n) > chunk.code.size()) {                                      \
    std::cout << "\n[!] OUT OF BOUNDS READ at offset " << offset               \
              << ": opcode " << (int)chunk.code[offset] << ", required "       \
              << (n) << " but size is " << chunk.code.size() << "\n";          \
    return chunk.code.size();                                                  \
  }

int Disassembler::simple_instruction(std::string_view name, int offset) {
  std::cout << name << "\n";
  return offset + 1;
}

int Disassembler::byte_instruction(std::string_view name, const Chunk &chunk,
                                   int offset) {
  CHECK_BOUNDS(2);
  uint8_t slot = chunk.code[offset + 1];
  std::cout << std::left << std::setw(16) << name << " " << std::setw(4)
            << static_cast<int>(slot) << "\n";
  return offset + 2;
}

int Disassembler::jump_instruction(std::string_view name, int sign,
                                   const Chunk &chunk, int offset) {
  CHECK_BOUNDS(3);
  uint16_t jump = static_cast<uint16_t>(chunk.code[offset + 1] << 8);
  jump |= chunk.code[offset + 2];
  std::cout << std::left << std::setw(16) << name << " " << std::setw(4)
            << offset << " -> " << offset + 3 + sign * jump << "\n";
  return offset + 3;
}

int jump_reg_instruction(std::string_view name, int sign, const Chunk &chunk,
                         int offset) {
  uint8_t reg = chunk.code[offset + 1];
  uint16_t jump = static_cast<uint16_t>(chunk.code[offset + 2] << 8);
  jump |= chunk.code[offset + 3];
  std::cout << std::left << std::setw(16) << name << " reg=" << (int)reg << " "
            << std::setw(4) << offset << " -> " << offset + 4 + sign * jump
            << "\n";
  return offset + 4;
}

int Disassembler::constant_instruction(std::string_view name,
                                       const Chunk &chunk, int offset) {
  CHECK_BOUNDS(2);
  uint8_t constant = chunk.code[offset + 1];
  std::cout << std::left << std::setw(16) << name << " " << std::setw(4)
            << static_cast<int>(constant) << " '";
  if (constant < chunk.constants.size())
    std::cout << chunk.constants[constant].to_string() << "'\n";
  else
    std::cout << "<invalid constant>'\n";
  return offset + 2;
}

int reg_constant_instruction(const std::string &name, const Chunk &chunk,
                             int offset) {
  uint8_t reg = chunk.code[offset + 1];
  uint8_t constant = chunk.code[offset + 2];
  std::cout << std::left << std::setw(16) << name << " reg=" << (int)reg << " "
            << std::setw(4) << static_cast<int>(constant) << " '";
  if (constant < chunk.constants.size())
    std::cout << chunk.constants[constant].to_string() << "'\n";
  else
    std::cout << "<invalid constant>'\n";
  return offset + 3;
}

int constant_reg_instruction(const std::string &name, const Chunk &chunk,
                             int offset) {
  CHECK_BOUNDS(3);
  uint8_t constant = chunk.code[offset + 1];
  uint8_t reg = chunk.code[offset + 2];
  std::cout << std::left << std::setw(16) << name << " " << std::setw(4)
            << static_cast<int>(constant) << " '";
  if (constant < chunk.constants.size())
    std::cout << chunk.constants[constant].to_string() << "' reg=" << (int)reg
              << "\n";
  else
    std::cout << "<invalid constant>' reg=" << (int)reg << "\n";
  return offset + 3;
  return offset + 3;
}

int reg_constant_reg_instruction(const std::string &name, const Chunk &chunk,
                                 int offset) {
  uint8_t r1 = chunk.code[offset + 1];
  uint8_t constant = chunk.code[offset + 2];
  uint8_t r2 = chunk.code[offset + 3];
  std::cout << std::left << std::setw(16) << name << " reg_obj=" << (int)r1
            << " func/prop=" << (int)constant << " '";
  if (constant < chunk.constants.size())
    std::cout << chunk.constants[constant].to_string() << "' dst=" << (int)r2
              << "\n";
  else
    std::cout << "<invalid constant>' dst=" << (int)r2 << "\n";
  return offset + 4;
  return offset + 4;
}

int call_instruction(const std::string &name, const Chunk &chunk, int offset) {
  CHECK_BOUNDS(4);
  uint8_t callee = chunk.code[offset + 1];
  uint8_t args = chunk.code[offset + 2];
  uint8_t ret = chunk.code[offset + 3];
  std::cout << std::left << std::setw(16) << name << " callee=" << (int)callee
            << " args=" << (int)args << " ret=" << (int)ret << "\n";
  return offset + 4;
}

int byte_byte_instruction(const std::string &name, const Chunk &chunk,
                          int offset) {
  CHECK_BOUNDS(3);
  uint8_t r1 = chunk.code[offset + 1];
  uint8_t r2 = chunk.code[offset + 2];
  std::cout << std::left << std::setw(16) << name << " dst=" << (int)r1
            << " src=" << (int)r2 << "\n";
  return offset + 3;
}

int binary_instruction(const std::string &name, const Chunk &chunk,
                       int offset) {
  uint8_t lhs = chunk.code[offset + 1];
  uint8_t rhs = chunk.code[offset + 2];
  uint8_t dst = chunk.code[offset + 3];
  std::cout << std::left << std::setw(16) << name << " lhs=" << (int)lhs
            << " rhs=" << (int)rhs << " dst=" << (int)dst << "\n";
  return offset + 4;
}

int Disassembler::disassemble_instruction(const Chunk &chunk, int offset) {
  std::cout << std::setfill('0') << std::setw(4) << offset << " "
            << std::setfill(' ');
  if (offset > 0 && chunk.lines[offset] == chunk.lines[offset - 1]) {
    std::cout << "   | ";
  } else {
    std::cout << std::setw(4) << chunk.lines[offset] << " ";
  }

  uint8_t instruction = chunk.code[offset];
  switch (instruction) {
  case OP_CONSTANT:
    // In vm_opcodes.cpp: op_constant reads register then constant.
    // Wait, vm.cpp OP_CONSTANT: reg = READ_BYTE(); constant = READ_CONSTANT();
    // This is `reg`, then `constant`. So it's 3 bytes!
    return reg_constant_instruction("OP_CONSTANT", chunk, offset);
  case OP_NIL:
    return byte_instruction("OP_NIL", chunk, offset); // reads reg
  case OP_TRUE:
    return byte_instruction("OP_TRUE", chunk, offset); // reads reg
  case OP_FALSE:
    return byte_instruction("OP_FALSE", chunk, offset); // reads reg
  case OP_POP:
    return simple_instruction("OP_POP", offset);
  case OP_LOAD_LOCAL:
    return byte_byte_instruction("OP_LOAD_LOCAL", chunk, offset);
  case OP_STORE_LOCAL:
    return byte_byte_instruction("OP_STORE_LOCAL", chunk, offset);
  case OP_LOAD_GLOBAL:
    return constant_reg_instruction("OP_LOAD_GLOBAL", chunk, offset);
  case OP_DEFINE_GLOBAL:
    return constant_reg_instruction("OP_DEFINE_GLOBAL", chunk, offset);
  case OP_STORE_GLOBAL:
    return constant_reg_instruction("OP_STORE_GLOBAL", chunk, offset);
  case OP_LOAD_UPVAL:
    return byte_instruction("OP_LOAD_UPVAL", chunk, offset);
  case OP_STORE_UPVAL:
    return byte_instruction("OP_STORE_UPVAL", chunk, offset);
  case OP_EQUAL:
    return binary_instruction("OP_EQUAL", chunk, offset);
  case OP_GREATER:
    return binary_instruction("OP_GREATER", chunk, offset);
  case OP_LESS:
    return binary_instruction("OP_LESS", chunk, offset);
  case OP_ADD:
    return binary_instruction("OP_ADD", chunk, offset);
  case OP_SUBTRACT:
    return binary_instruction("OP_SUBTRACT", chunk, offset);
  case OP_MULTIPLY:
    return binary_instruction("OP_MULTIPLY", chunk, offset);
  case OP_DIVIDE:
    return binary_instruction("OP_DIVIDE", chunk, offset);
  case OP_NOT:
    return byte_byte_instruction("OP_NOT", chunk, offset);
  case OP_NEGATE:
    return byte_byte_instruction("OP_NEGATE", chunk, offset);
  case OP_PRINT:
    return byte_instruction("OP_PRINT", chunk, offset);
  case OP_JUMP:
    return jump_instruction("OP_JUMP", 1, chunk, offset);
  case OP_JUMP_IF_FALSE:
    return jump_reg_instruction("OP_JUMP_IF_FALSE", 1, chunk, offset);
  case OP_LOOP:
    return jump_instruction("OP_LOOP", -1, chunk, offset);
  case OP_CALL:
    return call_instruction("OP_CALL", chunk, offset);
  case OP_CLOSURE: {
    uint8_t reg = chunk.code[offset + 1];
    uint8_t constant = chunk.code[offset + 2];
    std::cout << std::left << std::setw(16) << "OP_CLOSURE"
              << " reg=" << (int)reg << " func=" << (int)constant << " ";
    if (constant < chunk.constants.size())
      std::cout << chunk.constants[constant].to_string() << "\n";
    else
      std::cout << "<invalid constant>\n";
    return offset + 3;
  }
  case OP_CLOSE_UPVALUE:
    return byte_instruction("OP_CLOSE_UPVALUE", chunk, offset);
  case OP_RETURN:
    return simple_instruction("OP_RETURN", offset);
  case OP_CLASS:
    return constant_reg_instruction("OP_CLASS", chunk,
                                    offset); // waits, reg then const? compiler
                                             // emits OP_CLASS, reg, constant
  case OP_INHERIT:
    return byte_instruction("OP_INHERIT", chunk, offset);
  case OP_GET_PROPERTY:
    return reg_constant_reg_instruction("OP_GET_PROPERTY", chunk, offset);
  case OP_SET_PROPERTY:
    return reg_constant_reg_instruction("OP_SET_PROPERTY", chunk, offset);
  case OP_GET_SUPER:
    return reg_constant_instruction("OP_GET_SUPER", chunk, offset);
  case OP_METHOD:
    return constant_reg_instruction("OP_METHOD", chunk, offset);
  case OP_MODULO:
    return binary_instruction("OP_MODULO", chunk, offset);
  case OP_POWER:
    return binary_instruction("OP_POWER", chunk, offset);
  case OP_BUILD_LIST:
    return byte_instruction("OP_BUILD_LIST", chunk, offset);
  case OP_BUILD_MAP:
    return byte_byte_instruction("OP_BUILD_MAP", chunk, offset);
  case OP_BUILD_BYTES:
    return byte_byte_instruction("OP_BUILD_BYTES", chunk, offset);
  case OP_INDEX_GET:
    return binary_instruction("OP_INDEX_GET", chunk, offset);
  case OP_INDEX_SET:
    return binary_instruction("OP_INDEX_SET", chunk, offset);
  case OP_SPREAD:
    return byte_instruction("OP_SPREAD", chunk, offset);
  case OP_JUMP_IF_NIL:
    return jump_reg_instruction("OP_JUMP_IF_NIL", 1, chunk, offset);
  case OP_NULL_COALESCE:
    return simple_instruction("OP_NULL_COALESCE", offset);
  case OP_PIPE:
    return simple_instruction("OP_PIPE", offset);
  case OP_TAIL_CALL:
    return byte_instruction("OP_TAIL_CALL", chunk, offset);
  case OP_CONST_DEFINE: {
    uint8_t constant = chunk.code[offset + 1];
    uint8_t reg = chunk.code[offset + 2];
    std::cout << std::left << std::setw(16) << "OP_CONST_DEFINE" << " "
              << std::setw(4) << (int)constant << " '";
    if (constant < chunk.constants.size())
      std::cout << chunk.constants[constant].to_string() << "' reg=" << (int)reg
                << "\n";
    else
      std::cout << "<invalid constant>' reg=" << (int)reg << "\n";
    return offset + 3;
  }
  case OP_VAL_DEFINE: {
    uint8_t constant = chunk.code[offset + 1];
    uint8_t reg = chunk.code[offset + 2];
    std::cout << std::left << std::setw(16) << "OP_VAL_DEFINE" << " "
              << std::setw(4) << (int)constant << " '";
    if (constant < chunk.constants.size())
      std::cout << chunk.constants[constant].to_string() << "' reg=" << (int)reg
                << "\n";
    else
      std::cout << "<invalid constant>' reg=" << (int)reg << "\n";
    return offset + 3;
  }
  case OP_IMPORT:
    return byte_instruction("OP_IMPORT", chunk, offset);
  case OP_IMPORT_FROM: {
    uint8_t dst = chunk.code[offset + 1];
    uint8_t mod = chunk.code[offset + 2];
    uint8_t sym = chunk.code[offset + 3];
    std::cout << std::left << std::setw(16) << "OP_IMPORT_FROM"
              << " reg=" << (int)dst << " mod=" << (int)mod << " ('"
              << chunk.constants[mod].to_string() << "')"
              << " sym=" << (int)sym << " ('"
              << chunk.constants[sym].to_string() << "')\n";
    return offset + 4;
  }
  case OP_EXPORT:
    return byte_instruction("OP_EXPORT", chunk, offset);
  case OP_RAISE:
    return byte_instruction("OP_RAISE", chunk, offset);
  case OP_TRY_BEGIN:
    return jump_instruction("OP_TRY_BEGIN", 1, chunk, offset);
  case OP_TRY_END:
    return simple_instruction("OP_TRY_END", offset);
  case OP_CATCH:
    return byte_instruction("OP_CATCH", chunk, offset);
  case OP_FINALLY:
    return simple_instruction("OP_FINALLY", offset);
  case OP_ASSERT:
    return byte_instruction("OP_ASSERT", chunk, offset);
  default:
    std::cout << "Unknown opcode " << static_cast<int>(instruction) << "\n";
    return offset + 1;
  }
}

} // namespace lumen
