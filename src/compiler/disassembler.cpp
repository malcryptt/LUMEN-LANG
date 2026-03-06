#include "disassembler.h"
#include <iostream>
#include <iomanip>

namespace lumen {

void Disassembler::disassemble_chunk(const Chunk& chunk, std::string_view name) {
    std::cout << "== " << name << " ==\n";

    for (int offset = 0; offset < chunk.code.size();) {
        offset = disassemble_instruction(chunk, offset);
    }
}

int Disassembler::simple_instruction(std::string_view name, int offset) {
    std::cout << name << "\n";
    return offset + 1;
}

int Disassembler::byte_instruction(std::string_view name, const Chunk& chunk, int offset) {
    uint8_t slot = chunk.code[offset + 1];
    std::cout << std::left << std::setw(16) << name << " " << std::setw(4) << static_cast<int>(slot) << "\n";
    return offset + 2;
}

int Disassembler::jump_instruction(std::string_view name, int sign, const Chunk& chunk, int offset) {
    uint16_t jump = static_cast<uint16_t>(chunk.code[offset + 1] << 8);
    jump |= chunk.code[offset + 2];
    std::cout << std::left << std::setw(16) << name << " " << std::setw(4) << offset << " -> " 
              << offset + 3 + sign * jump << "\n";
    return offset + 3;
}

int Disassembler::constant_instruction(std::string_view name, const Chunk& chunk, int offset) {
    uint8_t constant = chunk.code[offset + 1];
    std::cout << std::left << std::setw(16) << name << " " << std::setw(4) << static_cast<int>(constant) << " '";
    std::cout << chunk.constants[constant].to_string() << "'\n";
    return offset + 2;
}

int Disassembler::disassemble_instruction(const Chunk& chunk, int offset) {
    std::cout << std::setfill('0') << std::setw(4) << offset << " " << std::setfill(' ');
    if (offset > 0 && chunk.lines[offset] == chunk.lines[offset - 1]) {
        std::cout << "   | ";
    } else {
        std::cout << std::setw(4) << chunk.lines[offset] << " ";
    }

    uint8_t instruction = chunk.code[offset];
    switch (instruction) {
        case OP_CONSTANT: return constant_instruction("OP_CONSTANT", chunk, offset);
        case OP_NIL: return simple_instruction("OP_NIL", offset);
        case OP_TRUE: return simple_instruction("OP_TRUE", offset);
        case OP_FALSE: return simple_instruction("OP_FALSE", offset);
        case OP_POP: return simple_instruction("OP_POP", offset);
        case OP_LOAD_LOCAL: return byte_instruction("OP_LOAD_LOCAL", chunk, offset);
        case OP_STORE_LOCAL: return byte_instruction("OP_STORE_LOCAL", chunk, offset);
        case OP_LOAD_GLOBAL: return constant_instruction("OP_LOAD_GLOBAL", chunk, offset);
        case OP_DEFINE_GLOBAL: return constant_instruction("OP_DEFINE_GLOBAL", chunk, offset);
        case OP_STORE_GLOBAL: return constant_instruction("OP_STORE_GLOBAL", chunk, offset);
        case OP_LOAD_UPVAL: return byte_instruction("OP_LOAD_UPVAL", chunk, offset);
        case OP_STORE_UPVAL: return byte_instruction("OP_STORE_UPVAL", chunk, offset);
        case OP_EQUAL: return simple_instruction("OP_EQUAL", offset);
        case OP_GREATER: return simple_instruction("OP_GREATER", offset);
        case OP_LESS: return simple_instruction("OP_LESS", offset);
        case OP_ADD: return simple_instruction("OP_ADD", offset);
        case OP_SUBTRACT: return simple_instruction("OP_SUBTRACT", offset);
        case OP_MULTIPLY: return simple_instruction("OP_MULTIPLY", offset);
        case OP_DIVIDE: return simple_instruction("OP_DIVIDE", offset);
        case OP_NOT: return simple_instruction("OP_NOT", offset);
        case OP_NEGATE: return simple_instruction("OP_NEGATE", offset);
        case OP_PRINT: return simple_instruction("OP_PRINT", offset);
        case OP_JUMP: return jump_instruction("OP_JUMP", 1, chunk, offset);
        case OP_JUMP_IF_FALSE: return jump_instruction("OP_JUMP_IF_FALSE", 1, chunk, offset);
        case OP_LOOP: return jump_instruction("OP_LOOP", -1, chunk, offset);
        case OP_CALL: return byte_instruction("OP_CALL", chunk, offset);
        case OP_CLOSURE: {
            offset++;
            uint8_t constant = chunk.code[offset++];
            std::cout << std::left << std::setw(16) << "OP_CLOSURE" << " " << std::setw(4) << static_cast<int>(constant) << " ";
            std::cout << chunk.constants[constant].to_string() << "\n";
            // We would need to read upval count from function obj here, avoiding that for brevity now
            return offset;
        }
        case OP_CLOSE_UPVALUE: return simple_instruction("OP_CLOSE_UPVALUE", offset);
        case OP_RETURN: return simple_instruction("OP_RETURN", offset);
        case OP_CLASS: return constant_instruction("OP_CLASS", chunk, offset);
        case OP_INHERIT: return simple_instruction("OP_INHERIT", offset);
        case OP_GET_PROPERTY: return constant_instruction("OP_GET_PROPERTY", chunk, offset);
        case OP_SET_PROPERTY: return constant_instruction("OP_SET_PROPERTY", chunk, offset);
        case OP_GET_SUPER: return constant_instruction("OP_GET_SUPER", chunk, offset);
        case OP_METHOD: return constant_instruction("OP_METHOD", chunk, offset);
        default:
            std::cout << "Unknown opcode " << static_cast<int>(instruction) << "\n";
            return offset + 1;
    }
}

} // namespace lumen
