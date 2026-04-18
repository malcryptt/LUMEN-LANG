#pragma once

#include "../lexer/token.h"
#include "../parser/ast.h"
#include "../vm/call_frame.h"
#include "bytecode.h"
#include <deque>
#include <map>
#include <string>
#include <vector>

namespace lumen {

class Compiler {
public:
  ObjFunction *compile(const std::vector<DeclPtr> &stmts);

private:
  struct Local {
    Token name;
    int depth;
    bool is_captured;
    bool is_const = false;
    bool is_val = false;
    bool is_mutable = false;
  };

  struct DeferEntry {
    int reg;
  }; // register holding deferred callable

  struct CompilerState {
    CompilerState *enclosing;
    ObjFunction *function;
    std::vector<Local> locals;
    std::vector<DeferEntry> defers; // LIFO defer stack
    int scope_depth = 0;
    bool is_async = false;
    CompilerState(CompilerState *enc, ObjFunction *func)
        : enclosing(enc), function(func) {}
  };

  CompilerState *current = nullptr;
  int current_reg = 0;
  bool strip_asserts = false; // set to true in --release mode

  // ---- emit helpers ----
  void emit_byte(uint8_t byte, int line);
  void emit_bytes(uint8_t b1, uint8_t b2, int line);
  void emit_return(int line);
  uint8_t make_constant(Value value);
  void emit_constant(uint8_t reg, Value value, int line);
  int emit_jump(uint8_t instruction, int line);
  void patch_jump(int offset);
  void emit_loop(int loop_start, int line);

  // ---- register helpers ----
  void sync_reg();
  int next_reg();
  void free_reg();

  // ---- scope / variable helpers ----
  void begin_scope();
  void end_scope();
  void declare_variable(const Token &name, bool is_const = false,
                        bool is_val = false, bool is_mutable = false);
  void mark_initialized();
  void resolve_local(CompilerState *state, const Token &name, int &index);
  uint8_t parse_variable(const Token &name, bool is_const = false,
                         bool is_val = false, bool is_mutable = false);
  void define_variable(uint8_t global, int line);

  // ---- declaration compilers ----
  void compile_decl(const DeclPtr &decl);
  void compile_let_decl(const LetDecl &decl);
  void compile_fn_decl(const FnDecl &decl);
  void compile_class_decl(const ClassDecl &decl);
  void compile_interface_decl(const InterfaceDecl &decl);

  // ---- statement compilers ----
  void compile_stmt(const StmtPtr &stmt);
  void compile_block_stmt(const BlockStmt &stmt);
  void compile_if_stmt(const IfStmt &stmt);
  void compile_while_stmt(const WhileStmt &stmt);
  void compile_for_stmt(const ForStmt &stmt);
  void compile_print_stmt(const PrintStmt &stmt);
  void compile_return_stmt(const ReturnStmt &stmt);
  void compile_assert_stmt(const AssertStmt &stmt);
  void compile_defer_stmt(const DeferStmt &stmt);
  void compile_guard_stmt(const GuardStmt &stmt);
  void compile_with_stmt(const WithStmt &stmt);
  void compile_raise_stmt(const RaiseStmt &stmt);
  void compile_try_stmt(const TryStmt &stmt);
  void compile_import_stmt(const ImportStmt &stmt);

  // ---- expression compilers ----
  void compile_expr(const ExprPtr &expr);
  void compile_literal(const LiteralExpr &expr);
  void compile_variable(const VariableExpr &expr);
  void compile_binary(const BinaryExpr &expr);
  void compile_unary(const UnaryExpr &expr);
  void compile_logical(const LogicalExpr &expr);
  void compile_call(const CallExpr &expr);
  void compile_get(const GetExpr &expr);
  void compile_set(const SetExpr &expr);
  void compile_optional_get(const OptionalGetExpr &expr);
  void compile_optional_index(const OptionalIndexExpr &expr);
  void compile_list(const ListExpr &expr);
  void compile_map(const MapExpr &expr);
  void compile_null_coalesce(const NullCoalesceExpr &expr);
  void compile_pipe(const PipeExpr &expr);
  void compile_index_get(const IndexGetExpr &expr);
  void compile_index_set(const IndexSetExpr &expr);
  void compile_is(const IsExpr &expr);
  void compile_await(const AwaitExpr &expr);
  void compile_lambda(const LambdaExpr &expr);
  void compile_interpolated_string(const InterpolatedStringExpr &expr);
};

class AOTCompiler {
public:
  static void build_binary(const std::string &source,
                           const std::string &output_name);
};

} // namespace lumen
