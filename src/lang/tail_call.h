#pragma once

#include "../parser/ast.h"
#include <vector>

namespace lumen {

class TailCallFixer {
public:
  // Transforms simple self-recursive tail calls into jumps.
  // In AST pass, tags CallExpr if they are in tail position.
  static void analyze_and_tag(const std::vector<DeclPtr> &program);

private:
  static void walk(const DeclPtr &decl, bool in_tail_position);
  static void walk(const StmtPtr &stmt, bool in_tail_position);
  static void walk(const ExprPtr &expr, bool in_tail_position);
};

} // namespace lumen
