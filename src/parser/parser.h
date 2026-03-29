#pragma once

#include "../lexer/lexer.h"
#include "ast.h"
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace lumen {

class ParseError : public std::runtime_error {
public:
  Location loc;
  explicit ParseError(const std::string &msg, Location loc)
      : std::runtime_error(msg), loc(loc) {}
};

class Parser {
public:
  explicit Parser(const std::vector<Token> &tokens);
  std::vector<DeclPtr> parse();
  bool has_error() const { return !errors.empty(); }
  const std::vector<ParseError> &get_errors() const { return errors; }

private:
  std::vector<Token> tokens;
  int current;
  std::vector<ParseError> errors;

  // ---- helpers ----
  Token peek() const;
  Token previous() const;
  bool is_at_end() const;
  bool check(TokenType type) const;
  Token advance();
  bool match(const std::vector<TokenType> &types);
  Token consume(TokenType type, const std::string &message);
  void error(Token token, const std::string &message);
  void synchronize();

  // ---- declarations ----
  DeclPtr declaration();
  DeclPtr class_declaration(bool is_abstract);
  DeclPtr interface_declaration();
  DeclPtr fn_declaration(const std::string &kind, bool is_abstract = false,
                         bool is_static = false, bool is_classmethod = false,
                         std::optional<Token> decorator = std::nullopt);
  DeclPtr let_declaration(bool is_const, bool is_val, bool is_mutable);
  DeclPtr import_declaration();

  // ---- statements ----
  DeclPtr statement();
  DeclPtr for_statement();
  DeclPtr if_statement();
  DeclPtr print_statement();
  DeclPtr return_statement();
  DeclPtr while_statement();
  DeclPtr assert_statement(bool is_static);
  DeclPtr defer_statement();
  DeclPtr guard_statement();
  DeclPtr with_statement();
  DeclPtr raise_statement();
  DeclPtr try_statement();
  std::unique_ptr<BlockStmt> block();
  DeclPtr expression_statement();

  // ---- expressions (precedence climbing) ----
  ExprPtr expression();
  ExprPtr assignment();
  ExprPtr pipe_expr();     // |>
  ExprPtr null_coalesce(); // ??
  ExprPtr logic_or();
  ExprPtr logic_and();
  ExprPtr equality();
  ExprPtr comparison();
  ExprPtr is_check(); // expr is Type
  ExprPtr term();
  ExprPtr factor();
  ExprPtr power(); // **
  ExprPtr unary();
  ExprPtr call();
  ExprPtr finish_call(ExprPtr callee);
  ExprPtr primary();

  // ---- helper for parameters ----
  std::vector<Param> parse_params();
  std::vector<Argument> parse_args();
};

} // namespace lumen
