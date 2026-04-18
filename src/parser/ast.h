#pragma once

#include "../lexer/token.h"
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace lumen {

// Forward declarations
struct Expr;
struct Stmt;
struct Decl;

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using DeclPtr = std::unique_ptr<Decl>;

// ============================================================
//  Expressions
// ============================================================

struct LiteralExpr {
  Token token; // NUMBER, STRING, TRUE, FALSE, NIL, REGEX, TRIPLE_STRING,
               // RAW_STRING
};

struct VariableExpr {
  Token name;
};

struct BinaryExpr {
  ExprPtr left;
  Token op;
  ExprPtr right;
};

struct UnaryExpr {
  Token op;
  ExprPtr right;
};

// Named argument: f(port=443, tls=true)
struct Argument {
  std::optional<Token> name; // set if keyword arg
  ExprPtr value;
  bool is_spread = false; // ...expr
};

struct CallExpr {
  ExprPtr callee;
  Token paren;
  std::vector<Argument> args;
  bool is_tail_call = false; // Tagged by TailCallFixer
};

struct GetExpr {
  ExprPtr object;
  Token name;
};

struct SetExpr {
  ExprPtr object;
  Token name;
  ExprPtr value;
};

// Optional chaining: obj?.member
struct OptionalGetExpr {
  ExprPtr object;
  Token name;
};

// Optional index: obj?.[key]
struct OptionalIndexExpr {
  ExprPtr object;
  ExprPtr index;
};

struct ListExpr {
  std::vector<Argument> elements; // Argument so each can be spread
};

struct MapExpr {
  std::vector<std::pair<ExprPtr, ExprPtr>> entries;
  bool has_spread = false;             // { ...other, key: val }
  std::vector<ExprPtr> spread_sources; // additional spreads
};

struct LogicalExpr {
  ExprPtr left;
  Token op;
  ExprPtr right;
};

// a ?? b
struct NullCoalesceExpr {
  ExprPtr left;
  ExprPtr right;
};

// a |> f
struct PipeExpr {
  ExprPtr left;
  ExprPtr right;
};

// obj[key]
struct IndexGetExpr {
  ExprPtr object;
  ExprPtr index;
};

// obj[key] = val
struct IndexSetExpr {
  ExprPtr object;
  ExprPtr index;
  ExprPtr value;
};

// expr is Type
struct IsExpr {
  ExprPtr object;
  Token type_name;
};

// await expr
struct AwaitExpr {
  ExprPtr value;
};

// fn(x) { ... } -- anonymous lambda
struct LambdaExpr {
  std::vector<Token> params;
  std::vector<bool> is_rest; // which param is ...rest
  std::unique_ptr<std::vector<DeclPtr>> body;
};

struct InterpolatedStringExpr {
  struct Part {
    std::string text;
    ExprPtr expr; // if non-null, this is an {expr} part
  };
  std::vector<Part> parts;
};

struct Expr {
  std::variant<LiteralExpr, VariableExpr, BinaryExpr, UnaryExpr, CallExpr,
               GetExpr, SetExpr, OptionalGetExpr, OptionalIndexExpr, ListExpr,
               MapExpr, LogicalExpr, NullCoalesceExpr, PipeExpr, IndexGetExpr,
               IndexSetExpr, IsExpr, AwaitExpr, LambdaExpr,
               InterpolatedStringExpr>
      as;
};

// ============================================================
//  Statements
// ============================================================

struct BlockStmt;

struct ExprStmt {
  ExprPtr expr;
};

struct IfStmt {
  ExprPtr condition;
  std::unique_ptr<BlockStmt> then_branch;
  std::unique_ptr<Stmt> else_branch;
};

struct WhileStmt {
  ExprPtr condition;
  std::unique_ptr<BlockStmt> body;
};

struct ForStmt {
  Token var_name;
  ExprPtr iterable;
  std::unique_ptr<BlockStmt> body;
};

struct ReturnStmt {
  Token keyword;
  ExprPtr value;
};

struct BreakStmt {
  Token keyword;
};
struct ContinueStmt {
  Token keyword;
};
struct PrintStmt {
  Token keyword;
  ExprPtr value;
};

struct BlockStmt {
  std::vector<DeclPtr> declarations;
};

// assert cond, msg
struct AssertStmt {
  ExprPtr condition;
  ExprPtr message; // optional
  bool is_static = false;
};

// defer f()
struct DeferStmt {
  ExprPtr expr;
};

// guard cond else { ... }
struct GuardStmt {
  ExprPtr condition;
  std::optional<Token> binding_name; // guard let x = expr else
  std::unique_ptr<BlockStmt> else_body;
};

// with expr as name { }
struct WithStmt {
  ExprPtr resource;
  std::optional<Token> name;
  std::unique_ptr<BlockStmt> body;
};

// raise ErrorType(msg, cause=e)
struct RaiseStmt {
  ExprPtr value;
  ExprPtr cause; // optional cause
};

// try { } catch E as e { } finally { }
struct CatchClause {
  std::optional<Token> type_name; // catch-all if absent
  std::optional<Token> binding;
  std::unique_ptr<BlockStmt> body;
};

struct TryStmt {
  std::unique_ptr<BlockStmt> try_body;
  std::vector<CatchClause> catches;
  std::unique_ptr<BlockStmt> finally_body;
};

// import module
struct ImportStmt {
  std::vector<Token> path;    // ["http"] or ["pixel_web", "Router"]
  std::optional<Token> alias; // import http as h
  std::vector<Token> names;   // import { sha256, argon2id }
  bool import_all = false;    // import * from math
  bool is_dynamic = false;    // import.dynamic("crypto")
};

struct Stmt {
  std::variant<ExprStmt, IfStmt, WhileStmt, ForStmt, ReturnStmt, BreakStmt,
               ContinueStmt, PrintStmt, BlockStmt, AssertStmt, DeferStmt,
               GuardStmt, WithStmt, RaiseStmt, TryStmt, ImportStmt>
      as;
};

// ============================================================
//  Declarations
// ============================================================

// let / const / val  (const + val differ only in flags)
struct LetDecl {
  Token name;
  ExprPtr initializer;
  bool is_const = false;
  bool is_val = false;
  bool is_mutable = false; // var X = ...
};

// Default parameter
struct Param {
  Token name;
  std::optional<Token> type_annotation;
  ExprPtr default_value;     // nullptr if required
  bool is_rest = false;      // ...rest
  bool keyword_only = false; // after bare *
};

struct FnDecl {
  Token name;
  std::vector<Param> params;
  std::unique_ptr<BlockStmt> body;
  bool is_async = false;
  bool is_abstract = false;
  bool is_static = false;
  bool is_classmethod = false;
  std::optional<Token> decorator; // @property, @X.setter, etc.
  std::optional<Token> return_type;
};

struct ClassDecl {
  Token name;
  std::vector<VariableExpr> superclasses; // D : B, C
  std::vector<std::unique_ptr<FnDecl>> methods;
  bool is_abstract = false;
};

// interface Drawable { fn draw(); fn bbox() -> Map }
struct InterfaceDecl {
  Token name;
  std::vector<std::unique_ptr<FnDecl>>
      methods; // bodies ignored; only signatures
};

struct Decl {
  std::variant<LetDecl, FnDecl, ClassDecl, InterfaceDecl, StmtPtr> as;
};

} // namespace lumen
