#pragma once

#include "../parser/ast.h"
#include <map>
#include <string>
#include <vector>

namespace lumen {

class Resolver {
public:
  void resolve(const std::vector<DeclPtr> &statements);
  void resolve(const DeclPtr &decl);
  void resolve(const StmtPtr &stmt);
  void resolve(const ExprPtr &expr);
  bool has_error() const { return had_error; }

private:
  bool had_error = false;
  std::vector<std::map<std::string, bool>> scopes;

  void begin_scope();
  void end_scope();
  void declare(const Token &name);
  void define(const Token &name);
  void resolve_local(const ExprPtr &expr, const Token &name);
  void error(const Token &token, const std::string &message);

  // Declaration resolvers
  void resolve_let_decl(const LetDecl &decl);
  void resolve_fn_decl(const FnDecl &decl);
  void resolve_class_decl(const ClassDecl &decl);
  void resolve_interface_decl(const InterfaceDecl &decl);
  void resolve_block_stmt(const BlockStmt &stmt);
  void resolve_variable_expr(const VariableExpr &expr);

  // Statement dispatch (std::visit targets)
  void resolve_stmt(const ExprStmt &);
  void resolve_stmt(const IfStmt &);
  void resolve_stmt(const WhileStmt &);
  void resolve_stmt(const ForStmt &);
  void resolve_stmt(const ReturnStmt &);
  void resolve_stmt(const BlockStmt &);
  void resolve_stmt(const PrintStmt &);
  void resolve_stmt(const BreakStmt &);
  void resolve_stmt(const ContinueStmt &);
  void resolve_stmt(const AssertStmt &);
  void resolve_stmt(const DeferStmt &);
  void resolve_stmt(const GuardStmt &);
  void resolve_stmt(const WithStmt &);
  void resolve_stmt(const RaiseStmt &);
  void resolve_stmt(const TryStmt &);
  void resolve_stmt(const ImportStmt &);

  // Expression dispatch (std::visit targets)
  void resolve_expr(const LiteralExpr &, const ExprPtr &);
  void resolve_expr(const VariableExpr &, const ExprPtr &);
  void resolve_expr(const BinaryExpr &, const ExprPtr &);
  void resolve_expr(const UnaryExpr &, const ExprPtr &);
  void resolve_expr(const CallExpr &, const ExprPtr &);
  void resolve_expr(const GetExpr &, const ExprPtr &);
  void resolve_expr(const SetExpr &, const ExprPtr &);
  void resolve_expr(const OptionalGetExpr &, const ExprPtr &);
  void resolve_expr(const OptionalIndexExpr &, const ExprPtr &);
  void resolve_expr(const ListExpr &, const ExprPtr &);
  void resolve_expr(const MapExpr &, const ExprPtr &);
  void resolve_expr(const LogicalExpr &, const ExprPtr &);
  void resolve_expr(const NullCoalesceExpr &, const ExprPtr &);
  void resolve_expr(const PipeExpr &, const ExprPtr &);
  void resolve_expr(const IndexGetExpr &, const ExprPtr &);
  void resolve_expr(const IndexSetExpr &, const ExprPtr &);
  void resolve_expr(const IsExpr &, const ExprPtr &);
  void resolve_expr(const AwaitExpr &, const ExprPtr &);
  void resolve_expr(const LambdaExpr &, const ExprPtr &);
  void resolve_expr(const InterpolatedStringExpr &, const ExprPtr &);
};

} // namespace lumen
