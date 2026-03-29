#include "compiler.h"
#include <fstream>
#include <iostream>

namespace lumen {

class AOTCompiler {
public:
  static void build_binary(const std::string &source,
                           const std::string &output_name) {
    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(tokens);
    auto ast = parser.parse();

    Compiler compiler;
    ObjFunction *func = compiler.compile(ast);

    // Serialize bytecode to a C header
    std::ofstream header("lumen_bundle.h");
    header << "#pragma once\n";
    header << "unsigned char lumen_bytecode[] = {";
    for (size_t i = 0; i < func->chunk.code.size(); ++i) {
      header << (int)func->chunk.code[i]
             << (i == func->chunk.code.size() - 1 ? "" : ",");
    }
    header << "};\n";
    header.close();

    // Create a runner.cpp
    std::ofstream runner("lumen_runner.cpp");
    runner << "#include \"vm/vm.h\"\n"
           << "#include \"lumen_bundle.h\"\n"
           << "int main() {\n"
           << "  lumen::VM vm;\n"
           << "  // Logic to load bytecode into ObjFunction and run it\n"
           << "  return 0;\n"
           << "}\n";
    runner.close();

    // System call to compile
    std::string cmd = "g++ -O3 lumen_runner.cpp -llumen -o " + output_name;
    // system(cmd.c_str());
    std::cout << "AOT: Bundle generated. Run: " << cmd << "\n";
  }
};

} // namespace lumen
