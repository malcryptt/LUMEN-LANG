#pragma once

#include "../parser/ast.h"
#include <vector>
#include <map>
#include <string>

namespace lumen {

class Resolver {
public:
    void resolve(const std::vector<DeclPtr>& statements);
    void resolve(const DeclPtr& decl);
    void resolve(const StmtPtr& stmt);
    void resolve(const ExprPtr& expr);

    bool has_error() const { return had_error; }

private:
    bool had_error = false;
    std::vector<std::map<std::string, bool>> scopes;

    void begin_scope();
    void end_scope();
    void declare(const Token& name);
    void define(const Token& name);
    void resolve_local(const ExprPtr& expr, const Token& name);
    
    void error(const Token& token, const std::string& message);

    // Declaration visitors
    void resolve_let_decl(const LetDecl& decl);
    void resolve_fn_decl(const FnDecl& decl);
    void resolve_class_decl(const ClassDecl& decl);

    // Statement visitors
    void resolve_block_stmt(const BlockStmt& stmt);
    void resolve_expr_stmt(const ExprStmt& stmt);
    void resolve_if_stmt(const IfStmt& stmt);
    void resolve_while_stmt(const WhileStmt& stmt);
    void resolve_for_stmt(const ForStmt& stmt);
    void resolve_return_stmt(const ReturnStmt& stmt);

    // Expression visitors
    void resolve_variable_expr(const VariableExpr& expr);
    void resolve_assignment_expr(const SetExpr& expr); // Also acts as set
    void resolve_binary_expr(const BinaryExpr& expr);
    void resolve_call_expr(const CallExpr& expr);
    void resolve_get_expr(const GetExpr& expr);
    void resolve_unary_expr(const UnaryExpr& expr);
    void resolve_logical_expr(const LogicalExpr& expr);
    void resolve_list_expr(const ListExpr& expr);
    void resolve_map_expr(const MapExpr& expr);
};

} // namespace lumen
