#include <stdint.h>
#include <stddef.h>
#include <string>
#include "../../src/lexer/lexer.h"
#include "../../src/parser/parser.h"

using namespace lumen;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size == 0) return 0;
    
    std::string source(reinterpret_cast<const char*>(data), size);
    
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    
    Parser parser(tokens);
    auto ast = parser.parse();
    
    // Validating parser doesn't crash on garbage data
    return 0;
}
