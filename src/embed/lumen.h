#pragma once

#include "../compiler/compiler.h"
#include "../vm/vm.h"
#include "../lexer/lexer.h"
#include "../parser/parser.h"
#include <vector>
#include <string>

namespace lumen {

class LumenState {
public:
    VM vm;

    InterpretResult exec_string(const std::string& source) {
        Lexer lexer(source);
        auto tokens = lexer.tokenize();
        Parser parser(tokens);
        auto ast = parser.parse();
        
        if (parser.has_error()) return InterpretResult::COMPILE_ERROR;
        
        Compiler compiler;
        ObjFunction* func = compiler.compile(ast);
        if (func == nullptr) return InterpretResult::COMPILE_ERROR;
        
        return vm.interpret(func);
    }

    InterpretResult exec_file(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) return InterpretResult::COMPILE_ERROR;
        
        std::stringstream buffer;
        buffer << file.rdbuf();
        return exec_string(buffer.str());
    }

    // Call into Lumen explicitly
    Value call(const std::string& fn_name, std::vector<Value> args) {
        // Find global by name
        auto it = vm.globals.find(fn_name);
        if (it == vm.globals.end()) return NilValue();
        
        // This MVP API relies on pushing arguments explicitly which requires deeper VM stack access. 
        // For now, this is a skeleton matching the spec outline.
        return NilValue(); 
    }

    // Register native extensions
    void register_fn(const std::string& name, Value (*native_fn)(int arg_count, Value* args)) {
        vm.register_fn(name, native_fn);
    }
};

} // namespace lumen
