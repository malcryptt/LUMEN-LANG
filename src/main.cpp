#include "compiler/compiler.h"
#include "compiler/disassembler.h"
#include "lang/tail_call.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "vm/vm.h"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace lumen;

std::string read_file(const char *path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::cerr << "error: could not open file '" << path << "'\n";
    exit(74);
  }
  std::stringstream buffer;
  buffer << file.rdbuf();
  return buffer.str();
}

void run_repl() {
  std::cout << "Lumen 3.0.0-beta -- type 'exit' or Ctrl+D to quit\n"
            << "  Platform: https://lumen-platform-beta.vercel.app\n";
  VM vm;
  std::string line;
  while (true) {
    std::cout << ">>> ";
    if (!std::getline(std::cin, line) || line == "exit") {
      break;
    }

    vm.interpret(line);
  }
}

void run_file(const char *path, bool check_only = false) {
  std::string source = read_file(path);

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

  std::cout << "DEBUG: OP_IMPORT_FROM value = " << (int)OP_IMPORT_FROM << "\n";
  Compiler compiler;
  ObjFunction *func = compiler.compile(ast);

  Disassembler::disassemble_chunk(func->chunk, "Main Script");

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
  } else if (argc >= 2 && std::string(argv[1]) == "run") {
    // lumen run <file.lm>  -- canonical way to execute a Lumen source file
    if (argc < 3) {
      std::cerr << "Usage: lumen run <file.lm>\n";
      return 1;
    }
    run_file(argv[2]);
    return 0;
  } else if (argc >= 2 && std::string(argv[1]) == "fmt") {
    if (argc < 3) {
      std::cout << "Usage: lumen fmt <file.lm>\n";
      return 1;
    }
    std::string cmd = "./lumen-fmt " + std::string(argv[2]);
    system(cmd.c_str());
    return 0;
  } else if (argc >= 2 && std::string(argv[1]) == "build") {
    if (argc < 3) {
      std::cout << "Usage: lumen build <file.lm>\n";
      return 1;
    }
    std::string source = read_file(argv[2]);
    AOTCompiler::build_binary(source, "app.out");
    return 0;
  } else if (argc >= 2 && std::string(argv[1]) == "install") {
    if (argc < 3) {
      std::cout << "Usage: lumen install <package>\n";
      return 1;
    }
    std::string cmd = "./lumen-install " + std::string(argv[2]);
    system(cmd.c_str());
    return 0;
  } else if (argc >= 2 && std::string(argv[1]) == "docs") {
    if (argc < 3) {
      std::cout << "Usage: lumen docs <file.lm>\n";
      return 1;
    }
    std::string cmd = "./lumen-docs " + std::string(argv[2]);
    system(cmd.c_str());
    return 0;
  } else if (argc == 2) {
    std::string arg = argv[1];
    if (arg == "repl") {
      run_repl();
    } else if (arg == "-v" || arg == "--version") {
      std::cout << "Lumen language v3.0.0-beta\n"
                << "Platform: https://lumen-platform-beta.vercel.app\n";
    } else if (arg == "-h" || arg == "--help") {
      std::cout << "Usage: lumen [command] [options] [path]\n\n"
                << "Commands:\n"
                << "  run <file.lm>  Execute a Lumen source file\n"
                << "  repl           Start the interactive REPL\n"
                << "  build <file>   AOT-compile to native binary\n"
                << "  fmt <file>     Format a source file\n"
                << "  docs <file>    Generate documentation\n"
                << "  install <pkg>  Install a Lumen package\n\n"
                << "Options:\n"
                << "  -v, --version  Show version\n"
                << "  -h, --help     Show this help\n"
                << "  -c <file>      Check syntax without executing\n"
                << "  -e <code>      Execute a snippet directly\n";
    } else if (arg == "-c" || arg == "--check") {
      // -c with no file argument: show usage
      std::cerr << "Usage: lumen -c <file.lm>\n";
      return 1;
    } else {
      run_file(argv[1]);
    }
  } else if (argc == 3 && std::string(argv[1]) == "-c") {
    run_file(argv[2], true);
  } else if (argc == 3 && std::string(argv[1]) == "-e") {
    VM vm;
    vm.interpret(std::string(argv[2]));
  } else {
    std::cerr << "Usage: lumen [options] [path]\n";
    exit(64);
  }
  return 0;
}
