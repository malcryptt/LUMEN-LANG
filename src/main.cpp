#include "lexer/lexer.h"
#include "parser/parser.h"
#include "compiler/compiler.h"
#include "vm/vm.h"
#include <iostream>
#include <fstream>
#include <sstream>

using namespace lumen;

void run_repl() {
    std::cout << "Lumen 0.1.0 — type 'exit' to quit\n";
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
        
        if (parser.has_error()) continue;
        
        Compiler compiler;
        ObjFunction* func = compiler.compile(ast);
        if (func != nullptr) {
            vm.interpret(func);
        }
    }
}

void run_file(const char* path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Could not open file '" << path << "'.\n";
        exit(74);
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    
    Lexer lexer(buffer.str());
    auto tokens = lexer.tokenize();
    Parser parser(tokens);
    auto ast = parser.parse();
    
    if (parser.has_error()) exit(65);
    
    Compiler compiler;
    ObjFunction* func = compiler.compile(ast);
    
    VM vm;
    InterpretResult result = vm.interpret(func);
    
    if (result == InterpretResult::COMPILE_ERROR) exit(65);
    if (result == InterpretResult::RUNTIME_ERROR) exit(70);
}

int main(int argc, char* argv[]) {
    if (argc == 1) {
        run_repl();
    } else if (argc == 2) {
        if (std::string(argv[1]) == "repl") {
            run_repl();
        } else {
            run_file(argv[1]);
        }
    } else if (argc == 3 && std::string(argv[1]) == "-e") {
        Lexer lexer(argv[2]);
        auto tokens = lexer.tokenize();
        Parser parser(tokens);
        auto ast = parser.parse();
        
        if (!parser.has_error()) {
            Compiler compiler;
            ObjFunction* func = compiler.compile(ast);
            VM vm;
            vm.interpret(func);
        }
    } else {
        std::cerr << "Usage: lumen [path]\n       lumen -e <code>\n       lumen repl\n";
        exit(64);
    }
    return 0;
}
