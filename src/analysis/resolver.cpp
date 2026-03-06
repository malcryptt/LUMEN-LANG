#include "resolver.h"
#include <iostream>

namespace lumen {

void Resolver::error(const Token& token, const std::string& message) {
    had_error = true;
    std::cerr << "error: " << message << "\n";
    std::cerr << "  --> line:" << token.loc.line << ":" << token.loc.column << "\n";
}

void Resolver::begin_scope() {
    scopes.push_back({});
}

void Resolver::end_scope() {
    scopes.pop_back();
}

void Resolver::declare(const Token& name) {
    if (scopes.empty()) return;
    
    auto& scope = scopes.back();
    std::string var_name(name.lexeme);
    if (scope.find(var_name) != scope.end()) {
        error(name, "Already a variable with this name in this scope.");
    }

    scope[var_name] = false; // Declared but not yet defined (ready for use)
}

void Resolver::define(const Token& name) {
    if (scopes.empty()) return;
    scopes.back()[std::string(name.lexeme)] = true;
}

void Resolver::resolve_local(const ExprPtr& expr, const Token& name) {
    std::string var_name(name.lexeme);
    // Search from innermost scope outwards
    for (int i = scopes.size() - 1; i >= 0; i--) {
        if (scopes[i].find(var_name) != scopes[i].end()) {
            // We found it. The compiler will need this index.
            // For now, in a basic resolver, we just verify it exists.
            // A full compiler would annotate the AST node with `scopes.size() - 1 - i` (distance).
            return;
        }
    }
}

void Resolver::resolve(const std::vector<DeclPtr>& statements) {
    for (const auto& stmt : statements) {
        resolve(stmt);
    }
}

void Resolver::resolve(const DeclPtr& decl) {
    if (std::holds_alternative<LetDecl>(decl->as)) {
        resolve_let_decl(std::get<LetDecl>(decl->as));
    } else if (std::holds_alternative<FnDecl>(decl->as)) {
        resolve_fn_decl(std::get<FnDecl>(decl->as));
    } else if (std::holds_alternative<ClassDecl>(decl->as)) {
        resolve_class_decl(std::get<ClassDecl>(decl->as));
    } else if (std::holds_alternative<StmtPtr>(decl->as)) {
        resolve(std::get<StmtPtr>(decl->as));
    }
}

void Resolver::resolve(const StmtPtr& stmt) {
    if (std::holds_alternative<BlockStmt>(stmt->as)) {
        resolve_block_stmt(std::get<BlockStmt>(stmt->as));
    } else if (std::holds_alternative<ExprStmt>(stmt->as)) {
        resolve_expr_stmt(std::get<ExprStmt>(stmt->as));
    } else if (std::holds_alternative<IfStmt>(stmt->as)) {
        resolve_if_stmt(std::get<IfStmt>(stmt->as));
    } else if (std::holds_alternative<WhileStmt>(stmt->as)) {
        resolve_while_stmt(std::get<WhileStmt>(stmt->as));
    } else if (std::holds_alternative<ForStmt>(stmt->as)) {
        resolve_for_stmt(std::get<ForStmt>(stmt->as));
    } else if (std::holds_alternative<ReturnStmt>(stmt->as)) {
        resolve_return_stmt(std::get<ReturnStmt>(stmt->as));
    }
}

void Resolver::resolve(const ExprPtr& expr) {
    if (!expr) return;
    
    if (std::holds_alternative<VariableExpr>(expr->as)) {
        resolve_variable_expr(std::get<VariableExpr>(expr->as));
    } else if (std::holds_alternative<SetExpr>(expr->as)) {
        resolve_assignment_expr(std::get<SetExpr>(expr->as));
    } else if (std::holds_alternative<BinaryExpr>(expr->as)) {
        resolve_binary_expr(std::get<BinaryExpr>(expr->as));
    } else if (std::holds_alternative<CallExpr>(expr->as)) {
        resolve_call_expr(std::get<CallExpr>(expr->as));
    } else if (std::holds_alternative<GetExpr>(expr->as)) {
        resolve_get_expr(std::get<GetExpr>(expr->as));
    } else if (std::holds_alternative<UnaryExpr>(expr->as)) {
        resolve_unary_expr(std::get<UnaryExpr>(expr->as));
    } else if (std::holds_alternative<LogicalExpr>(expr->as)) {
        resolve_logical_expr(std::get<LogicalExpr>(expr->as));
    } else if (std::holds_alternative<ListExpr>(expr->as)) {
        resolve_list_expr(std::get<ListExpr>(expr->as));
    } else if (std::holds_alternative<MapExpr>(expr->as)) {
        resolve_map_expr(std::get<MapExpr>(expr->as));
    }
}

// Declarations

void Resolver::resolve_let_decl(const LetDecl& decl) {
    declare(decl.name);
    if (decl.initializer) {
        resolve(decl.initializer);
    }
    define(decl.name);
}

void Resolver::resolve_fn_decl(const FnDecl& decl) {
    declare(decl.name);
    define(decl.name); // Functions can act recursively

    begin_scope();
    for (const auto& param : decl.params) {
        declare(param);
        define(param);
    }
    if (decl.body) {
        resolve(decl.body->declarations);
    }
    end_scope();
}

void Resolver::resolve_class_decl(const ClassDecl& decl) {
    declare(decl.name);
    define(decl.name);

    if (decl.superclass) {
        if (decl.name.lexeme == decl.superclass->name.lexeme) {
            error(decl.superclass->name, "A class can't inherit from itself.");
        }
        resolve_variable_expr(*decl.superclass);
    }

    begin_scope();
    // Simulate `this`
    scopes.back()["this"] = true;

    for (const auto& method : decl.methods) {
        begin_scope();
        for (const auto& param : method->params) {
            declare(param);
            define(param);
        }
        if (method->body) {
            resolve(method->body->declarations);
        }
        end_scope();
    }
    end_scope();
}

// Statements

void Resolver::resolve_block_stmt(const BlockStmt& stmt) {
    begin_scope();
    resolve(stmt.declarations);
    end_scope();
}

void Resolver::resolve_expr_stmt(const ExprStmt& stmt) {
    resolve(stmt.expr);
}

void Resolver::resolve_if_stmt(const IfStmt& stmt) {
    resolve(stmt.condition);
    if (stmt.then_branch) resolve_block_stmt(*stmt.then_branch);
    if (stmt.else_branch) resolve(stmt.else_branch);
}

void Resolver::resolve_while_stmt(const WhileStmt& stmt) {
    resolve(stmt.condition);
    if (stmt.body) resolve_block_stmt(*stmt.body);
}

void Resolver::resolve_for_stmt(const ForStmt& stmt) {
    resolve(stmt.iterable);
    begin_scope();
    declare(stmt.var_name);
    define(stmt.var_name);
    if (stmt.body) resolve(stmt.body->declarations);
    end_scope();
}

void Resolver::resolve_return_stmt(const ReturnStmt& stmt) {
    if (stmt.value) resolve(stmt.value);
}

// Expressions

void Resolver::resolve_variable_expr(const VariableExpr& expr) {
    if (!scopes.empty()) {
        auto it = scopes.back().find(std::string(expr.name.lexeme));
        if (it != scopes.back().end() && it->second == false) {
            error(expr.name, "Can't read local variable in its own initializer.");
        }
    }
    
    // In a full compiler, we would pass `expr` pointer to `resolve_local` to annotate distance.
    resolve_local(nullptr, expr.name);
}

void Resolver::resolve_assignment_expr(const SetExpr& expr) {
    resolve(expr.value);
    if (expr.object) {
        resolve(expr.object); // obj.field = value -> resolve obj
    } else {
        // Local variable assignment: var = value
        resolve_local(nullptr, expr.name);
    }
}

void Resolver::resolve_binary_expr(const BinaryExpr& expr) {
    resolve(expr.left);
    resolve(expr.right);
}

void Resolver::resolve_call_expr(const CallExpr& expr) {
    resolve(expr.callee);
    for (const auto& arg : expr.args) {
        resolve(arg);
    }
}

void Resolver::resolve_get_expr(const GetExpr& expr) {
    resolve(expr.object);
}

void Resolver::resolve_unary_expr(const UnaryExpr& expr) {
    resolve(expr.right);
}

void Resolver::resolve_logical_expr(const LogicalExpr& expr) {
    resolve(expr.left);
    resolve(expr.right);
}

void Resolver::resolve_list_expr(const ListExpr& expr) {
    for (const auto& el : expr.elements) {
        resolve(el);
    }
}

void Resolver::resolve_map_expr(const MapExpr& expr) {
    for (const auto& entry : expr.entries) {
        resolve(entry.first);
        resolve(entry.second);
    }
}

} // namespace lumen
