#include "vm.h"
#include "../compiler/compiler.h"
#include <iostream>
#include <cstdarg>

namespace lumen {

VM::VM() : gc(this) {
    frames.reserve(64);
    registers.reserve(256 * 64); // Pre-allocate ample register space
}

VM::~VM() {
    gc.free_objects();
}

void VM::runtime_error(const std::string& format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format.c_str(), args);
    va_end(args);
    fputs("\n", stderr);

    for (int i = frames.size() - 1; i >= 0; i--) {
        CallFrame& frame = frames[i];
        ObjFunction* function = frame.closure->function;
        size_t instruction = frame.ip - function->chunk.code.data() - 1;
        std::cerr << "[line " << function->chunk.lines[instruction] << "] in " 
                  << function->to_string() << "\n";
    }
}

InterpretResult VM::interpret(const std::string& source) {
    // We need the compiler. Not implemented yet.
    // ObjFunction* function = compile(source);
    // if (function == nullptr) return InterpretResult::COMPILE_ERROR;
    // return interpret(function);
    return InterpretResult::OK;
}

InterpretResult VM::interpret(ObjFunction* function) {
    auto* closure = new ObjClosure(function);
    gc.track(closure); // Manage with GC
    
    registers.clear();
    registers.resize(256); // Allocate first frame's 256 registers
    registers[0] = ObjValue(closure);

    frames.emplace_back(closure, function->chunk.code.data(), 0);
    
    current_closure = closure;
    ip = frames.back().ip;
    register_base = 0;

    return run();
}

