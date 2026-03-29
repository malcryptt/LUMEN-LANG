#pragma once

#include "ir.h"

namespace lumen {

class IROptimizer {
public:
  explicit IROptimizer(IRFunction *function);

  // Runs all passes until convergence or max iterations
  void optimize();

private:
  IRFunction *function;

  bool run_constant_folding();
  bool run_dead_code_elimination();
  bool run_escape_analysis();
};

} // namespace lumen
