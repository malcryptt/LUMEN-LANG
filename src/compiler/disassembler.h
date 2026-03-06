#pragma once

#include "bytecode.h"
#include <string_view>

namespace lumen {

class Disassembler {
public:
    static void disassemble_chunk(const Chunk& chunk, std::string_view name);
    static int disassemble_instruction(const Chunk& chunk, int offset);

private:
    static int simple_instruction(std::string_view name, int offset);
    static int constant_instruction(std::string_view name, const Chunk& chunk, int offset);
    static int byte_instruction(std::string_view name, const Chunk& chunk, int offset);
    static int jump_instruction(std::string_view name, int sign, const Chunk& chunk, int offset);
};

} // namespace lumen
