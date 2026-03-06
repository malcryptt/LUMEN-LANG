#include "compiler.h"
#include <iostream>
#include <stdexcept>

namespace lumen {

ObjFunction* Compiler::compile(const std::vector<DeclPtr>& stmts) {
    auto* script_name = new ObjString("<script>");
    ObjFunction* script = new ObjFunction(script_name);
    CompilerState state(nullptr, script);
    current = &state;
    // Main script registers allocate sequentially
    current_reg = 0; 
    
    // Main frame uses reg 0 as internal closure placeholder
    next_reg(); 

    for (const auto& stmt : stmts) {
        compile_decl(stmt);
    }

    emit_return(0); // line 0
    return script; // Ownership transfers to VM
}

void Compiler::emit_byte(uint8_t byte, int line) {
    current->function->chunk.write(byte, line);
}

void Compiler::emit_bytes(uint8_t byte1, uint8_t byte2, int line) {
    emit_byte(byte1, line);
    emit_byte(byte2, line);
}

void Compiler::emit_return(int line) {
    emit_byte(OP_NIL, line);
    emit_byte(current_reg, line);
    emit_byte(OP_RETURN, line);
    emit_byte(current_reg, line);
}

uint8_t Compiler::make_constant(Value value) {
    int constant = current->function->chunk.add_constant(value);
    if (constant > UINT8_MAX) {
        std::cerr << "Too many constants in one chunk.\n";
        return 0;
    }
    return (uint8_t)constant;
}

void Compiler::emit_constant(Value value, int line) {
    emit_bytes(OP_CONSTANT, make_constant(value), line);
}

int Compiler::emit_jump(uint8_t instruction, int line) {
    emit_byte(instruction, line);
    emit_byte(0xff, line); // Placeholder jump
    emit_byte(0xff, line);
    return current->function->chunk.code.size() - 2;
}

void Compiler::patch_jump(int offset) {
    int jump = current->function->chunk.code.size() - offset - 2;
    if (jump > UINT16_MAX) {
        std::cerr << "Too much code to jump over.\n";
    }
    current->function->chunk.code[offset] = (jump >> 8) & 0xff;
    current->function->chunk.code[offset + 1] = jump & 0xff;
}

int Compiler::next_reg() {
    if (current_reg >= 255) throw std::runtime_error("Exceeded 256 registers.");
    return current_reg++;
}

void Compiler::free_reg() {
    current_reg--;
}

void Compiler::begin_scope() {
    current->scope_depth++;
}

void Compiler::end_scope() {
    current->scope_depth--;
    while (!current->locals.empty() && current->locals.back().depth > current->scope_depth) {
        // Here we ideally OP_POP from our simulated register stack, or close upvalues
        current->locals.pop_back();
        free_reg();
    }
}

void Compiler::declare_variable(const Token& name) {
    if (current->scope_depth == 0) return;
    
    // Simplified variable tracking
    current->locals.push_back({name, -1, false});
}

void Compiler::mark_initialized() {
    if (current->scope_depth == 0) return;
    current->locals.back().depth = current->scope_depth;
}

uint8_t Compiler::parse_variable(const Token& name) {
    declare_variable(name);
    if (current->scope_depth > 0) return 0; // Local
    
    // Global
    return make_constant(ObjValue(new ObjString(std::string(name.lexeme))));
}

void Compiler::define_variable(uint8_t global, int line) {
    if (current->scope_depth > 0) {
        mark_initialized();
        return;
    }
    emit_bytes(OP_DEFINE_GLOBAL, global, line);
    emit_byte(current_reg - 1, line); // The value is right at the top of our simple allocation
}

void Compiler::resolve_local(CompilerState* compiler, const Token& name, int& index) {
    for (int i = compiler->locals.size() - 1; i >= 0; i--) {
        if (compiler->locals[i].name.lexeme == name.lexeme) {
             index = i + 1; // + 1 because reg 0 is closure
             return;
        }
    }
    index = -1;
}

void Compiler::compile_decl(const DeclPtr& decl) {
    if (std::holds_alternative<LetDecl>(decl->as)) compile_let_decl(std::get<LetDecl>(decl->as));
    else if (std::holds_alternative<FnDecl>(decl->as)) compile_fn_decl(std::get<FnDecl>(decl->as));
    else if (std::holds_alternative<StmtPtr>(decl->as)) compile_stmt(std::get<StmtPtr>(decl->as));
}

void Compiler::compile_stmt(const StmtPtr& stmt) {
    if (std::holds_alternative<ExprStmt>(stmt->as)) {
        compile_expr(std::get<ExprStmt>(stmt->as).expr);
        // pop the value since it's an expression statement
        emit_byte(OP_POP, 0);
        free_reg();
    } else if (std::holds_alternative<IfStmt>(stmt->as)) {
        compile_if_stmt(std::get<IfStmt>(stmt->as));
    } else if (std::holds_alternative<BlockStmt>(stmt->as)) {
        begin_scope();
        compile_block_stmt(std::get<BlockStmt>(stmt->as));
        end_scope();
    } else if (std::holds_alternative<WhileStmt>(stmt->as)) {
        compile_while_stmt(std::get<WhileStmt>(stmt->as));
    } else if (std::holds_alternative<PrintStmt>(stmt->as)) {
        compile_print_stmt(std::get<PrintStmt>(stmt->as));
    } else if (std::holds_alternative<ReturnStmt>(stmt->as)) {
        compile_return_stmt(std::get<ReturnStmt>(stmt->as));
    }
}

void Compiler::compile_expr(const ExprPtr& expr) {
    if (std::holds_alternative<LiteralExpr>(expr->as)) compile_literal(std::get<LiteralExpr>(expr->as));
    else if (std::holds_alternative<BinaryExpr>(expr->as)) compile_binary(std::get<BinaryExpr>(expr->as));
    else if (std::holds_alternative<LogicalExpr>(expr->as)) compile_logical(std::get<LogicalExpr>(expr->as));
    else if (std::holds_alternative<VariableExpr>(expr->as)) compile_variable(std::get<VariableExpr>(expr->as));
    else if (std::holds_alternative<CallExpr>(expr->as)) compile_call(std::get<CallExpr>(expr->as));
    else if (std::holds_alternative<SetExpr>(expr->as)) compile_set(std::get<SetExpr>(expr->as));
}

void Compiler::compile_let_decl(const LetDecl& decl) {
    uint8_t global = parse_variable(decl.name);
    
    if (decl.initializer) {
        compile_expr(decl.initializer);
    } else {
        int reg = next_reg();
        emit_byte(OP_NIL, decl.name.loc.line);
        emit_byte(reg, decl.name.loc.line);
    }
    
    define_variable(global, decl.name.loc.line);
}

void Compiler::compile_fn_decl(const FnDecl& decl) {
    uint8_t global_name = parse_variable(decl.name);
    mark_initialized();
    
    ObjFunction* func = new ObjFunction(new ObjString(std::string(decl.name.lexeme)));
    func->arity = decl.params.size();
    
    CompilerState state(current, func);
    CompilerState* enclosing = current;
    current = &state;
    int enclosing_reg = current_reg;
    current_reg = 0;
    
    next_reg(); // reg 0
    begin_scope();
    
    for (const auto& param : decl.params) {
        declare_variable(param);
        mark_initialized();
        next_reg(); // Parameters naturally bind into sequential incoming registers
    }
    
    compile_block_stmt(*decl.body);
    emit_return(decl.name.loc.line);
    
    current = enclosing;
    current_reg = enclosing_reg;
    
    int dst = next_reg();
    emit_bytes(OP_CLOSURE, dst, decl.name.loc.line);
    emit_byte(make_constant(ObjValue(func)), decl.name.loc.line);
    
    define_variable(global_name, decl.name.loc.line);
}

void Compiler::compile_block_stmt(const BlockStmt& stmt) {
    for (const auto& decl : stmt.declarations) {
        compile_decl(decl);
    }
}

void Compiler::compile_if_stmt(const IfStmt& stmt) {
    compile_expr(stmt.condition);
    int cond_reg = current_reg - 1;
    
    int then_jump = emit_jump(OP_JUMP_IF_FALSE, 0);
    emit_byte(cond_reg, 0);
    free_reg(); // Free condition
    
    begin_scope();
    compile_block_stmt(*stmt.then_branch);
    end_scope();
    
    int else_jump = emit_jump(OP_JUMP, 0);
    patch_jump(then_jump);
    
    if (stmt.else_branch) {
        compile_stmt(stmt.else_branch);
    }
    
    patch_jump(else_jump);
}

void Compiler::compile_while_stmt(const WhileStmt& stmt) {
    int loop_start = current->function->chunk.code.size();
    
    compile_expr(stmt.condition);
    int cond_reg = current_reg - 1;
    
    int exit_jump = emit_jump(OP_JUMP_IF_FALSE, 0);
    emit_byte(cond_reg, 0);
    free_reg();
    
    begin_scope();
    compile_block_stmt(*stmt.body);
    end_scope();
    
    int jump = current->function->chunk.code.size() - loop_start + 3;
    emit_byte(OP_LOOP, 0);
    emit_byte((jump >> 8) & 0xff, 0);
    emit_byte(jump & 0xff, 0);
    
    patch_jump(exit_jump);
}

void Compiler::compile_print_stmt(const PrintStmt& stmt) {
    compile_expr(stmt.value);
    emit_byte(OP_PRINT, 0);
    emit_byte(current_reg - 1, 0);
    free_reg();
}

void Compiler::compile_return_stmt(const ReturnStmt& stmt) {
    if (stmt.value) {
        compile_expr(stmt.value);
        int val_reg = current_reg - 1;
        emit_byte(OP_RETURN, stmt.keyword.loc.line);
        emit_byte(val_reg, stmt.keyword.loc.line);
        free_reg();
    } else {
        emit_return(stmt.keyword.loc.line);
    }
}

void Compiler::compile_literal(const LiteralExpr& expr) {
    int reg = next_reg();
    int line = expr.token.loc.line;
    if (expr.token.type == TokenType::NUMBER) {
        double val = std::stod(std::string(expr.token.lexeme));
        emit_constant(NumberValue(val), line);
        emit_byte(reg, line);
    } else if (expr.token.type == TokenType::STRING) {
        std::string s(expr.token.lexeme.substr(1, expr.token.lexeme.length() - 2)); // Strip quotes
        emit_constant(ObjValue(new ObjString(s)), line);
        emit_byte(reg, line);
    } else if (expr.token.type == TokenType::TRUE) {
        emit_byte(OP_TRUE, line);
        emit_byte(reg, line);
    } else if (expr.token.type == TokenType::FALSE) {
        emit_byte(OP_FALSE, line);
        emit_byte(reg, line);
    } else if (expr.token.type == TokenType::NIL) {
        emit_byte(OP_NIL, line);
        emit_byte(reg, line);
    }
}

void Compiler::compile_variable(const VariableExpr& expr) {
    int line = expr.name.loc.line;
    int reg = next_reg();
    int local_index = -1;
    resolve_local(current, expr.name, local_index);
    if (local_index != -1) {
        emit_bytes(OP_LOAD_LOCAL, reg, line);
        emit_byte((uint8_t)local_index, line);
    } else {
        uint8_t global = make_constant(ObjValue(new ObjString(std::string(expr.name.lexeme))));
        emit_bytes(OP_LOAD_GLOBAL, global, line);
        emit_byte(reg, line);
    }
}

void Compiler::compile_set(const SetExpr& expr) {
    // If expr.object is null, local/global standard var. Otherwise property.
    compile_expr(expr.value);
    int line = expr.name.loc.line;
    int val_reg = current_reg - 1;

    int local_index = -1;
    resolve_local(current, expr.name, local_index);
    if (local_index != -1) {
        emit_bytes(OP_STORE_LOCAL, (uint8_t)local_index, line);
        emit_byte((uint8_t)val_reg, line);
    } else {
        uint8_t global = make_constant(ObjValue(new ObjString(std::string(expr.name.lexeme))));
        emit_bytes(OP_STORE_GLOBAL, global, line);
        emit_byte((uint8_t)val_reg, line);
    }
}

void Compiler::compile_binary(const BinaryExpr& expr) {
    compile_expr(expr.left);
    compile_expr(expr.right);
    
    int rhs = current_reg - 1;
    int lhs = current_reg - 2;
    int line = expr.op.loc.line;
    
    uint8_t op = OP_ADD;
    switch (expr.op.type) {
        case TokenType::PLUS: op = OP_ADD; break;
        case TokenType::MINUS: op = OP_SUBTRACT; break;
        case TokenType::STAR: op = OP_MULTIPLY; break;
        case TokenType::SLASH: op = OP_DIVIDE; break;
        case TokenType::EQUAL_EQUAL: op = OP_EQUAL; break;
        case TokenType::GREATER: op = OP_GREATER; break;
        case TokenType::LESS: op = OP_LESS; break;
        default: break; // Handling rest like >= via NOT less
    }
    
    emit_byte(op, line);
    emit_byte(lhs, line); // store back into lhs
    emit_byte(lhs, line);
    emit_byte(rhs, line);
    
    free_reg(); // Free RHS, LHS now holds result
}

void Compiler::compile_logical(const LogicalExpr& expr) {
    compile_expr(expr.left);
    int lhs_reg = current_reg - 1;
    int line = expr.op.loc.line;
    
    if (expr.op.type == TokenType::OR_OR) {
        int else_jump = emit_jump(OP_JUMP_IF_FALSE, line);
        emit_byte(lhs_reg, line);
        int end_jump = emit_jump(OP_JUMP, line);
        
        patch_jump(else_jump);
        free_reg(); // pop lhs
        
        compile_expr(expr.right); // Leaves val in an allocated reg
        // Move it back into lhs_reg position
        int rhs_reg = current_reg - 1;
        emit_bytes(OP_LOAD_LOCAL, lhs_reg, line);
        emit_byte(rhs_reg, line);
        free_reg();
        
        patch_jump(end_jump);
    } else { // AND
        int end_jump = emit_jump(OP_JUMP_IF_FALSE, line);
        emit_byte(lhs_reg, line);
        
        free_reg(); // pop lhs
        compile_expr(expr.right);
        
        int rhs_reg = current_reg - 1;
        emit_bytes(OP_LOAD_LOCAL, lhs_reg, line);
        emit_byte(rhs_reg, line);
        free_reg();
        
        patch_jump(end_jump);
    }
    // We synthetically re-increment to say lhs_reg holds outcome
    current_reg++;
}

void Compiler::compile_call(const CallExpr& expr) {
    compile_expr(expr.callee);
    int callee_reg = current_reg - 1;
    for (const auto& arg : expr.args) {
        compile_expr(arg);
    }
    
    int line = expr.paren.loc.line;
    emit_byte(OP_CALL, line);
    emit_byte(callee_reg, line);
    emit_byte(expr.args.size(), line);
    emit_byte(callee_reg, line); // Override callee with ret
    
    for (size_t i = 0; i < expr.args.size(); i++) free_reg(); // Free arg regs
}

} // namespace lumen
