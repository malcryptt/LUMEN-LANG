#include "tail_call.h"

namespace lumen {

static void analyze_stmt(const StmtPtr &stmt, bool in_tail_position);
static void analyze_expr(const ExprPtr &expr, bool in_tail_position);
static void analyze_decl(const DeclPtr &decl);

static void analyze_block(const BlockStmt &block, bool in_tail_position) {
  for (size_t i = 0; i < block.declarations.size(); ++i) {
    bool is_last = (i == block.declarations.size() - 1);
    // Note: StmtPtr can be inside DeclPtr. If it's a statement, we can pass
    // down tail position.
    if (auto *stmt_ptr = std::get_if<StmtPtr>(&block.declarations[i]->as)) {
      analyze_stmt(*stmt_ptr, in_tail_position && is_last);
    } else {
      analyze_decl(block.declarations[i]);
    }
  }
}

static void analyze_stmt(const StmtPtr &stmt, bool in_tail_position) {
  std::visit(
      [&](auto &s) {
        using T = std::decay_t<decltype(s)>;
        if constexpr (std::is_same_v<T, ExprStmt>) {
          analyze_expr(s.expr, in_tail_position);
        } else if constexpr (std::is_same_v<T, IfStmt>) {
          analyze_block(*s.then_branch, in_tail_position);
          if (s.else_branch)
            analyze_stmt(s.else_branch, in_tail_position);
        } else if constexpr (std::is_same_v<T, BlockStmt>) {
          analyze_block(s, in_tail_position);
        } else if constexpr (std::is_same_v<T, ReturnStmt>) {
          if (s.value)
            analyze_expr(s.value, true);
        } else if constexpr (std::is_same_v<T, WhileStmt>) {
          analyze_block(*s.body, false);
        } else if constexpr (std::is_same_v<T, ForStmt>) {
          analyze_block(*s.body, false);
        }
      },
      stmt->as);
}

static void analyze_expr(const ExprPtr &expr, bool in_tail_position) {
  std::visit(
      [&](auto &e) {
        using T = std::decay_t<decltype(e)>;
        if constexpr (std::is_same_v<T, CallExpr>) {
          if (in_tail_position) {
            e.is_tail_call = true;
          }
        } else if constexpr (std::is_same_v<T, LogicalExpr>) {
          analyze_expr(e.right, in_tail_position);
        } else if constexpr (std::is_same_v<T, NullCoalesceExpr>) {
          analyze_expr(e.right, in_tail_position);
        }
      },
      expr->as);
}

static void analyze_decl(const DeclPtr &decl) {
  std::visit(
      [&](auto &d) {
        using T = std::decay_t<decltype(d)>;
        if constexpr (std::is_same_v<T, FnDecl>) {
          if (d.body)
            analyze_block(*d.body, true);
        } else if constexpr (std::is_same_v<T, ClassDecl>) {
          for (auto &m : d.methods)
            if (m->body)
              analyze_block(*m->body, true);
        } else if constexpr (std::is_same_v<T, StmtPtr>) {
          analyze_stmt(d, false);
        }
      },
      decl->as);
}

void TailCallFixer::analyze_and_tag(const std::vector<DeclPtr> &program) {
  for (const auto &decl : program) {
    analyze_decl(decl);
  }
}

} // namespace lumen
