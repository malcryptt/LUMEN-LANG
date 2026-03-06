#pragma once

#include "../lexer/token.h"
#include <string>
#include <vector>
#include <memory>
#include <optional>
#include <variant>

namespace lumen {

// Forward declarations
struct Expr;
struct Stmt;
struct Decl;

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using DeclPtr = std::unique_ptr<Decl>;

// --- Expressions ---

struct LiteralExpr {
    // Value represents the literal, which could be handled better later with specific types
    // For AST we can just hold the Token for now or a variant of primitive types.
    Token token;
    // std::variant<std::monostate, bool, double, std::string> value;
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

struct CallExpr {
    ExprPtr callee;
    Token paren; // For location tracking
    std::vector<ExprPtr> args;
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

struct ListExpr {
    std::vector<ExprPtr> elements;
};

struct MapExpr {
    std::vector<std::pair<ExprPtr, ExprPtr>> entries;
};

struct LogicalExpr {
    ExprPtr left;
    Token op;
    ExprPtr right;
};

struct Expr {
    std::variant<
        LiteralExpr,
        VariableExpr,
        BinaryExpr,
        UnaryExpr,
        CallExpr,
        GetExpr,
        SetExpr,
        ListExpr,
        MapExpr,
        LogicalExpr
    > as;
};

// --- Statements ---

struct BlockStmt;

struct ExprStmt {
    ExprPtr expr;
};

struct IfStmt {
    ExprPtr condition;
    std::unique_ptr<BlockStmt> then_branch;
    std::unique_ptr<Stmt> else_branch; // Can be BlockStmt or IfStmt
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
    ExprPtr value; // null if no return value
};

struct BreakStmt {
    Token keyword;
};

struct ContinueStmt {
    Token keyword;
};

struct PrintStmt {
    ExprPtr value;
};

struct BlockStmt {
    std::vector<DeclPtr> declarations;
};

struct Stmt {
    std::variant<
        ExprStmt,
        IfStmt,
        WhileStmt,
        ForStmt,
        ReturnStmt,
        BreakStmt,
        ContinueStmt,
        PrintStmt,
        BlockStmt
    > as;
};

// --- Declarations ---

struct LetDecl {
    Token name;
    ExprPtr initializer;
};

struct FnDecl {
    Token name;
    std::vector<Token> params;
    std::unique_ptr<BlockStmt> body;
};

struct ClassDecl {
    Token name;
    std::optional<VariableExpr> superclass;
    std::vector<std::unique_ptr<FnDecl>> methods;
};

struct Decl {
    std::variant<
        LetDecl,
        FnDecl,
        ClassDecl,
        StmtPtr // A statement is also a declaration (e.g. an expression statement or if statement)
    > as;
};

} // namespace lumen