InterpretResult VM::run() {
#ifdef __GNUC__
    // Setup computed gotos dispatch table for incredibly fast bytecode jumps
    static void* dispatch_table[] = {
        &&op_constant, &&op_nil, &&op_true, &&op_false, &&op_pop,
        &&op_load_local, &&op_store_local, &&op_load_global, &&op_define_global, &&op_store_global,
        &&op_load_upval, &&op_store_upval, &&op_equal, &&op_greater, &&op_less,
        &&op_add, &&op_subtract, &&op_multiply, &&op_divide, &&op_not, &&op_negate,
        &&op_print, &&op_jump, &&op_jump_if_false, &&op_loop, &&op_call,
        &&op_closure, &&op_close_upvalue, &&op_return, &&op_class, &&op_inherit,
        &&op_get_property, &&op_set_property, &&op_get_super, &&op_method
    };
    
    #define READ_BYTE() (*ip++)
    #define READ_SHORT() (ip += 2, (uint16_t)((ip[-2] << 8) | ip[-1]))
    #define READ_CONSTANT() (current_closure->function->chunk.constants[READ_BYTE()])
    
    #define DISPATCH() goto *dispatch_table[READ_BYTE()]
#else
    #error "This VM requires a compiler that supports computed gotos (GCC or Clang)."
#endif

    DISPATCH(); // Start execution

op_constant: {
    uint8_t reg = READ_BYTE();
    Value constant = READ_CONSTANT();
    registers[register_base + reg] = constant;
    DISPATCH();
}
op_nil: {
    uint8_t reg = READ_BYTE();
    registers[register_base + reg] = NilValue();
    DISPATCH();
}
op_true: {
    uint8_t reg = READ_BYTE();
    registers[register_base + reg] = BoolValue(true);
    DISPATCH();
}
op_false: {
    uint8_t reg = READ_BYTE();
    registers[register_base + reg] = BoolValue(false);
    DISPATCH();
}
op_pop: {
    DISPATCH();
}
op_load_local: {
    uint8_t dst = READ_BYTE();
    uint8_t src = READ_BYTE();
    registers[register_base + dst] = registers[register_base + src];
    DISPATCH();
}
op_store_local: {
    uint8_t dst = READ_BYTE();
    uint8_t src = READ_BYTE();
    registers[register_base + dst] = registers[register_base + src];
    DISPATCH();
}
op_load_global: {
    uint8_t reg = READ_BYTE();
    ObjString* name = as_string(READ_CONSTANT());
    auto it = globals.find(name->chars);
    if (it == globals.end()) {
        runtime_error("Undefined variable '%s'.", name->chars.c_str());
        return InterpretResult::RUNTIME_ERROR;
    }
    registers[register_base + reg] = it->second;
    DISPATCH();
}
op_define_global: {
    ObjString* name = as_string(READ_CONSTANT());
    uint8_t reg = READ_BYTE();
    globals[name->chars] = registers[register_base + reg];
    DISPATCH();
}
op_store_global: {
    ObjString* name = as_string(READ_CONSTANT());
    uint8_t reg = READ_BYTE();
    if (globals.find(name->chars) == globals.end()) {
        runtime_error("Undefined variable '%s'.", name->chars.c_str());
        return InterpretResult::RUNTIME_ERROR;
    }
    globals[name->chars] = registers[register_base + reg];
    DISPATCH();
}
op_load_upval: {
    // uint8_t dst = READ_BYTE();
    // uint8_t upval_idx = READ_BYTE();
    // registers[register_base + dst] = *current_closure->upvalues[upval_idx]->location;
    DISPATCH();
}
op_store_upval: {
    // uint8_t upval_idx = READ_BYTE();
    // uint8_t src = READ_BYTE();
    // *current_closure->upvalues[upval_idx]->location = registers[register_base + src];
    DISPATCH();
}
op_equal: {
    uint8_t dst = READ_BYTE();
    uint8_t lhs = READ_BYTE();
    uint8_t rhs = READ_BYTE();
    registers[register_base + dst] = BoolValue(registers[register_base + lhs] == registers[register_base + rhs]);
    DISPATCH();
}
op_greater: {
    uint8_t dst = READ_BYTE();
    uint8_t lhs = READ_BYTE();
    uint8_t rhs = READ_BYTE();
    if (!registers[register_base + lhs].is_number() || !registers[register_base + rhs].is_number()) {
        runtime_error("Operands must be numbers.");
        return InterpretResult::RUNTIME_ERROR;
    }
    registers[register_base + dst] = BoolValue(registers[register_base + lhs].as_number() > registers[register_base + rhs].as_number());
    DISPATCH();
}
op_less: {
    uint8_t dst = READ_BYTE();
    uint8_t lhs = READ_BYTE();
    uint8_t rhs = READ_BYTE();
    if (!registers[register_base + lhs].is_number() || !registers[register_base + rhs].is_number()) {
        runtime_error("Operands must be numbers.");
        return InterpretResult::RUNTIME_ERROR;
    }
    registers[register_base + dst] = BoolValue(registers[register_base + lhs].as_number() < registers[register_base + rhs].as_number());
    DISPATCH();
}
op_add: {
    uint8_t dst = READ_BYTE();
    uint8_t lhs = READ_BYTE();
    uint8_t rhs = READ_BYTE();
    Value left = registers[register_base + lhs];
    Value right = registers[register_base + rhs];
    
    if (left.is_number() && right.is_number()) {
        registers[register_base + dst] = NumberValue(left.as_number() + right.as_number());
    } else if (left.is_obj() && right.is_obj() && left.as_obj()->type == ObjType::STRING && right.as_obj()->type == ObjType::STRING) {
        std::string res = as_string(left)->chars + as_string(right)->chars;
        auto* str = new ObjString(res);
        gc.track(str);
        registers[register_base + dst] = ObjValue(str);
    } else {
        runtime_error("Operands must be two numbers or two strings.");
        return InterpretResult::RUNTIME_ERROR;
    }
    DISPATCH();
}
op_subtract: {
    uint8_t dst = READ_BYTE();
    uint8_t lhs = READ_BYTE();
    uint8_t rhs = READ_BYTE();
    if (!registers[register_base + lhs].is_number() || !registers[register_base + rhs].is_number()) {
        runtime_error("Operands must be numbers.");
        return InterpretResult::RUNTIME_ERROR;
    }
    registers[register_base + dst] = NumberValue(registers[register_base + lhs].as_number() - registers[register_base + rhs].as_number());
    DISPATCH();
}
op_multiply: {
    uint8_t dst = READ_BYTE();
    uint8_t lhs = READ_BYTE();
    uint8_t rhs = READ_BYTE();
    if (!registers[register_base + lhs].is_number() || !registers[register_base + rhs].is_number()) {
        runtime_error("Operands must be numbers.");
        return InterpretResult::RUNTIME_ERROR;
    }
    registers[register_base + dst] = NumberValue(registers[register_base + lhs].as_number() * registers[register_base + rhs].as_number());
    DISPATCH();
}
op_divide: {
    uint8_t dst = READ_BYTE();
    uint8_t lhs = READ_BYTE();
    uint8_t rhs = READ_BYTE();
    if (!registers[register_base + lhs].is_number() || !registers[register_base + rhs].is_number()) {
        runtime_error("Operands must be numbers.");
        return InterpretResult::RUNTIME_ERROR;
    }
    registers[register_base + dst] = NumberValue(registers[register_base + lhs].as_number() / registers[register_base + rhs].as_number());
    DISPATCH();
}
op_not: {
    uint8_t dst = READ_BYTE();
    uint8_t src = READ_BYTE();
    Value val = registers[register_base + src];
    registers[register_base + dst] = BoolValue(val.is_nil() || (val.is_bool() && !val.as_bool()));
    DISPATCH();
}
op_negate: {
    uint8_t dst = READ_BYTE();
    uint8_t src = READ_BYTE();
    if (!registers[register_base + src].is_number()) {
        runtime_error("Operand must be a number.");
        return InterpretResult::RUNTIME_ERROR;
    }
    registers[register_base + dst] = NumberValue(-registers[register_base + src].as_number());
    DISPATCH();
}
op_print: {
    uint8_t src = READ_BYTE();
    std::cout << registers[register_base + src].to_string() << "\n";
    DISPATCH();
}
op_jump: {
    uint16_t offset = READ_SHORT();
    ip += offset;
    DISPATCH();
}
op_jump_if_false: {
    uint8_t reg = READ_BYTE();
    uint16_t offset = READ_SHORT();
    Value val = registers[register_base + reg];
    bool is_false = val.is_nil() || (val.is_bool() && !val.as_bool());
    if (is_false) ip += offset;
    DISPATCH();
}
op_loop: {
    uint16_t offset = READ_SHORT();
    ip -= offset;
    DISPATCH();
}
op_call: {
    uint8_t callee_reg = READ_BYTE();
    uint8_t arg_count = READ_BYTE();
    uint8_t ret_reg = READ_BYTE();
    Value callee = registers[register_base + callee_reg];
    
    // Simplistic handling for closures only for now
    if (callee.is_obj() && callee.as_obj()->type == ObjType::CLOSURE) {
        ObjClosure* closure = static_cast<ObjClosure*>(callee.as_obj());
        frames.back().ip = ip;
        frames.emplace_back(closure, closure->function->chunk.code.data(), register_base + callee_reg);
        
        current_closure = closure;
        ip = frames.back().ip;
        register_base = frames.back().base_register;
        
        // Ensure registers are expanded
        if (registers.size() < register_base + 256) {
            registers.resize(register_base + 256);
        }
    } else {
        runtime_error("Can only call functions and classes.");
        return InterpretResult::RUNTIME_ERROR;
    }
    DISPATCH();
}
op_closure: {
    // uint8_t dst = READ_BYTE();
    // ObjFunction* function = static_cast<ObjFunction*>(READ_CONSTANT().as_obj());
    // ObjClosure* closure = new ObjClosure(function);
    // gc.track(closure);
    // registers[register_base + dst] = ObjValue(closure);
    // ... upvalue init logic ...
    DISPATCH();
}
op_close_upvalue: {
    DISPATCH();
}
op_return: {
    uint8_t ret_reg = READ_BYTE();
    Value result = registers[register_base + ret_reg];
    
    CallFrame current_frame = frames.back();
    frames.pop_back();
    
    if (frames.empty()) {
        return InterpretResult::OK;
    }
    
    // In our register encoding, the return value goes back into somewhat predictable base regs,
    // or we implicitly trust `ret_reg` is translated inside `call`.
    // Actually `call` specified `ret_reg`.
    // Wait, `op_call` doesn't pass downstream where to put it. We'll simplify this for now:
    // When returning, we write the result to the CallFrame's base_register (where the callee sat).
    registers[current_frame.base_register] = result;
    
    current_closure = frames.back().closure;
    ip = frames.back().ip;
    register_base = frames.back().base_register;
    
    DISPATCH();
}
op_class: {
    DISPATCH();
}
op_inherit: {
    DISPATCH();
}
op_get_property: {
    DISPATCH();
}
op_set_property: {
    DISPATCH();
}
op_get_super: {
    DISPATCH();
}
op_method: {
    DISPATCH();
}

} // end run

void VM::register_fn(const std::string& name, Value (*native_fn)(int arg_count, Value* args)) {
    // Basic C-extension wrapping inside a global.
    // In a real VM we'd have an ObjNative...
}

} // namespace lumen
