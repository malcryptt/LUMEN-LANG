#pragma once

#include "../parser/ast.h"
#include "bytecode.h"
#include "../vm/call_frame.h"
#include "../lexer/token.h"
#include <vector>
#include <map>
#include <string>

namespace lumen {

class Compiler {
public:
    ObjFunction* compile(const std::vector<DeclPtr>& stmts);

private:
    ObjFunction* current_function;
    
    struct Local {
        Token name;
        int depth;
        bool is_captured;
    };
    
    struct CompilerState {
        CompilerState* enclosing;
        ObjFunction* function;
        std::vector<Local> locals;
        int scope_depth;

        CompilerState(CompilerState* enc, ObjFunction* func) 
            : enclosing(enc), function(func), scope_depth(0) {}
    };

    CompilerState* current;

    void emit_byte(uint8_t byte, int line);
    void emit_bytes(uint8_t byte1, uint8_t byte2, int line);
    void emit_return(int line);
    uint8_t make_constant(Value value);
    void emit_constant(Value value, int line);
    int emit_jump(uint8_t instruction, int line);
    void patch_jump(int offset);

    void compile_decl(const DeclPtr& decl);
    void compile_stmt(const StmtPtr& stmt);
    void compile_expr(const ExprPtr& expr);
    
    // Helpers
    void begin_scope();
    void end_scope();
    void declare_variable(const Token& name);
    void mark_initialized();
    void resolve_local(CompilerState* compiler, const Token& name, int& index);
    uint8_t parse_variable(const Token& name);
    void define_variable(uint8_t global, int line);
    
    // Visitor methods for Nodes
    void compile_let_decl(const LetDecl& decl);
    void compile_fn_decl(const FnDecl& decl);
    
    void compile_block_stmt(const BlockStmt& stmt);
    void compile_if_stmt(const IfStmt& stmt);
    void compile_print_stmt(const PrintStmt& stmt);
    void compile_return_stmt(const ReturnStmt& stmt);
    void compile_while_stmt(const WhileStmt& stmt);

    void compile_literal(const LiteralExpr& expr);
    void compile_binary(const BinaryExpr& expr);
    void compile_logical(const LogicalExpr& expr);
    void compile_call(const CallExpr& expr);
    void compile_variable(const VariableExpr& expr);
    void compile_set(const SetExpr& expr);
    
    // Virtual register alloc
    int current_reg;
    int next_reg();
    void free_reg(); // very simple stack-based register simulation for expression temp results
};

} // namespace lumen
