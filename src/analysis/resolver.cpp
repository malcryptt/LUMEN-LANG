#include "resolver.h"
#include <iostream>

namespace lumen {

// ---- utilities ----

void Resolver::error(const Token &token, const std::string &message) {
  had_error = true;
  std::cerr << "error: " << message << "\n"
            << "  --> " << token.loc.line << ":" << token.loc.column << "\n";
}

void Resolver::begin_scope() { scopes.push_back({}); }
void Resolver::end_scope() { scopes.pop_back(); }

void Resolver::declare(const Token &name) {
  if (scopes.empty())
    return;
  auto &scope = scopes.back();
  std::string n(name.lexeme);
  if (scope.count(n))
    error(name, "Already a variable with this name in this scope.");
  scope[n] = false;
}

void Resolver::define(const Token &name) {
  if (scopes.empty())
    return;
  scopes.back()[std::string(name.lexeme)] = true;
}

void Resolver::resolve_local(const ExprPtr & /*expr*/, const Token &name) {
  std::string n(name.lexeme);
  for (int i = (int)scopes.size() - 1; i >= 0; --i)
    if (scopes[i].count(n))
      return;
}

// ---- top-level dispatch ----

void Resolver::resolve(const std::vector<DeclPtr> &stmts) {
  for (const auto &s : stmts)
    resolve(s);
}

void Resolver::resolve(const DeclPtr &decl) {
  if (std::holds_alternative<LetDecl>(decl->as))
    resolve_let_decl(std::get<LetDecl>(decl->as));
  else if (std::holds_alternative<FnDecl>(decl->as))
    resolve_fn_decl(std::get<FnDecl>(decl->as));
  else if (std::holds_alternative<ClassDecl>(decl->as))
    resolve_class_decl(std::get<ClassDecl>(decl->as));
  else if (std::holds_alternative<InterfaceDecl>(decl->as))
    resolve_interface_decl(std::get<InterfaceDecl>(decl->as));
  else if (std::holds_alternative<StmtPtr>(decl->as))
    resolve(std::get<StmtPtr>(decl->as));
}

void Resolver::resolve(const StmtPtr &stmt) {
  std::visit([this](const auto &s) { resolve_stmt(s); }, stmt->as);
}

// Generic fallback that handles every statement variant
void Resolver::resolve_stmt(const ExprStmt &s) { resolve(s.expr); }
void Resolver::resolve_stmt(const IfStmt &s) {
  resolve(s.condition);
  if (s.then_branch)
    resolve_block_stmt(*s.then_branch);
  if (s.else_branch)
    resolve(s.else_branch);
}
void Resolver::resolve_stmt(const WhileStmt &s) {
  resolve(s.condition);
  if (s.body)
    resolve_block_stmt(*s.body);
}
void Resolver::resolve_stmt(const ForStmt &s) {
  resolve(s.iterable);
  begin_scope();
  declare(s.var_name);
  define(s.var_name);
  if (s.body)
    resolve(s.body->declarations);
  end_scope();
}
void Resolver::resolve_stmt(const ReturnStmt &s) {
  if (s.value)
    resolve(s.value);
}
void Resolver::resolve_stmt(const BlockStmt &s) { resolve_block_stmt(s); }
void Resolver::resolve_stmt(const PrintStmt &s) { resolve(s.value); }
void Resolver::resolve_stmt(const BreakStmt &) {}
void Resolver::resolve_stmt(const ContinueStmt &) {}
void Resolver::resolve_stmt(const AssertStmt &s) {
  resolve(s.condition);
  if (s.message)
    resolve(s.message);
}
void Resolver::resolve_stmt(const DeferStmt &s) { resolve(s.expr); }
void Resolver::resolve_stmt(const GuardStmt &s) {
  resolve(s.condition);
  if (s.binding_name)
    declare(*s.binding_name), define(*s.binding_name);
  if (s.else_body)
    resolve_block_stmt(*s.else_body);
}
void Resolver::resolve_stmt(const WithStmt &s) {
  resolve(s.resource);
  begin_scope();
  if (s.name)
    declare(*s.name), define(*s.name);
  if (s.body)
    resolve(s.body->declarations);
  end_scope();
}
void Resolver::resolve_stmt(const RaiseStmt &s) {
  resolve(s.value);
  if (s.cause)
    resolve(s.cause);
}
void Resolver::resolve_stmt(const TryStmt &s) {
  if (s.try_body)
    resolve_block_stmt(*s.try_body);
  for (const auto &c : s.catches) {
    begin_scope();
    if (c.binding)
      declare(*c.binding), define(*c.binding);
    if (c.body)
      resolve(c.body->declarations);
    end_scope();
  }
  if (s.finally_body)
    resolve_block_stmt(*s.finally_body);
}
void Resolver::resolve_stmt(const ImportStmt &) {}

// ---- expression dispatch ----

void Resolver::resolve(const ExprPtr &expr) {
  if (!expr)
    return;
  std::visit([this, &expr](const auto &e) { resolve_expr(e, expr); }, expr->as);
}

void Resolver::resolve_expr(const LiteralExpr &, const ExprPtr &) {}
void Resolver::resolve_expr(const VariableExpr &e, const ExprPtr &ep) {
  if (!scopes.empty()) {
    auto it = scopes.back().find(std::string(e.name.lexeme));
    if (it != scopes.back().end() && !it->second)
      error(e.name, "Can't read local variable in its own initializer.");
  }
  resolve_local(ep, e.name);
}
void Resolver::resolve_expr(const BinaryExpr &e, const ExprPtr &) {
  resolve(e.left);
  resolve(e.right);
}
void Resolver::resolve_expr(const UnaryExpr &e, const ExprPtr &) {
  resolve(e.right);
}
void Resolver::resolve_expr(const CallExpr &e, const ExprPtr &) {
  resolve(e.callee);
  for (const auto &arg : e.args)
    resolve(arg.value); // Argument.value is ExprPtr
}
void Resolver::resolve_expr(const GetExpr &e, const ExprPtr &) {
  resolve(e.object);
}
void Resolver::resolve_expr(const SetExpr &e, const ExprPtr &) {
  resolve(e.value);
  if (e.object)
    resolve(e.object);
  else
    resolve_local(nullptr, e.name);
}
void Resolver::resolve_expr(const OptionalGetExpr &e, const ExprPtr &) {
  resolve(e.object);
}
void Resolver::resolve_expr(const OptionalIndexExpr &e, const ExprPtr &) {
  resolve(e.object);
  resolve(e.index);
}
void Resolver::resolve_expr(const ListExpr &e, const ExprPtr &) {
  for (const auto &el : e.elements)
    resolve(el.value);
}
void Resolver::resolve_expr(const MapExpr &e, const ExprPtr &) {
  for (const auto &entry : e.entries) {
    resolve(entry.first);
    resolve(entry.second);
  }
}
void Resolver::resolve_expr(const LogicalExpr &e, const ExprPtr &) {
  resolve(e.left);
  resolve(e.right);
}
void Resolver::resolve_expr(const NullCoalesceExpr &e, const ExprPtr &) {
  resolve(e.left);
  resolve(e.right);
}
void Resolver::resolve_expr(const PipeExpr &e, const ExprPtr &) {
  resolve(e.left);
  resolve(e.right);
}
void Resolver::resolve_expr(const IndexGetExpr &e, const ExprPtr &) {
  resolve(e.object);
  resolve(e.index);
}
void Resolver::resolve_expr(const IndexSetExpr &e, const ExprPtr &) {
  resolve(e.object);
  resolve(e.index);
  resolve(e.value);
}
void Resolver::resolve_expr(const IsExpr &e, const ExprPtr &) {
  resolve(e.object);
}
void Resolver::resolve_expr(const AwaitExpr &e, const ExprPtr &) {
  resolve(e.value);
}
void Resolver::resolve_expr(const LambdaExpr &e, const ExprPtr &) {
  begin_scope();
  for (const auto &p : e.params) {
    declare(p);
    define(p);
  }
  if (e.body)
    resolve(*e.body);
  end_scope();
}

void Resolver::resolve_expr(const InterpolatedStringExpr &e, const ExprPtr &) {
  for (const auto &part : e.parts)
    if (part.expr)
      resolve(part.expr);
}

// ---- declarations ----

void Resolver::resolve_let_decl(const LetDecl &decl) {
  declare(decl.name);
  if (decl.initializer)
    resolve(decl.initializer);
  define(decl.name);
}

void Resolver::resolve_fn_decl(const FnDecl &decl) {
  declare(decl.name);
  define(decl.name);
  begin_scope();
  for (const auto &p : decl.params) {
    declare(p.name);
    define(p.name);
  }
  if (decl.body)
    resolve(decl.body->declarations);
  end_scope();
}

void Resolver::resolve_class_decl(const ClassDecl &decl) {
  declare(decl.name);
  define(decl.name);
  for (const auto &sc : decl.superclasses) {
    if (decl.name.lexeme == sc.name.lexeme)
      error(sc.name, "A class can't inherit from itself.");
    resolve_variable_expr(sc);
  }
  begin_scope();
  scopes.back()["this"] = true;
  for (const auto &m : decl.methods) {
    begin_scope();
    for (const auto &p : m->params) {
      declare(p.name);
      define(p.name);
    }
    if (m->body)
      resolve(m->body->declarations);
    end_scope();
  }
  end_scope();
}

void Resolver::resolve_interface_decl(const InterfaceDecl &decl) {
  declare(decl.name);
  define(decl.name);
}

void Resolver::resolve_variable_expr(const VariableExpr &expr) {
  if (!scopes.empty()) {
    auto it = scopes.back().find(std::string(expr.name.lexeme));
    if (it != scopes.back().end() && !it->second)
      error(expr.name, "Can't read local variable in its own initializer.");
  }
  resolve_local(nullptr, expr.name);
}

void Resolver::resolve_block_stmt(const BlockStmt &stmt) {
  begin_scope();
  resolve(stmt.declarations);
  end_scope();
}

} // namespace lumen
