#include "ir.h"
#include <sstream>

namespace lumen {

std::string IRInst::to_string() const {
  std::ostringstream oss;
  oss << "%" << id << " = ";
  switch (op) {
  case IROp::CONST_I64:
    oss << "i64_const " << imm.i64;
    break;
  case IROp::CONST_F64:
    oss << "f64_const " << imm.f64;
    break;
  case IROp::CONST_BOOL:
    oss << "bool_const " << (imm.b ? "true" : "false");
    break;
  case IROp::ADD_I64:
    oss << "i64_add %" << args[0] << ", %" << args[1];
    break;
  case IROp::SUB_I64:
    oss << "i64_sub %" << args[0] << ", %" << args[1];
    break;
  case IROp::MUL_I64:
    oss << "i64_mul %" << args[0] << ", %" << args[1];
    break;
  case IROp::DIV_I64:
    oss << "i64_div %" << args[0] << ", %" << args[1];
    break;
  case IROp::CMP_EQ_I64:
    oss << "i64_eq %" << args[0] << ", %" << args[1];
    break;
  case IROp::CMP_LT_I64:
    oss << "i64_lt %" << args[0] << ", %" << args[1];
    break;
  case IROp::CMP_GT_I64:
    oss << "i64_gt %" << args[0] << ", %" << args[1];
    break;
  case IROp::PARAM:
    oss << "param i64 (index " << imm.i64 << ")";
    break;
  case IROp::RETURN:
    oss << "ret %" << args[0];
    break;
  case IROp::CALL: {
    oss << "call [func=" << imm.i64 << "] (";
    for (size_t i = 0; i < args.size(); ++i) {
      oss << "%" << args[i] << (i + 1 == args.size() ? "" : ", ");
    }
    oss << ")";
    break;
  }
  case IROp::GUARD_TYPE:
    oss << "guard_type %" << args[0] << " == type(" << imm.i64 << ")";
    break;
  case IROp::LOAD_LOCAL:
    oss << "load_local slot_" << imm.i64;
    break;
  case IROp::STORE_LOCAL:
    oss << "store_local slot_" << imm.i64 << ", %" << args[0];
    break;
  case IROp::BRANCH:
    oss << "branch %" << args[0] << " ? block_" << true_block << " : block_"
        << false_block;
    break;
  case IROp::JUMP:
    oss << "jump block_" << true_block;
    break;
  default:
    oss << "unknown_op";
    break;
  }
  return oss.str();
}

std::string IRFunction::to_string() const {
  std::ostringstream oss;
  for (const auto &block : blocks) {
    oss << "block_" << block->id << ":\n";
    for (const auto &inst : block->instructions) {
      oss << "  " << inst->to_string() << "\n";
    }
  }
  return oss.str();
}

} // namespace lumen
