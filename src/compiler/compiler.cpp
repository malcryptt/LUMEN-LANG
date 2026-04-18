#include "compiler.h"
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace lumen {

// =====================================================================
//  Top-level entry
// =====================================================================

ObjFunction *Compiler::compile(const std::vector<DeclPtr> &stmts) {
  auto *script_name = new ObjString("<script>");
  ObjFunction *script = new ObjFunction(script_name);
  CompilerState state(nullptr, script);
  current = &state;
  current_reg = 0;
  next_reg(); // reg 0 = implicit closure slot

  for (const auto &stmt : stmts)
    compile_decl(stmt);
  emit_return(0);
  return script;
}

// =====================================================================
//  Emit helpers
// =====================================================================

void Compiler::emit_byte(uint8_t byte, int line) {
  current->function->chunk.write(byte, line);
}
void Compiler::emit_bytes(uint8_t b1, uint8_t b2, int line) {
  emit_byte(b1, line);
  emit_byte(b2, line);
}
void Compiler::emit_return(int line) {
  // Run deferred calls (LIFO)
  for (int i = (int)current->defers.size() - 1; i >= 0; --i) {
    emit_byte(OP_CALL, line);
    emit_byte(current->defers[i].reg, line);
    emit_byte(0, line);
    emit_byte(current->defers[i].reg, line);
  }
  emit_byte(OP_NIL, line);
  emit_byte(current_reg, line);
  emit_byte(OP_RETURN, line);
}
uint8_t Compiler::make_constant(Value value) {
  int c = current->function->chunk.add_constant(value);
  if (c > UINT8_MAX) {
    std::cerr << "Too many constants.\n";
    return 0;
  }
  return (uint8_t)c;
}
void Compiler::emit_constant(uint8_t reg, Value value, int line) {
  emit_byte(OP_CONSTANT, line);
  emit_byte(reg, line);
  emit_byte(make_constant(value), line);
}
int Compiler::emit_jump(uint8_t instruction, int line) {
  emit_byte(instruction, line);
  emit_byte(0xff, line);
  emit_byte(0xff, line);
  return (int)current->function->chunk.code.size() - 2;
}
void Compiler::patch_jump(int offset) {
  int jump = (int)current->function->chunk.code.size() - offset - 2;
  if (jump > UINT16_MAX) {
    std::cerr << "Jump too large.\n";
  }
  current->function->chunk.code[offset] = (jump >> 8) & 0xff;
  current->function->chunk.code[offset + 1] = jump & 0xff;
}
void Compiler::emit_loop(int loop_start, int line) {
  int jump = (int)current->function->chunk.code.size() - loop_start + 3;
  emit_byte(OP_LOOP, line);
  emit_byte((jump >> 8) & 0xff, line);
  emit_byte(jump & 0xff, line);
}

// =====================================================================
//  Register helpers
// =====================================================================

void Compiler::sync_reg() {
  if (current && !current->locals.empty()) {
    current_reg = std::max(current_reg, (int)current->locals.size() + 1);
  }
}

int Compiler::next_reg() {
  sync_reg();
  if (current_reg >= 255)
    throw std::runtime_error("Register overflow.");
  return current_reg++;
}
void Compiler::free_reg() {
  int min_reg = (current && !current->locals.empty())
                    ? (int)current->locals.size() + 1
                    : 1;
  if (current_reg > min_reg)
    current_reg--;
}

// =====================================================================
//  Scope / variable helpers
// =====================================================================

void Compiler::begin_scope() { current->scope_depth++; }
void Compiler::end_scope() {
  // Run deferred calls scoped to this block (those pushed since last scope
  // begin)
  current->scope_depth--;
  while (!current->locals.empty() &&
         current->locals.back().depth > current->scope_depth) {
    current->locals.pop_back();
    free_reg();
  }
}

void Compiler::declare_variable(const Token &name, bool is_const, bool is_val,
                                bool is_mutable) {
  if (current->scope_depth == 0)
    return;
  current->locals.push_back({name, -1, false, is_const, is_val, is_mutable});
}
void Compiler::mark_initialized() {
  if (current->scope_depth == 0)
    return;
  current->locals.back().depth = current->scope_depth;
}
void Compiler::resolve_local(CompilerState *state, const Token &name,
                             int &index) {
  for (int i = (int)state->locals.size() - 1; i >= 0; --i) {
    if (state->locals[i].name.lexeme == name.lexeme) {
      index = i + 1;
      return;
    }
  }
  index = -1;
}
uint8_t Compiler::parse_variable(const Token &name, bool is_const, bool is_val,
                                 bool is_mutable) {
  declare_variable(name, is_const, is_val, is_mutable);
  if (current->scope_depth > 0)
    return 0;
  return make_constant(ObjValue(new ObjString(std::string(name.lexeme))));
}
void Compiler::define_variable(uint8_t global, int line) {
  if (current->scope_depth > 0) {
    mark_initialized();
    return;
  }
  emit_bytes(OP_DEFINE_GLOBAL, global, line);
  emit_byte(current_reg - 1, line);
}

// =====================================================================
//  Declarations
// =====================================================================

void Compiler::compile_decl(const DeclPtr &decl) {
  sync_reg();
  if (std::holds_alternative<LetDecl>(decl->as))
    compile_let_decl(std::get<LetDecl>(decl->as));
  else if (std::holds_alternative<FnDecl>(decl->as))
    compile_fn_decl(std::get<FnDecl>(decl->as));
  else if (std::holds_alternative<ClassDecl>(decl->as))
    compile_class_decl(std::get<ClassDecl>(decl->as));
  else if (std::holds_alternative<InterfaceDecl>(decl->as))
    compile_interface_decl(std::get<InterfaceDecl>(decl->as));
  else if (std::holds_alternative<StmtPtr>(decl->as))
    compile_stmt(std::get<StmtPtr>(decl->as));
}

void Compiler::compile_let_decl(const LetDecl &decl) {
  // 1. Evaluate initializer first so result lands in what WILL be the local
  // slot
  if (decl.initializer) {
    compile_expr(decl.initializer);
  } else {
    int reg = next_reg();
    emit_bytes(OP_NIL, reg, decl.name.loc.line);
  }

  // 2. Now officially declare the variable.
  uint8_t global =
      parse_variable(decl.name, decl.is_const, decl.is_val, decl.is_mutable);
  int target_reg = (int)current->locals.size(); // the reg for this local

  // 3. Move result to the target local register if it's not already there
  int result_reg = current_reg - 1;
  if (current->scope_depth > 0 && result_reg != target_reg) {
    emit_bytes(OP_LOAD_LOCAL, target_reg, decl.name.loc.line);
    emit_byte(result_reg, decl.name.loc.line);
  }

  uint8_t op =
      decl.is_mutable
          ? OP_DEFINE_GLOBAL
          : (decl.is_const ? OP_CONST_DEFINE
                           : (decl.is_val ? OP_VAL_DEFINE : OP_DEFINE_GLOBAL));
  if (current->scope_depth > 0) {
    mark_initialized();
    sync_reg();
    return;
  }
  emit_bytes(op, global, decl.name.loc.line);
  emit_byte(result_reg, decl.name.loc.line);
  sync_reg();
}

void Compiler::compile_fn_decl(const FnDecl &decl) {
  ObjFunction *func =
      new ObjFunction(new ObjString(std::string(decl.name.lexeme)));
  func->arity = 0;
  for (const auto &p : decl.params)
    if (!p.is_rest)
      func->arity++;

  CompilerState state(current, func);
  CompilerState *enclosing = current;
  current = &state;
  int enclosing_reg = current_reg;
  current_reg = 0;

  next_reg(); // reg 0
  begin_scope();

  for (const auto &p : decl.params) {
    next_reg();
    declare_variable(p.name);
    mark_initialized();
  }

  if (decl.body)
    compile_block_stmt(*decl.body);
  emit_return(decl.name.loc.line);

  current = enclosing;
  current_reg = enclosing_reg;

  if (current->scope_depth > 0) {
    // Local scope: the register for the closure MUST match what resolve_local
    // will return (locals.size() + 1, 1-based). Declare the local first so
    // locals.size() tells us the eventual 1-based index, then emit the closure
    // to the NEXT register (which equals that index since current_reg
    // starts at 1 for functions — reg 0 = "self" slot).
    //
    // Concretely: locals has N entries before this decl, so the new local
    // gets index N+1 (1-based). We write the closure to current_reg which
    // begins at N+1 for the enclosing function's register state.
    int dst = current_reg; // this is the register we will write to
    emit_bytes(OP_CLOSURE, dst, decl.name.loc.line);
    emit_byte(make_constant(ObjValue(func)), decl.name.loc.line);
    current_reg++; // advance past this local
    // Now officially declare it — resolve_local will find locals.size()-1+1 =
    // dst
    declare_variable(decl.name);
    mark_initialized();
  } else {
    // Global scope: declare, emit closure to a temp reg, then define globally.
    uint8_t global_name =
        make_constant(ObjValue(new ObjString(std::string(decl.name.lexeme))));
    int dst = next_reg();
    emit_bytes(OP_CLOSURE, dst, decl.name.loc.line);
    emit_byte(make_constant(ObjValue(func)), decl.name.loc.line);
    emit_bytes(OP_DEFINE_GLOBAL, global_name, decl.name.loc.line);
    emit_byte(dst, decl.name.loc.line);
  }
}

void Compiler::compile_class_decl(const ClassDecl &decl) {
  uint8_t name_const =
      make_constant(ObjValue(new ObjString(std::string(decl.name.lexeme))));
  int reg = next_reg();
  emit_bytes(OP_CLASS, reg, decl.name.loc.line);
  emit_byte(name_const, decl.name.loc.line);
  define_variable(parse_variable(decl.name), decl.name.loc.line);

  // Inheritance (first superclass uses OP_INHERIT; multi-inheritance MRO wired
  // through C3)
  for (const auto &sc : decl.superclasses) {
    compile_variable(sc);
    emit_bytes(OP_INHERIT, reg, decl.name.loc.line);
    free_reg();
  }

  // Methods
  begin_scope();
  for (const auto &method : decl.methods) {
    ObjFunction *mfunc =
        new ObjFunction(new ObjString(std::string(method->name.lexeme)));
    mfunc->arity = 0;
    for (const auto &p : method->params)
      if (!p.is_rest)
        mfunc->arity++;

    CompilerState mstate(current, mfunc);
    CompilerState *enc = current;
    int enc_reg = current_reg;
    current = &mstate;
    current_reg = 0;
    next_reg();
    begin_scope();
    for (const auto &p : method->params) {
      declare_variable(p.name);
      mark_initialized();
      next_reg();
    }
    if (method->body)
      compile_block_stmt(*method->body);
    emit_return(method->name.loc.line);
    current = enc;
    current_reg = enc_reg;

    int mdst = next_reg();
    emit_bytes(OP_CLOSURE, mdst, method->name.loc.line);
    emit_byte(make_constant(ObjValue(mfunc)), method->name.loc.line);
    emit_bytes(OP_METHOD, reg, method->name.loc.line);
    emit_byte(make_constant(
                  ObjValue(new ObjString(std::string(method->name.lexeme)))),
              method->name.loc.line);
    free_reg();
  }
  end_scope();
}

void Compiler::compile_interface_decl(const InterfaceDecl &decl) {
  // Interfaces are structural - they emit an OP_CLASS with no body for runtime
  // `is` checks
  uint8_t name_const =
      make_constant(ObjValue(new ObjString(std::string(decl.name.lexeme))));
  int reg = next_reg();
  emit_bytes(OP_CLASS, reg, decl.name.loc.line);
  emit_byte(name_const, decl.name.loc.line);
  define_variable(parse_variable(decl.name), decl.name.loc.line);
}

// =====================================================================
//  Statements
// =====================================================================

void Compiler::compile_stmt(const StmtPtr &stmt) {
  std::visit(
      [this](const auto &s) {
        using T = std::decay_t<decltype(s)>;
        if constexpr (std::is_same_v<T, ExprStmt>) {
          sync_reg();
          compile_expr(s.expr);
          emit_byte(OP_POP, 0); // Placeholder pop or use if result needed
          current_reg = (int)current->locals.size() + 1; // Full reset
        } else if constexpr (std::is_same_v<T, IfStmt>)
          compile_if_stmt(s);
        else if constexpr (std::is_same_v<T, BlockStmt>) {
          begin_scope();
          compile_block_stmt(s);
          end_scope();
        } else if constexpr (std::is_same_v<T, WhileStmt>)
          compile_while_stmt(s);
        else if constexpr (std::is_same_v<T, ForStmt>)
          compile_for_stmt(s);
        else if constexpr (std::is_same_v<T, PrintStmt>)
          compile_print_stmt(s);
        else if constexpr (std::is_same_v<T, ReturnStmt>)
          compile_return_stmt(s);
        else if constexpr (std::is_same_v<T, AssertStmt>)
          compile_assert_stmt(s);
        else if constexpr (std::is_same_v<T, DeferStmt>)
          compile_defer_stmt(s);
        else if constexpr (std::is_same_v<T, GuardStmt>)
          compile_guard_stmt(s);
        else if constexpr (std::is_same_v<T, WithStmt>)
          compile_with_stmt(s);
        else if constexpr (std::is_same_v<T, RaiseStmt>)
          compile_raise_stmt(s);
        else if constexpr (std::is_same_v<T, TryStmt>)
          compile_try_stmt(s);
        else if constexpr (std::is_same_v<T, ImportStmt>)
          compile_import_stmt(s);
        // BreakStmt / ContinueStmt handled by loops; skip here
      },
      stmt->as);
}

void Compiler::compile_block_stmt(const BlockStmt &stmt) {
  sync_reg();
  for (const auto &d : stmt.declarations)
    compile_decl(d);
  sync_reg();
}

void Compiler::compile_if_stmt(const IfStmt &stmt) {
  compile_expr(stmt.condition);
  int cond_reg = current_reg - 1;
  int then_jump = emit_jump(OP_JUMP_IF_FALSE, 0);
  emit_byte(cond_reg, 0);
  free_reg();
  begin_scope();
  compile_block_stmt(*stmt.then_branch);
  end_scope();
  int else_jump = emit_jump(OP_JUMP, 0);
  patch_jump(then_jump);
  if (stmt.else_branch)
    compile_stmt(stmt.else_branch);
  patch_jump(else_jump);
}

void Compiler::compile_while_stmt(const WhileStmt &stmt) {
  int loop_start = (int)current->function->chunk.code.size();
  compile_expr(stmt.condition);
  int cond_reg = current_reg - 1;
  int exit_jump = emit_jump(OP_JUMP_IF_FALSE, 0);
  emit_byte(cond_reg, 0);
  free_reg();
  begin_scope();
  compile_block_stmt(*stmt.body);
  end_scope();
  emit_loop(loop_start, 0);
  patch_jump(exit_jump);
}

void Compiler::compile_for_stmt(const ForStmt &stmt) {
  // for var in iterable { body }
  // Compile to while loop via VM __iter / __next protocol
  compile_expr(stmt.iterable);
  int iter_reg = current_reg - 1;
  int loop_start = (int)current->function->chunk.code.size();

  // __next(iter_reg) -> next value or nil
  int val_reg = next_reg();
  emit_bytes(OP_LOAD_LOCAL, val_reg, stmt.var_name.loc.line);
  emit_byte(iter_reg, stmt.var_name.loc.line);

  int exit_jump = emit_jump(OP_JUMP_IF_NIL, stmt.var_name.loc.line);
  emit_byte(val_reg, stmt.var_name.loc.line);

  begin_scope();
  declare_variable(stmt.var_name);
  mark_initialized();
  if (stmt.body)
    compile_block_stmt(*stmt.body);
  end_scope();

  emit_loop(loop_start, stmt.var_name.loc.line);
  patch_jump(exit_jump);
  free_reg(); // val_reg
  free_reg(); // iter_reg
}

void Compiler::compile_print_stmt(const PrintStmt &stmt) {
  sync_reg();
  compile_expr(stmt.value);
  emit_bytes(OP_PRINT, current_reg - 1, stmt.keyword.loc.line);
  current_reg = (int)current->locals.size() + 1; // Comprehensive free
}

void Compiler::compile_return_stmt(const ReturnStmt &stmt) {
  // Flush defers before return
  for (int i = (int)current->defers.size() - 1; i >= 0; --i) {
    emit_byte(OP_CALL, stmt.keyword.loc.line);
    emit_byte(current->defers[i].reg, stmt.keyword.loc.line);
    emit_byte(0, stmt.keyword.loc.line);
    emit_byte(current->defers[i].reg, stmt.keyword.loc.line);
  }
  if (stmt.value) {
    compile_expr(stmt.value);
    int val_reg = current_reg - 1;
    emit_bytes(OP_RETURN, val_reg, stmt.keyword.loc.line);
    free_reg();
  } else {
    emit_return(stmt.keyword.loc.line);
  }
}

void Compiler::compile_assert_stmt(const AssertStmt &stmt) {
  if (strip_asserts)
    return; // elided in release
  compile_expr(stmt.condition);
  int cond_reg = current_reg - 1;
  emit_bytes(OP_ASSERT, cond_reg, 0);
  if (stmt.message) {
    compile_expr(stmt.message);
    emit_byte(current_reg - 1, 0);
    free_reg();
  } else {
    emit_byte(255, 0); // no message sentinel
  }
  free_reg();
}

void Compiler::compile_defer_stmt(const DeferStmt &stmt) {
  // Compile the expression early; store reg; register in defer stack
  compile_expr(stmt.expr);
  int r = current_reg - 1;
  current->defers.push_back({r});
  // Do NOT free reg -- must live until scope exit
}

void Compiler::compile_guard_stmt(const GuardStmt &stmt) {
  compile_expr(stmt.condition);
  int cond_reg = current_reg - 1;
  int fail_jump = emit_jump(OP_JUMP_IF_FALSE, 0);
  emit_byte(cond_reg, 0);
  free_reg();
  // Success path continues; else block is at fail_jump target
  int skip_jump = emit_jump(OP_JUMP, 0);
  patch_jump(fail_jump);
  if (stmt.else_body) {
    begin_scope();
    compile_block_stmt(*stmt.else_body);
    end_scope();
  }
  patch_jump(skip_jump);
  // Bind optional value (guard let x = ...)
  if (stmt.binding_name) {
    declare_variable(*stmt.binding_name);
    mark_initialized();
  }
}

void Compiler::compile_with_stmt(const WithStmt &stmt) {
  // Compile resource, call .enter(), bind name, run body, call .exit(nil)
  compile_expr(stmt.resource);
  int ctx_reg = current_reg - 1;
  emit_bytes(OP_WITH_ENTER, ctx_reg, 0);

  begin_scope();
  if (stmt.name) {
    declare_variable(*stmt.name);
    mark_initialized();
  }
  if (stmt.body)
    compile_block_stmt(*stmt.body);
  end_scope();

  emit_bytes(OP_WITH_EXIT, ctx_reg, 0);
  emit_byte(255, 0); // no active error
  free_reg();
}

void Compiler::compile_raise_stmt(const RaiseStmt &stmt) {
  compile_expr(stmt.value);
  int err_reg = current_reg - 1;
  if (stmt.cause) {
    compile_expr(stmt.cause);
    emit_bytes(OP_ERROR_CHAIN, err_reg, 0);
    emit_byte(current_reg - 1, 0);
    free_reg();
  }
  emit_bytes(OP_RAISE, err_reg, 0);
  free_reg();
}

void Compiler::compile_try_stmt(const TryStmt &stmt) {
  // Emit TRY_BEGIN with placeholder offset to handler
  int try_begin = emit_jump(OP_TRY_BEGIN, 0);
  if (stmt.try_body) {
    begin_scope();
    compile_block_stmt(*stmt.try_body);
    end_scope();
  }
  emit_byte(OP_TRY_END, 0);
  // Jump over catch blocks on normal exit
  int end_jump = emit_jump(OP_JUMP, 0);
  patch_jump(try_begin);

  for (const auto &c : stmt.catches) {
    // OP_CATCH dst_reg, type_const
    uint8_t dst_reg = 255;
    if (c.binding) {
      declare_variable(*c.binding, false, false,
                       true); // mutable exception binding
      mark_initialized();
      dst_reg = next_reg();
    }

    emit_bytes(OP_CATCH, dst_reg, 0);
    if (c.type_name)
      emit_byte(make_constant(
                    ObjValue(new ObjString(std::string(c.type_name->lexeme)))),
                0);
    else
      emit_byte(255, 0); // catch-all

    begin_scope();
    if (c.body)
      compile_block_stmt(*c.body);
    end_scope();
  }
  patch_jump(end_jump);

  if (stmt.finally_body) {
    emit_byte(OP_FINALLY, 0);
    begin_scope();
    compile_block_stmt(*stmt.finally_body);
    end_scope();
  }
}

void Compiler::compile_import_stmt(const ImportStmt &stmt) {
  // Build module name string constant
  std::string mod_path;
  for (size_t i = 0; i < stmt.path.size(); ++i) {
    if (i)
      mod_path += ".";
    std::string part = std::string(stmt.path[i].lexeme);
    if (part.size() >= 2 && part.front() == '"' && part.back() == '"') {
      part = part.substr(1, part.size() - 2);
    }
    mod_path += part;
  }
  uint8_t name_c = make_constant(ObjValue(new ObjString(mod_path)));
  int line = stmt.path.empty() ? 0 : stmt.path[0].loc.line;

  if (!stmt.names.empty()) {
    // import { X, Y } from module
    for (const auto &n : stmt.names) {
      uint8_t sym_c =
          make_constant(ObjValue(new ObjString(std::string(n.lexeme))));
      int reg = next_reg();
      emit_bytes(OP_IMPORT_FROM, reg, line);
      emit_byte(name_c, line);
      emit_byte(sym_c, line);
      uint8_t global =
          make_constant(ObjValue(new ObjString(std::string(n.lexeme))));
      emit_bytes(OP_DEFINE_GLOBAL, global, line);
      emit_byte(reg, line);
      free_reg();
    }
  } else {
    int reg = next_reg();
    emit_bytes(OP_IMPORT, reg, line);
    emit_byte(name_c, line);
    // Bind to alias or last path component
    std::string bind_name = stmt.alias ? std::string(stmt.alias->lexeme)
                                       : std::string(stmt.path.back().lexeme);
    uint8_t global = make_constant(ObjValue(new ObjString(bind_name)));
    emit_bytes(OP_DEFINE_GLOBAL, global, line);
    emit_byte(reg, line);
    free_reg();
  }
}

// =====================================================================
//  Expressions
// =====================================================================

void Compiler::compile_expr(const ExprPtr &expr) {
  // std::cerr << "COMPILE: Expr at reg " << current_reg << "\n";
  std::visit(
      [this](const auto &e) {
        using T = std::decay_t<decltype(e)>;
        if constexpr (std::is_same_v<T, LiteralExpr>)
          compile_literal(e);
        else if constexpr (std::is_same_v<T, VariableExpr>)
          compile_variable(e);
        else if constexpr (std::is_same_v<T, BinaryExpr>)
          compile_binary(e);
        else if constexpr (std::is_same_v<T, UnaryExpr>)
          compile_unary(e);
        else if constexpr (std::is_same_v<T, CallExpr>)
          compile_call(e);
        else if constexpr (std::is_same_v<T, GetExpr>)
          compile_get(e);
        else if constexpr (std::is_same_v<T, SetExpr>)
          compile_set(e);
        else if constexpr (std::is_same_v<T, OptionalGetExpr>)
          compile_optional_get(e);
        else if constexpr (std::is_same_v<T, OptionalIndexExpr>)
          compile_optional_index(e);
        else if constexpr (std::is_same_v<T, ListExpr>)
          compile_list(e);
        else if constexpr (std::is_same_v<T, MapExpr>)
          compile_map(e);
        else if constexpr (std::is_same_v<T, LogicalExpr>)
          compile_logical(e);
        else if constexpr (std::is_same_v<T, NullCoalesceExpr>)
          compile_null_coalesce(e);
        else if constexpr (std::is_same_v<T, PipeExpr>)
          compile_pipe(e);
        else if constexpr (std::is_same_v<T, IndexGetExpr>)
          compile_index_get(e);
        else if constexpr (std::is_same_v<T, IndexSetExpr>)
          compile_index_set(e);
        else if constexpr (std::is_same_v<T, IsExpr>)
          compile_is(e);
        else if constexpr (std::is_same_v<T, AwaitExpr>)
          compile_await(e);
        else if constexpr (std::is_same_v<T, LambdaExpr>)
          compile_lambda(e);
        else if constexpr (std::is_same_v<T, InterpolatedStringExpr>)
          compile_interpolated_string(e);
      },
      expr->as);
}

void Compiler::compile_interpolated_string(const InterpolatedStringExpr &expr) {
  // To build the final string, we'll keep adding parts to the first part
  bool first = true;
  int dst = next_reg(); // Dedicated register for the base string
  for (const auto &part : expr.parts) {
    if (part.expr) {
      compile_expr(part.expr);
      // Ensure it's a string (implicit call to to_string)
      // For now, we reuse OP_ADD which handles string + unknown
    } else {
      int tmp = next_reg();
      emit_constant(tmp, ObjValue(new ObjString(part.text)), 0);
    }

    if (!first) {
      int rhs = current_reg - 1;
      emit_byte(OP_ADD, 0);
      emit_byte(dst, 0); // result back to dst
      emit_byte(dst, 0); // lhs
      emit_byte(rhs, 0); // rhs
      free_reg();        // pop rhs (the one from compile_expr or tmp)
    } else {
      // First part: just load it into dst
      int src = current_reg - 1;
      if (src != dst) {
        emit_byte(OP_LOAD_LOCAL, 0);
        emit_byte(dst, 0);
        emit_byte(src, 0);
        free_reg();
      }
    }
    first = false;
  }
}

void Compiler::compile_literal(const LiteralExpr &expr) {
  int reg = next_reg();
  int line = expr.token.loc.line;
  switch (expr.token.type) {
  case TokenType::NUMBER: {
    double val = std::stod(std::string(expr.token.lexeme));
    emit_constant(reg, NumberValue(val), line);
    break;
  }
  case TokenType::STRING:
  case TokenType::TRIPLE_STRING:
  case TokenType::RAW_STRING: {
    // Strip outer quotes / triple-quotes
    std::string raw(expr.token.lexeme);
    std::string s;
    if (raw.size() >= 6 && raw.substr(0, 3) == "\"\"\"")
      s = raw.substr(3, raw.size() - 6);
    else if (raw.size() >= 2)
      s = raw.substr(1, raw.size() - 2);
    emit_constant(reg, ObjValue(new ObjString(s)), line);
    break;
  }
  case TokenType::REGEX: {
    int name_reg = next_reg();
    emit_constant(name_reg,
                  ObjValue(new ObjString(std::string(expr.token.lexeme))),
                  line);
    emit_bytes(OP_REGEX_MATCH, reg, line);
    emit_byte(name_reg, line);
    free_reg();
    break;
  }
  case TokenType::TRUE:
    emit_bytes(OP_TRUE, reg, line);
    break;
  case TokenType::FALSE:
    emit_bytes(OP_FALSE, reg, line);
    break;
  case TokenType::NIL:
    emit_bytes(OP_NIL, reg, line);
    break;
  default:
    break;
  }
}

void Compiler::compile_variable(const VariableExpr &expr) {
  int line = expr.name.loc.line;
  int reg = next_reg();
  int local_idx = -1;
  resolve_local(current, expr.name, local_idx);
  if (local_idx != -1) {
    emit_bytes(OP_LOAD_LOCAL, reg, line);
    emit_byte((uint8_t)local_idx, line);
  } else {
    uint8_t global =
        make_constant(ObjValue(new ObjString(std::string(expr.name.lexeme))));
    emit_bytes(OP_LOAD_GLOBAL, global, line);
    emit_byte(reg, line);
  }
}

void Compiler::compile_binary(const BinaryExpr &expr) {
  compile_expr(expr.left);
  int lhs = current_reg - 1;
  compile_expr(expr.right);
  int rhs = current_reg - 1;
  int line = expr.op.loc.line;
  uint8_t op;
  switch (expr.op.type) {
  case TokenType::PLUS:
    op = OP_ADD;
    break;
  case TokenType::MINUS:
    op = OP_SUBTRACT;
    break;
  case TokenType::STAR:
    op = OP_MULTIPLY;
    break;
  case TokenType::SLASH:
    op = OP_DIVIDE;
    break;
  case TokenType::MODULO:
    op = OP_MODULO;
    break;
  case TokenType::STAR_STAR:
    op = OP_POWER;
    break;
  case TokenType::EQUAL_EQUAL:
    op = OP_EQUAL;
    break;
  case TokenType::BANG_EQUAL:
    op = OP_EQUAL; // followed by NOT below
    emit_byte(op, line);
    emit_byte(lhs, line);
    emit_byte(lhs, line);
    emit_byte(rhs, line);
    emit_bytes(OP_NOT, lhs, line);
    current_reg = lhs + 1;
    return;
  case TokenType::GREATER:
    op = OP_GREATER;
    break;
  case TokenType::GREATER_EQUAL:
    op = OP_LESS; // a >= b == !(a < b)
    emit_byte(op, line);
    emit_byte(lhs, line);
    emit_byte(lhs, line);
    emit_byte(rhs, line);
    emit_bytes(OP_NOT, lhs, line);
    current_reg = lhs + 1;
    return;
  case TokenType::LESS:
    op = OP_LESS;
    break;
  case TokenType::LESS_EQUAL:
    op = OP_GREATER; // !(a > b)
    emit_byte(op, line);
    emit_byte(lhs, line);
    emit_byte(lhs, line);
    emit_byte(rhs, line);
    emit_bytes(OP_NOT, lhs, line);
    current_reg = lhs + 1;
    return;
  default:
    op = OP_ADD;
    break;
  }
  emit_byte(op, line);
  emit_byte(lhs, line);
  emit_byte(lhs, line);
  emit_byte(rhs, line);
  // Reclaim all temporary registers used by rhs. The result is now in lhs.
  current_reg = lhs + 1;
}

void Compiler::compile_unary(const UnaryExpr &expr) {
  compile_expr(expr.right);
  int reg = current_reg - 1;
  switch (expr.op.type) {
  case TokenType::MINUS:
    emit_bytes(OP_NEGATE, reg, expr.op.loc.line);
    emit_byte(reg, expr.op.loc.line);
    break;
  case TokenType::BANG:
    emit_bytes(OP_NOT, reg, expr.op.loc.line);
    emit_byte(reg, expr.op.loc.line);
    break;
  default:
    break;
  }
}

void Compiler::compile_logical(const LogicalExpr &expr) {
  compile_expr(expr.left);
  int lhs_reg = current_reg - 1;
  int line = expr.op.loc.line;
  if (expr.op.type == TokenType::OR_OR || expr.op.type == TokenType::OR) {
    int else_jump = emit_jump(OP_JUMP_IF_FALSE, line);
    emit_byte(lhs_reg, line);
    int end_jump = emit_jump(OP_JUMP, line);
    patch_jump(else_jump);
    free_reg();
    compile_expr(expr.right);
    int rhs = current_reg - 1;
    emit_bytes(OP_LOAD_LOCAL, lhs_reg, line);
    emit_byte(rhs, line);
    free_reg();
    patch_jump(end_jump);
  } else if (expr.op.type == TokenType::AND_AND ||
             expr.op.type == TokenType::AND) { // AND
    int end_jump = emit_jump(OP_JUMP_IF_FALSE, line);
    emit_byte(lhs_reg, line);
    free_reg();
    compile_expr(expr.right);
    int rhs = current_reg - 1;
    emit_bytes(OP_LOAD_LOCAL, lhs_reg, line);
    emit_byte(rhs, line);
    free_reg();
    patch_jump(end_jump);
  }
  current_reg++;
}

void Compiler::compile_call(const CallExpr &expr) {
  compile_expr(expr.callee);
  int callee_reg = current_reg - 1;
  int expected_arg_reg = callee_reg + 1;

  for (size_t i = 0; i < expr.args.size(); ++i) {
    const auto &arg = expr.args[i];

    // We want the result of this argument exactly at expected_arg_reg.
    // If the arg is a simple expression, it might use exactly that.
    int before_reg = current_reg;
    compile_expr(arg.value);
    int arg_result_reg = current_reg - 1;

    // If it took more registers to compute, or if it wasn't placed
    // sequentially, emit a move to pack it into expected_arg_reg.
    if (arg_result_reg != expected_arg_reg) {
      emit_bytes(OP_LOAD_LOCAL, expected_arg_reg, expr.paren.loc.line);
      emit_byte(arg_result_reg, expr.paren.loc.line);
    }

    if (arg.is_spread) {
      emit_bytes(OP_SPREAD, expected_arg_reg, expr.paren.loc.line);
    }

    // Free any intermediate registers used up by this argument evaluation
    // We only keep the packed expected_arg_reg.
    current_reg = before_reg;
    if (arg_result_reg >= expected_arg_reg) {
      current_reg = expected_arg_reg + 1;
    }
    expected_arg_reg++;
  }

  int line = expr.paren.loc.line;
  emit_byte(expr.is_tail_call ? OP_TAIL_CALL : OP_CALL, line);
  emit_byte(callee_reg, line);
  emit_byte((uint8_t)expr.args.size(), line);
  emit_byte(callee_reg, line);

  // Free the packed argument registers
  current_reg = callee_reg + 1;
}

void Compiler::compile_get(const GetExpr &expr) {
  compile_expr(expr.object);
  int obj_reg = current_reg - 1;
  int dst_reg = next_reg();
  uint8_t name_c =
      make_constant(ObjValue(new ObjString(std::string(expr.name.lexeme))));
  emit_bytes(OP_GET_PROPERTY, obj_reg, expr.name.loc.line);
  emit_byte(name_c, expr.name.loc.line);
  emit_byte(dst_reg, expr.name.loc.line);
}

void Compiler::compile_set(const SetExpr &expr) {
  compile_expr(expr.value);
  int val_reg = current_reg - 1;
  int line = expr.name.loc.line;
  if (expr.object) {
    compile_expr(expr.object);
    int obj_reg = current_reg - 1;
    uint8_t name_c =
        make_constant(ObjValue(new ObjString(std::string(expr.name.lexeme))));
    emit_bytes(OP_SET_PROPERTY, obj_reg, line);
    emit_byte(name_c, line);
    emit_byte(val_reg, line);
    free_reg();
  } else {
    int local_idx = -1;
    resolve_local(current, expr.name, local_idx);
    if (local_idx != -1) {
      if (!current->locals[local_idx].is_mutable) {
        std::cerr << "error: Cannot assign to immutable variable '"
                  << std::string(expr.name.lexeme)
                  << "'. Use 'var' for mutable bindings.\n";
      }
      emit_bytes(OP_STORE_LOCAL, (uint8_t)local_idx, line);
      emit_byte((uint8_t)val_reg, line);
    } else {
      uint8_t global =
          make_constant(ObjValue(new ObjString(std::string(expr.name.lexeme))));
      emit_bytes(OP_STORE_GLOBAL, global, line);
      emit_byte((uint8_t)val_reg, line);
    }
  }
}

void Compiler::compile_optional_get(const OptionalGetExpr &expr) {
  // obj?.name  ->  if obj is nil then nil else obj.name
  compile_expr(expr.object);
  int obj_reg = current_reg - 1;
  int nil_jump = emit_jump(OP_JUMP_IF_NIL, expr.name.loc.line);
  emit_byte(obj_reg, expr.name.loc.line);
  // Not nil: do normal get
  int dst = next_reg();
  uint8_t name_c =
      make_constant(ObjValue(new ObjString(std::string(expr.name.lexeme))));
  emit_bytes(OP_GET_PROPERTY, obj_reg, expr.name.loc.line);
  emit_byte(name_c, expr.name.loc.line);
  emit_byte(dst, expr.name.loc.line);
  int end_jump = emit_jump(OP_JUMP, expr.name.loc.line);
  patch_jump(nil_jump);
  emit_bytes(OP_NIL, dst, expr.name.loc.line); // nil result
  patch_jump(end_jump);
}

void Compiler::compile_optional_index(const OptionalIndexExpr &expr) {
  compile_expr(expr.object);
  int obj_reg = current_reg - 1;
  int nil_jump = emit_jump(OP_JUMP_IF_NIL, 0);
  emit_byte(obj_reg, 0);
  compile_expr(expr.index);
  int idx_reg = current_reg - 1;
  int dst = obj_reg;
  emit_bytes(OP_INDEX_GET, obj_reg, 0);
  emit_byte(idx_reg, 0);
  emit_byte(dst, 0);
  free_reg();
  int end_jump = emit_jump(OP_JUMP, 0);
  patch_jump(nil_jump);
  emit_bytes(OP_NIL, dst, 0);
  patch_jump(end_jump);
}

void Compiler::compile_list(const ListExpr &expr) {
  int reg = next_reg();
  int count = 0;
  for (const auto &el : expr.elements) {
    compile_expr(el.value);
    if (el.is_spread)
      emit_bytes(OP_SPREAD, current_reg - 1, 0);
    count++;
  }
  emit_bytes(OP_BUILD_LIST, reg, 0);
  emit_byte((uint8_t)count, 0);
  for (int i = 0; i < count; ++i)
    free_reg();
}

void Compiler::compile_map(const MapExpr &expr) {
  int reg = next_reg();
  int count = 0;
  for (const auto &entry : expr.entries) {
    compile_expr(entry.first);
    compile_expr(entry.second);
    count++;
  }
  emit_bytes(OP_BUILD_MAP, reg, 0);
  emit_byte((uint8_t)count, 0);
  for (int i = 0; i < count * 2; ++i)
    free_reg();
}

void Compiler::compile_null_coalesce(const NullCoalesceExpr &expr) {
  compile_expr(expr.left);
  int lhs = current_reg - 1;
  int nil_jump = emit_jump(OP_JUMP_IF_NIL, 0);
  emit_byte(lhs, 0);
  // Not nil -- already in lhs, skip rhs
  int end_jump = emit_jump(OP_JUMP, 0);
  patch_jump(nil_jump);
  free_reg();
  compile_expr(expr.right);
  // rhs is now in lhs position
  int rhs = current_reg - 1;
  if (rhs != lhs) {
    emit_bytes(OP_LOAD_LOCAL, lhs, 0);
    emit_byte(rhs, 0);
    free_reg();
  }
  patch_jump(end_jump);
}

void Compiler::compile_pipe(const PipeExpr &expr) {
  // a |> f  is already rewritten by parser to CallExpr(f, [a])
  // This is a fallback in case it wasn't
  compile_expr(expr.left);
  compile_expr(expr.right);
  int fn_reg = current_reg - 1;
  int arg_reg = current_reg - 2;
  emit_bytes(OP_CALL, fn_reg, 0);
  emit_byte(1, 0);
  emit_byte(arg_reg, 0);
  free_reg();
}

void Compiler::compile_index_get(const IndexGetExpr &expr) {
  compile_expr(expr.object);
  int obj = current_reg - 1;
  compile_expr(expr.index);
  int idx = current_reg - 1;
  int dst = obj;
  emit_bytes(OP_INDEX_GET, obj, 0);
  emit_byte(idx, 0);
  emit_byte(dst, 0);
  free_reg();
}

void Compiler::compile_index_set(const IndexSetExpr &expr) {
  compile_expr(expr.object);
  int obj = current_reg - 1;
  compile_expr(expr.index);
  int idx = current_reg - 1;
  compile_expr(expr.value);
  int val = current_reg - 1;
  emit_bytes(OP_INDEX_SET, obj, 0);
  emit_byte(idx, 0);
  emit_byte(val, 0);
  free_reg();
  free_reg();
  free_reg();
}

void Compiler::compile_is(const IsExpr &expr) {
  compile_expr(expr.object);
  int obj = current_reg - 1;
  uint8_t type_c = make_constant(
      ObjValue(new ObjString(std::string(expr.type_name.lexeme))));
  emit_bytes(OP_INTERFACE_CHECK, obj, expr.type_name.loc.line);
  emit_byte(type_c, expr.type_name.loc.line);
}

void Compiler::compile_await(const AwaitExpr &expr) {
  compile_expr(expr.value);
  // In MVP, await is a no-op (cooperative scheduler yields at IO boundaries)
}

void Compiler::compile_lambda(const LambdaExpr &expr) {
  // Anonymous fn -- synthetic name
  ObjFunction *func = new ObjFunction(new ObjString("<lambda>"));
  func->arity = 0;
  for (size_t i = 0; i < expr.params.size(); ++i)
    if (!expr.is_rest[i])
      func->arity++;

  CompilerState state(current, func);
  CompilerState *enc = current;
  int enc_reg = current_reg;
  current = &state;
  current_reg = 0;
  next_reg();
  begin_scope();

  for (size_t i = 0; i < expr.params.size(); ++i) {
    next_reg();
    declare_variable(expr.params[i]);
    mark_initialized();
  }
  if (expr.body) {
    for (const auto &d : *expr.body)
      compile_decl(d);
  }
  emit_return(0);
  current = enc;
  current_reg = enc_reg;

  int dst = next_reg();
  emit_bytes(OP_CLOSURE, dst, 0);
  emit_byte(make_constant(ObjValue(func)), 0);
}

} // namespace lumen
