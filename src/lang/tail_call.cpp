#include "tail_call.h"

namespace lumen {

// Basic no-op for now. Full implementation requires adding an `is_tail_call`
// flag to `CallExpr` and an accompanying instruction `OP_TAIL_CALL` in VM.
void TailCallFixer::analyze_and_tag(const std::vector<DeclPtr> &program) {
  // Traverse AST, passing down `in_tail_position=true` for last statements
  // of blocks, return statements, and then/else branches of if-statements
  // in tail position.
}

void TailCallFixer::walk(const DeclPtr & /*decl*/, bool /*in_tail_position*/) {}
void TailCallFixer::walk(const StmtPtr & /*stmt*/, bool /*in_tail_position*/) {}
void TailCallFixer::walk(const ExprPtr & /*expr*/, bool /*in_tail_position*/) {}

} // namespace lumen
