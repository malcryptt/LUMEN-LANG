#include "../lexer/lexer.h"
#include "../parser/parser.h"
#include "compiler.h"
#include <fstream>
#include <iostream>

namespace lumen {

void AOTCompiler::build_binary(const std::string &source,
                               const std::string &output_name) {
  Lexer lexer(source);
  auto tokens = lexer.tokenize();
  Parser parser(tokens);
  auto ast = parser.parse();

  Compiler compiler;
  ObjFunction *func = compiler.compile(ast);

  // Create a self-contained C++ runner
  std::ofstream runner("lumen_out.cpp");
  runner << "#include \"vm/vm.h\"\n"
         << "#include \"vm/object.h\"\n"
         << "#include <vector>\n\n"
         << "using namespace lumen;\n\n"
         << "int main() {\n"
         << "  VM vm;\n"
         << "  ObjFunction* func = new ObjFunction();\n"
         << "  func->name = new ObjString(\"top\");\n\n";

  // Constants
  for (size_t i = 0; i < func->chunk.constants.size(); ++i) {
    Value v = func->chunk.constants[i];
    if (v.is_number()) {
      runner << "  func->chunk.constants.push_back(NumberValue("
             << v.as_number() << "));\n";
    } else if (v.is_obj() && v.as_obj()->type == ObjType::STRING) {
      runner << "  func->chunk.constants.push_back(ObjValue(new ObjString(\""
             << as_string(v)->chars << "\")));\n";
    } else {
      runner << "  func->chunk.constants.push_back(NilValue());\n";
    }
  }

  // Bytecode
  runner << "\n  static const uint8_t code[] = {";
  for (size_t i = 0; i < func->chunk.code.size(); ++i) {
    runner << (int)func->chunk.code[i]
           << (i == func->chunk.code.size() - 1 ? "" : ", ");
  }
  runner << "};\n";
  runner << "  for(auto b : code) func->chunk.code.push_back(b);\n\n";

  runner << "  vm.interpret(func);\n"
         << "  return 0;\n"
         << "}\n";
  runner.close();

  std::string cmd = "g++ -O3 lumen_out.cpp -llumen -o " + output_name;
  std::cout << "AOT: Native C++ source generated in lumen_out.cpp\n";
  std::cout << "To build: " << cmd << "\n";
}
} // namespace lumen
