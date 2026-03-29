#include "compiler/compiler.h"
#include "lang/tail_call.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "vm/vm.h"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace lumen;

void run_repl() {
  std::cout << "Lumen 3.0.0 (Hardened) -- type 'exit' or Ctrl+D to quit\n";
  VM vm;
  std::string line;
  while (true) {
    std::cout << ">>> ";
    if (!std::getline(std::cin, line) || line == "exit") {
      break;
    }

    Lexer lexer(line);
    auto tokens = lexer.tokenize();
    Parser parser(tokens);
    auto ast = parser.parse();

    if (parser.has_error())
      continue;

    TailCallFixer::analyze_and_tag(ast);

    Compiler compiler;
    ObjFunction *func = compiler.compile(ast);
    if (func != nullptr) {
      vm.interpret(func);
    }
  }
}

void run_file(const char *path, bool check_only = false) {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::cerr << "error: could not open file '" << path << "'\n";
    exit(74);
  }

  std::stringstream buffer;
  buffer << file.rdbuf();
  std::string source = buffer.str();

  // Shebang skip logic: skip first line if it starts with #!
  if (source.size() >= 2 && source[0] == '#' && source[1] == '!') {
    size_t first_nl = source.find('\n');
    if (first_nl != std::string::npos) {
      source.erase(0, first_nl + 1);
    }
  }

  Lexer lexer(source);
  auto tokens = lexer.tokenize();
  Parser parser(tokens);
  auto ast = parser.parse();

  if (parser.has_error() || check_only) {
    if (parser.has_error())
      exit(65);
    return;
  }

  TailCallFixer::analyze_and_tag(ast);

  Compiler compiler;
  ObjFunction *func = compiler.compile(ast);

  VM vm;
  InterpretResult result = vm.interpret(func);

  if (result == InterpretResult::COMPILE_ERROR)
    exit(65);
  if (result == InterpretResult::RUNTIME_ERROR)
    exit(70);
}

int main(int argc, char *argv[]) {
  if (argc == 1) {
    run_repl();
  } else if (argc >= 2 && std::string(argv[1]) == "fmt") {
    if (argc < 3) {
      std::cout << "Usage: lumen fmt <file.lm>\n";
      return 1;
    }
    std::string cmd = "./lumen-fmt " + std::string(argv[2]);
    system(cmd.c_str());
    return 0;
  } else if (argc == 2) {
    std::string arg = argv[1];
    if (arg == "repl") {
      run_repl();
    } else if (arg == "-v" || arg == "--version") {
      std::cout << "Lumen language v3.0.0\n";
    } else if (arg == "-h" || arg == "--help") {
      std::cout << "Usage: lumen [options] [path]\n\n"
                << "Options:\n"
                << "  -v, --version  Show version\n"
                << "  -h, --help     Show this help\n"
                << "  -c, --check    Check syntax without executing\n"
                << "  -e <code>      Execute code directly\n"
                << "  repl           Start the interactive session\n";
    } else if (arg == "-c" || arg == "--check" && argc > 2) {
      // Perform check only
      run_file(argv[2], true);
    } else {
      run_file(argv[1]);
    }
  } else if (argc == 3 && std::string(argv[1]) == "-c") {
    run_file(argv[2], true);
  } else if (argc == 3 && std::string(argv[1]) == "-e") {
    Lexer lexer(argv[2]);
    auto tokens = lexer.tokenize();
    Parser parser(tokens);
    auto ast = parser.parse();

    if (!parser.has_error()) {
      TailCallFixer::analyze_and_tag(ast);
      Compiler compiler;
      ObjFunction *func = compiler.compile(ast);
      VM vm;
      vm.interpret(func);
    }
  } else {
    std::cerr << "Usage: lumen [options] [path]\n";
    exit(64);
  }
  return 0;
}
