#pragma once

#include "../vm/call_frame.h"
#include "ir.h"
#include "profiler.h"
#include <memory>
#include <unordered_map>
#include <vector>

namespace lumen {

class IRBuilder {
public:
  explicit IRBuilder(ObjFunction *function);

  std::unique_ptr<IRFunction> build();

private:
  ObjFunction *function;
  std::unique_ptr<IRFunction> ir_fn;
  IRBlock *current_block;

  // Abstract interpretation state
  std::vector<int> stack;  // Holds IR value IDs representing the virtual stack
  std::vector<int> locals; // Holds IR value IDs representing local variables

  std::unordered_map<size_t, TypeProfile> profile;

  void push(int id) { stack.push_back(id); }
  int pop() {
    if (stack.empty())
      return -1; // Error handling needed in real implementation
    int id = stack.back();
    stack.pop_back();
    return id;
  }

  int emit(IROp op, IRType type, std::vector<int> args = {});
  int emit_const_i64(int64_t val);
  int emit_const_f64(double val);
  int emit_const_bool(bool val);
  void emit_guard(int val_id, IRType expected_type);

  IRType get_profiled_type(size_t offset);
  IRType to_ir_type(ValueType vt);
};

} // namespace lumen
