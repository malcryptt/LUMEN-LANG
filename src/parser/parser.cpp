#include "parser.h"
#include <iostream>

namespace lumen {

Parser::Parser(const std::vector<Token> &tokens) : tokens(tokens), current(0) {}

// =====================================================================
//  Core Helpers
// =====================================================================

Token Parser::peek() const { return tokens[current]; }
Token Parser::previous() const { return tokens[current - 1]; }
bool Parser::is_at_end() const { return peek().type == TokenType::_EOF; }
bool Parser::check(TokenType t) const {
  return !is_at_end() && peek().type == t;
}

Token Parser::advance() {
  if (!is_at_end())
    current++;
  return previous();
}

bool Parser::match(const std::vector<TokenType> &types) {
  for (TokenType t : types) {
    if (check(t)) {
      advance();
      return true;
    }
  }
  return false;
}

Token Parser::consume(TokenType type, const std::string &msg) {
  if (check(type))
    return advance();
  error(peek(), msg);
  throw ParseError(msg, peek().loc);
}

void Parser::error(Token token, const std::string &msg) {
  errors.emplace_back(msg, token.loc);
  std::cerr << "error: " << msg << "\n"
            << "  --> " << token.loc.line << ":" << token.loc.column << "\n";
}

void Parser::synchronize() {
  advance();
  while (!is_at_end()) {
    if (previous().type == TokenType::SEMICOLON)
      return;
    switch (peek().type) {
    case TokenType::CLASS:
    case TokenType::FN:
    case TokenType::LET:
    case TokenType::CONST:
    case TokenType::VAL:
    case TokenType::FOR:
    case TokenType::IF:
    case TokenType::WHILE:
    case TokenType::PRINT:
    case TokenType::RETURN:
    case TokenType::INTERFACE:
    case TokenType::ABSTRACT:
    case TokenType::TRY:
    case TokenType::RAISE:
      return;
    default:
      break;
    }
    advance();
  }
}

// =====================================================================
//  Parse Entry
// =====================================================================

std::vector<DeclPtr> Parser::parse() {
  std::vector<DeclPtr> decls;
  while (!is_at_end()) {
    try {
      decls.push_back(declaration());
    } catch (ParseError &) {
      synchronize();
    }
  }
  return decls;
}

// =====================================================================
//  Declarations
// =====================================================================

DeclPtr Parser::declaration() {
  // Decorators: @property, @classmethod, @staticmethod, @X.setter
  std::optional<Token> decorator;
  bool is_static = false;
  bool is_classmethod = false;
  bool is_abstract = false;

  if (match({TokenType::AT})) {
    decorator =
        consume(TokenType::IDENTIFIER, "Expect decorator name after '@'.");
    // allow e.g. @celsius.setter
    if (match({TokenType::DOT})) {
      consume(TokenType::IDENTIFIER, "Expect decorator sub-name.");
    }
  }

  if (match({TokenType::ABSTRACT}))
    is_abstract = true;
  if (decorator && std::string(decorator->lexeme) == "staticmethod")
    is_static = true;
  if (decorator && std::string(decorator->lexeme) == "classmethod")
    is_classmethod = true;

  if (match({TokenType::CLASS}))
    return class_declaration(is_abstract);
  if (match({TokenType::INTERFACE}))
    return interface_declaration();
  if (match({TokenType::FN}))
    return fn_declaration("function", is_abstract, is_static, is_classmethod,
                          decorator);
  if (match({TokenType::LET}))
    return let_declaration(false, false, false); // immutable
  if (match({TokenType::CONST}))
    return let_declaration(true, false, false);
  if (match({TokenType::VAL}))
    return let_declaration(false, true, false);
  if (match({TokenType::VAR}))
    return let_declaration(false, false, true); // mutable
  if (match({TokenType::IMPORT}))
    return import_declaration();

  return statement();
}

// ---- class ----
DeclPtr Parser::class_declaration(bool is_abstract) {
  Token name = consume(TokenType::IDENTIFIER, "Expect class name.");

  std::vector<VariableExpr> superclasses;
  if (match({TokenType::COLON})) {
    do {
      Token sc = consume(TokenType::IDENTIFIER, "Expect superclass name.");
      superclasses.push_back(VariableExpr{sc});
    } while (match({TokenType::COMMA}));
  }

  consume(TokenType::LEFT_BRACE, "Expect '{' before class body.");

  std::vector<std::unique_ptr<FnDecl>> methods;
  while (!check(TokenType::RIGHT_BRACE) && !is_at_end()) {
    bool method_static = false, method_classmethod = false;
    bool method_abstract = false;
    std::optional<Token> method_decorator;

    if (match({TokenType::AT})) {
      method_decorator =
          consume(TokenType::IDENTIFIER, "Expect decorator name.");
      if (match({TokenType::DOT}))
        consume(TokenType::IDENTIFIER, "Expect sub-name.");
    }
    if (match({TokenType::ABSTRACT}))
      method_abstract = true;
    if (method_decorator) {
      auto s = std::string(method_decorator->lexeme);
      if (s == "staticmethod")
        method_static = true;
      if (s == "classmethod")
        method_classmethod = true;
    }
    consume(TokenType::FN, "Expect 'fn' for class method.");
    DeclPtr d = fn_declaration("method", method_abstract, method_static,
                               method_classmethod, method_decorator);
    if (std::holds_alternative<FnDecl>(d->as))
      methods.push_back(
          std::make_unique<FnDecl>(std::get<FnDecl>(std::move(d->as))));
  }
  consume(TokenType::RIGHT_BRACE, "Expect '}' after class body.");

  return std::make_unique<Decl>(Decl{ClassDecl{
      name, std::move(superclasses), std::move(methods), is_abstract}});
}

// ---- interface ----
DeclPtr Parser::interface_declaration() {
  Token name = consume(TokenType::IDENTIFIER, "Expect interface name.");
  consume(TokenType::LEFT_BRACE, "Expect '{' before interface body.");

  std::vector<std::unique_ptr<FnDecl>> methods;
  while (!check(TokenType::RIGHT_BRACE) && !is_at_end()) {
    consume(TokenType::FN, "Expect 'fn' in interface.");
    DeclPtr d = fn_declaration("interface method", true);
    if (std::holds_alternative<FnDecl>(d->as))
      methods.push_back(
          std::make_unique<FnDecl>(std::get<FnDecl>(std::move(d->as))));
  }
  consume(TokenType::RIGHT_BRACE, "Expect '}' after interface.");

  return std::make_unique<Decl>(Decl{InterfaceDecl{name, std::move(methods)}});
}

// ---- fn / method  (with default params, named params, * separator, ..rest)
// ----
std::vector<Param> Parser::parse_params() {
  std::vector<Param> params;
  bool keyword_only = false;

  if (!check(TokenType::RIGHT_PAREN)) {
    do {
      if (params.size() >= 255)
        error(peek(), "Too many parameters.");

      // Bare * separator: fn f(a, *, b=1)
      if (match({TokenType::STAR})) {
        keyword_only = true;
        continue;
      }

      bool is_rest = match({TokenType::DOT_DOT_DOT});
      Token pname = consume(TokenType::IDENTIFIER, "Expect parameter name.");
      std::optional<Token> ptype;
      if (match({TokenType::COLON}))
        ptype = consume(TokenType::IDENTIFIER, "Expect parameter type.");

      ExprPtr defval;
      if (match({TokenType::EQUAL}))
        defval = expression();

      params.push_back(Param{pname, std::move(ptype), std::move(defval),
                             is_rest, keyword_only});
    } while (match({TokenType::COMMA}));
  }
  return params;
}

DeclPtr Parser::fn_declaration(const std::string &kind, bool is_abstract,
                               bool is_static, bool is_classmethod,
                               std::optional<Token> decorator) {
  Token name = consume(TokenType::IDENTIFIER, "Expect " + kind + " name.");
  consume(TokenType::LEFT_PAREN, "Expect '(' after " + kind + " name.");
  auto params = parse_params();
  consume(TokenType::RIGHT_PAREN, "Expect ')' after parameters.");

  // Optional return type annotation: -> Type
  std::optional<Token> return_type;
  if (match({TokenType::ARROW}))
    return_type = consume(TokenType::IDENTIFIER, "Expect return type.");

  // Abstract methods may omit the body
  std::unique_ptr<BlockStmt> body;
  if (!is_abstract || check(TokenType::LEFT_BRACE)) {
    consume(TokenType::LEFT_BRACE, "Expect '{' before " + kind + " body.");
    body = block();
  }

  FnDecl fn{name,           std::move(params), std::move(body),
            false,          is_abstract,       is_static,
            is_classmethod, decorator,         return_type};
  return std::make_unique<Decl>(Decl{std::move(fn)});
}

// ---- let / const / val / var ----
DeclPtr Parser::let_declaration(bool is_const, bool is_val, bool is_mutable) {
  Token name = consume(TokenType::IDENTIFIER, "Expect variable name.");
  std::optional<Token> type;
  if (match({TokenType::COLON}))
    type = consume(TokenType::IDENTIFIER, "Expect variable type.");

  ExprPtr init;
  if (match({TokenType::EQUAL}))
    init = expression();
  match({TokenType::SEMICOLON});
  LetDecl decl{name, std::move(init), is_const, is_val, is_mutable};
  return std::make_unique<Decl>(Decl{std::move(decl)});
}

// ---- import ----
DeclPtr Parser::import_declaration() {
  // import module
  // import module as alias
  // import { X, Y } from module
  // import * from module
  ImportStmt stmt;

  if (match({TokenType::LEFT_BRACE})) {
    // named imports
    do {
      stmt.names.push_back(consume(TokenType::IDENTIFIER, "Expect name."));
    } while (match({TokenType::COMMA}));
    consume(TokenType::RIGHT_BRACE, "Expect '}'.");
    consume(TokenType::FROM, "Expect 'from'.");
    if (check(TokenType::STRING)) {
      stmt.path.push_back(advance());
    } else {
      stmt.path.push_back(
          consume(TokenType::IDENTIFIER, "Expect module name."));
    }
  } else if (match({TokenType::STAR})) {
    stmt.import_all = true;
    consume(TokenType::FROM, "Expect 'from'.");
    if (check(TokenType::STRING)) {
      stmt.path.push_back(advance());
    } else {
      stmt.path.push_back(
          consume(TokenType::IDENTIFIER, "Expect module name."));
    }
  } else {
    // import module.submodule as alias
    if (check(TokenType::STRING)) {
      stmt.path.push_back(advance());
    } else {
      stmt.path.push_back(
          consume(TokenType::IDENTIFIER, "Expect module path."));
    }
    while (match({TokenType::DOT}))
      stmt.path.push_back(
          consume(TokenType::IDENTIFIER, "Expect module name."));
    if (match({TokenType::AS}))
      stmt.alias = consume(TokenType::IDENTIFIER, "Expect alias.");
  }

  match({TokenType::SEMICOLON});
  auto s = std::make_unique<Stmt>(Stmt{std::move(stmt)});
  return std::make_unique<Decl>(Decl{std::move(s)});
}

// =====================================================================
//  Statements
// =====================================================================

DeclPtr Parser::statement() {
  if (match({TokenType::FOR}))
    return for_statement();
  if (match({TokenType::IF}))
    return if_statement();
  if (match({TokenType::PRINT}))
    return print_statement();
  if (match({TokenType::RETURN}))
    return return_statement();
  if (match({TokenType::WHILE}))
    return while_statement();
  if (match({TokenType::DEFER}))
    return defer_statement();
  if (match({TokenType::GUARD}))
    return guard_statement();
  if (match({TokenType::WITH}))
    return with_statement();
  if (match({TokenType::RAISE}))
    return raise_statement();
  if (match({TokenType::TRY}))
    return try_statement();

  // assert / static_assert via identifier check (since assert isn't a keyword
  // token)
  if (check(TokenType::IDENTIFIER) &&
      (std::string(peek().lexeme) == "assert" ||
       std::string(peek().lexeme) == "static_assert")) {
    bool is_static = std::string(peek().lexeme) == "static_assert";
    advance();
    return assert_statement(is_static);
  }

  if (match({TokenType::BREAK})) {
    Token kw = previous();
    match({TokenType::SEMICOLON});
    return std::make_unique<Decl>(
        Decl{std::make_unique<Stmt>(Stmt{BreakStmt{kw}})});
  }
  if (match({TokenType::CONTINUE})) {
    Token kw = previous();
    match({TokenType::SEMICOLON});
    return std::make_unique<Decl>(
        Decl{std::make_unique<Stmt>(Stmt{ContinueStmt{kw}})});
  }
  if (match({TokenType::LEFT_BRACE})) {
    return std::make_unique<Decl>(
        Decl{std::make_unique<Stmt>(Stmt{std::move(*block())})});
  }

  return expression_statement();
}

DeclPtr Parser::print_statement() {
  Token keyword = previous();
  ExprPtr value = expression();
  match({TokenType::SEMICOLON});
  return std::make_unique<Decl>(
      Decl{std::make_unique<Stmt>(Stmt{PrintStmt{keyword, std::move(value)}})});
}

DeclPtr Parser::for_statement() {
  Token var = consume(TokenType::IDENTIFIER, "Expect variable after 'for'.");
  consume(TokenType::IN, "Expect 'in' after for variable.");
  ExprPtr iter = expression();
  consume(TokenType::LEFT_BRACE, "Expect '{'.");
  auto body = block();
  return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(
      Stmt{ForStmt{var, std::move(iter), std::move(body)}})});
}

DeclPtr Parser::if_statement() {
  ExprPtr cond = expression();
  consume(TokenType::LEFT_BRACE, "Expect '{'.");
  auto then_b = block();
  std::unique_ptr<Stmt> else_b;
  if (match({TokenType::ELSE})) {
    if (match({TokenType::IF})) {
      auto ei = if_statement();
      if (std::holds_alternative<StmtPtr>(ei->as))
        else_b = std::move(std::get<StmtPtr>(ei->as));
    } else {
      consume(TokenType::LEFT_BRACE, "Expect '{'.");
      else_b = std::make_unique<Stmt>(Stmt{std::move(*block())});
    }
  }
  return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(
      Stmt{IfStmt{std::move(cond), std::move(then_b), std::move(else_b)}})});
}

DeclPtr Parser::return_statement() {
  Token kw = previous();
  ExprPtr val;
  if (!check(TokenType::RIGHT_BRACE) && !check(TokenType::SEMICOLON) &&
      !is_at_end()) {
    try {
      val = expression();
    } catch (...) {
    }
  }
  match({TokenType::SEMICOLON});
  return std::make_unique<Decl>(
      Decl{std::make_unique<Stmt>(Stmt{ReturnStmt{kw, std::move(val)}})});
}

DeclPtr Parser::while_statement() {
  ExprPtr cond = expression();
  consume(TokenType::LEFT_BRACE, "Expect '{'.");
  auto body = block();
  return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(
      Stmt{WhileStmt{std::move(cond), std::move(body)}})});
}

DeclPtr Parser::assert_statement(bool is_static) {
  ExprPtr cond = expression();
  ExprPtr msg;
  if (match({TokenType::COMMA}))
    msg = expression();
  match({TokenType::SEMICOLON});
  auto s = std::make_unique<Stmt>(
      Stmt{AssertStmt{std::move(cond), std::move(msg), is_static}});
  return std::make_unique<Decl>(Decl{std::move(s)});
}

DeclPtr Parser::defer_statement() {
  ExprPtr expr = expression();
  match({TokenType::SEMICOLON});
  auto s = std::make_unique<Stmt>(Stmt{DeferStmt{std::move(expr)}});
  return std::make_unique<Decl>(Decl{std::move(s)});
}

DeclPtr Parser::guard_statement() {
  // guard cond else { ... }
  // guard let x = expr else { ... }
  std::optional<Token> binding;
  ExprPtr cond;

  if (match({TokenType::LET})) {
    binding = consume(TokenType::IDENTIFIER, "Expect binding name.");
    consume(TokenType::EQUAL, "Expect '='.");
    cond = expression();
  } else {
    cond = expression();
  }

  consume(TokenType::ELSE, "Expect 'else' after guard condition.");
  consume(TokenType::LEFT_BRACE, "Expect '{'.");
  auto else_b = block();
  GuardStmt gs{std::move(cond), binding, std::move(else_b)};
  return std::make_unique<Decl>(
      Decl{std::make_unique<Stmt>(Stmt{std::move(gs)})});
}

DeclPtr Parser::with_statement() {
  // with expr as name { }
  ExprPtr resource = expression();
  std::optional<Token> name;
  if (match({TokenType::AS}))
    name = consume(TokenType::IDENTIFIER, "Expect binding name.");
  consume(TokenType::LEFT_BRACE, "Expect '{'.");
  auto body = block();
  WithStmt ws{std::move(resource), name, std::move(body)};
  return std::make_unique<Decl>(
      Decl{std::make_unique<Stmt>(Stmt{std::move(ws)})});
}

DeclPtr Parser::raise_statement() {
  ExprPtr val = expression();
  // raise Err, cause=e  -- check for keyword arg 'cause'
  ExprPtr cause;
  match({TokenType::SEMICOLON});
  RaiseStmt rs{std::move(val), std::move(cause)};
  return std::make_unique<Decl>(
      Decl{std::make_unique<Stmt>(Stmt{std::move(rs)})});
}

DeclPtr Parser::try_statement() {
  consume(TokenType::LEFT_BRACE, "Expect '{'.");
  auto try_body = block();

  std::vector<CatchClause> catches;
  while (match({TokenType::CATCH})) {
    CatchClause clause;
    if (check(TokenType::IDENTIFIER)) {
      Token type_name = advance();
      // check for 'as' binding
      if (match({TokenType::AS})) {
        clause.type_name = type_name;
        clause.binding = consume(TokenType::IDENTIFIER, "Expect binding name.");
      } else {
        // No 'as' -- the identifier is the binding (catch-all style)
        clause.binding = type_name;
      }
    }
    consume(TokenType::LEFT_BRACE, "Expect '{'.");
    clause.body = block();
    catches.push_back(std::move(clause));
  }

  std::unique_ptr<BlockStmt> finally_body;
  if (match({TokenType::FINALLY})) {
    consume(TokenType::LEFT_BRACE, "Expect '{'.");
    finally_body = block();
  }

  TryStmt ts{std::move(try_body), std::move(catches), std::move(finally_body)};
  return std::make_unique<Decl>(
      Decl{std::make_unique<Stmt>(Stmt{std::move(ts)})});
}

std::unique_ptr<BlockStmt> Parser::block() {
  std::vector<DeclPtr> stmts;
  while (!check(TokenType::RIGHT_BRACE) && !is_at_end())
    stmts.push_back(declaration());
  consume(TokenType::RIGHT_BRACE, "Expect '}'.");
  return std::make_unique<BlockStmt>(BlockStmt{std::move(stmts)});
}

DeclPtr Parser::expression_statement() {
  auto expr = expression();
  match({TokenType::SEMICOLON});
  return std::make_unique<Decl>(
      Decl{std::make_unique<Stmt>(Stmt{ExprStmt{std::move(expr)}})});
}

// =====================================================================
//  Expressions  (precedence from low->high)
// =====================================================================

ExprPtr Parser::expression() { return assignment(); }

ExprPtr Parser::assignment() {
  ExprPtr expr = pipe_expr();

  if (match({TokenType::EQUAL, TokenType::PLUS_EQUAL, TokenType::MINUS_EQUAL,
             TokenType::STAR_EQUAL, TokenType::SLASH_EQUAL,
             TokenType::MODULO_EQUAL, TokenType::STAR_STAR_EQUAL,
             TokenType::QUESTION_QUESTION_EQUAL})) {
    Token op = previous();
    ExprPtr rhs = assignment();

    if (std::holds_alternative<VariableExpr>(expr->as)) {
      Token name = std::get<VariableExpr>(expr->as).name;
      if (op.type == TokenType::QUESTION_QUESTION_EQUAL) {
        // x ??= rhs  =>  x = x ?? rhs
        auto lhs_copy = std::make_unique<Expr>(Expr{VariableExpr{name}});
        auto coalesce = std::make_unique<Expr>(
            Expr{NullCoalesceExpr{std::move(lhs_copy), std::move(rhs)}});
        return std::make_unique<Expr>(
            Expr{SetExpr{nullptr, name, std::move(coalesce)}});
      }
      return std::make_unique<Expr>(
          Expr{SetExpr{nullptr, name, std::move(rhs)}});
    }
    if (std::holds_alternative<GetExpr>(expr->as)) {
      GetExpr get = std::get<GetExpr>(std::move(expr->as));
      return std::make_unique<Expr>(
          Expr{SetExpr{std::move(get.object), get.name, std::move(rhs)}});
    }
    if (std::holds_alternative<IndexGetExpr>(expr->as)) {
      IndexGetExpr idx = std::get<IndexGetExpr>(std::move(expr->as));
      return std::make_unique<Expr>(Expr{IndexSetExpr{
          std::move(idx.object), std::move(idx.index), std::move(rhs)}});
    }
    error(op, "Invalid assignment target.");
  }
  return expr;
}

// a |> f   =>   f(a)
ExprPtr Parser::pipe_expr() {
  ExprPtr expr = null_coalesce();
  while (match({TokenType::PIPE_GREATER})) {
    ExprPtr fn = null_coalesce();
    // Rewrite immediately to CallExpr
    Token tok = previous();
    std::vector<Argument> args;
    args.push_back(Argument{std::nullopt, std::move(expr), false});
    expr = std::make_unique<Expr>(
        Expr{CallExpr{std::move(fn), tok, std::move(args)}});
  }
  return expr;
}

ExprPtr Parser::null_coalesce() {
  ExprPtr expr = logic_or();
  while (match({TokenType::QUESTION_QUESTION})) {
    ExprPtr right = logic_or();
    expr = std::make_unique<Expr>(
        Expr{NullCoalesceExpr{std::move(expr), std::move(right)}});
  }
  return expr;
}

ExprPtr Parser::logic_or() {
  ExprPtr expr = logic_and();
  while (match({TokenType::OR_OR, TokenType::OR})) {
    Token op = previous();
    auto right = logic_and();
    expr = std::make_unique<Expr>(
        Expr{LogicalExpr{std::move(expr), op, std::move(right)}});
  }
  return expr;
}

ExprPtr Parser::logic_and() {
  ExprPtr expr = equality();
  while (match({TokenType::AND_AND, TokenType::AND})) {
    Token op = previous();
    auto right = equality();
    expr = std::make_unique<Expr>(
        Expr{LogicalExpr{std::move(expr), op, std::move(right)}});
  }
  return expr;
}

ExprPtr Parser::equality() {
  ExprPtr expr = comparison();
  while (match({TokenType::BANG_EQUAL, TokenType::EQUAL_EQUAL})) {
    Token op = previous();
    auto right = comparison();
    expr = std::make_unique<Expr>(
        Expr{BinaryExpr{std::move(expr), op, std::move(right)}});
  }
  return expr;
}

ExprPtr Parser::comparison() {
  ExprPtr expr = is_check();
  while (match({TokenType::GREATER, TokenType::GREATER_EQUAL, TokenType::LESS,
                TokenType::LESS_EQUAL})) {
    Token op = previous();
    auto right = is_check();
    expr = std::make_unique<Expr>(
        Expr{BinaryExpr{std::move(expr), op, std::move(right)}});
  }
  return expr;
}

// expr is TypeName
ExprPtr Parser::is_check() {
  ExprPtr expr = term();
  if (match({TokenType::IS})) {
    Token type_token =
        consume(TokenType::IDENTIFIER, "Expect type name after 'is'.");
    expr = std::make_unique<Expr>(Expr{IsExpr{std::move(expr), type_token}});
  }
  return expr;
}

ExprPtr Parser::term() {
  ExprPtr expr = factor();
  while (match({TokenType::PLUS, TokenType::MINUS})) {
    Token op = previous();
    auto right = factor();
    expr = std::make_unique<Expr>(
        Expr{BinaryExpr{std::move(expr), op, std::move(right)}});
  }
  return expr;
}

ExprPtr Parser::factor() {
  ExprPtr expr = power();
  while (match({TokenType::STAR, TokenType::SLASH, TokenType::MODULO})) {
    Token op = previous();
    auto right = power();
    expr = std::make_unique<Expr>(
        Expr{BinaryExpr{std::move(expr), op, std::move(right)}});
  }
  return expr;
}

// Right-associative **
ExprPtr Parser::power() {
  ExprPtr expr = unary();
  if (match({TokenType::STAR_STAR})) {
    Token op = previous();
    auto right = power(); // right-assoc
    expr = std::make_unique<Expr>(
        Expr{BinaryExpr{std::move(expr), op, std::move(right)}});
  }
  return expr;
}

ExprPtr Parser::unary() {
  if (match({TokenType::BANG, TokenType::MINUS})) {
    Token op = previous();
    auto right = unary();
    return std::make_unique<Expr>(Expr{UnaryExpr{op, std::move(right)}});
  }
  // await expr
  if (match({TokenType::AWAIT})) {
    auto val = unary();
    return std::make_unique<Expr>(Expr{AwaitExpr{std::move(val)}});
  }
  return call();
}

ExprPtr Parser::call() {
  ExprPtr expr = primary();

  while (true) {
    if (match({TokenType::LEFT_PAREN})) {
      expr = finish_call(std::move(expr));
    } else if (match({TokenType::DOT})) {
      Token name =
          consume(TokenType::IDENTIFIER, "Expect property name after '.'.");
      expr = std::make_unique<Expr>(Expr{GetExpr{std::move(expr), name}});
    } else if (match({TokenType::QUESTION_DOT})) {
      // Optional chaining ?.
      Token name = consume(TokenType::IDENTIFIER, "Expect name after '?.'.");
      expr =
          std::make_unique<Expr>(Expr{OptionalGetExpr{std::move(expr), name}});
    } else if (match({TokenType::LEFT_BRACKET})) {
      // index access obj[key]
      ExprPtr idx = expression();
      consume(TokenType::RIGHT_BRACKET, "Expect ']'.");
      expr = std::make_unique<Expr>(
          Expr{IndexGetExpr{std::move(expr), std::move(idx)}});
    } else {
      break;
    }
  }

  return expr;
}

// ---- argument list (named args + spread) ----
std::vector<Argument> Parser::parse_args() {
  std::vector<Argument> args;
  if (!check(TokenType::RIGHT_PAREN)) {
    do {
      if (args.size() >= 255) {
        error(peek(), "Too many arguments.");
      }
      Argument arg;
      // ...spread
      if (match({TokenType::DOT_DOT_DOT})) {
        arg.is_spread = true;
        arg.value = expression();
      } else if (check(TokenType::IDENTIFIER) &&
                 current + 1 < (int)tokens.size() &&
                 tokens[current + 1].type == TokenType::EQUAL) {
        // named arg: key=value
        arg.name = advance(); // consume identifier
        advance();            // consume =
        arg.value = expression();
      } else {
        arg.value = expression();
      }
      args.push_back(std::move(arg));
    } while (match({TokenType::COMMA}));
  }
  return args;
}

ExprPtr Parser::finish_call(ExprPtr callee) {
  auto args = parse_args();
  Token paren = consume(TokenType::RIGHT_PAREN, "Expect ')'.");
  return std::make_unique<Expr>(
      Expr{CallExpr{std::move(callee), paren, std::move(args)}});
}

ExprPtr Parser::primary() {
  if (match({TokenType::FALSE}))
    return std::make_unique<Expr>(Expr{LiteralExpr{previous()}});
  if (match({TokenType::TRUE}))
    return std::make_unique<Expr>(Expr{LiteralExpr{previous()}});
  if (match({TokenType::NIL}))
    return std::make_unique<Expr>(Expr{LiteralExpr{previous()}});
  if (match({TokenType::NUMBER, TokenType::STRING, TokenType::TRIPLE_STRING,
             TokenType::RAW_STRING, TokenType::REGEX})) {
    return std::make_unique<Expr>(Expr{LiteralExpr{previous()}});
  }

  if (match({TokenType::THIS, TokenType::SUPER}))
    return std::make_unique<Expr>(Expr{VariableExpr{previous()}});

  if (match({TokenType::IDENTIFIER}))
    return std::make_unique<Expr>(Expr{VariableExpr{previous()}});

  if (match({TokenType::INTERPOLATED_STRING})) {
    Token t = previous();
    std::string_view s = t.lexeme;
    s.remove_prefix(2); // f"
    s.remove_suffix(1); // "

    InterpolatedStringExpr expr;
    size_t start = 0;
    for (size_t i = 0; i < s.length(); ++i) {
      if (s[i] == '{') {
        if (i > start) {
          expr.parts.push_back(
              {std::string(s.substr(start, i - start)), nullptr});
        }
        size_t end = s.find('}', i);
        if (end == std::string::npos) {
          error(t, "Unterminated interpolation '{'.");
          break;
        }
        std::string expr_str = std::string(s.substr(i + 1, end - i - 1));
        Lexer lexer(expr_str);
        auto tokens = lexer.tokenize();
        Parser parser(tokens);
        auto inner_ast = parser.expression();
        expr.parts.push_back({"", std::move(inner_ast)});
        i = end;
        start = end + 1;
      }
    }
    if (start < s.length()) {
      expr.parts.push_back({std::string(s.substr(start)), nullptr});
    }
    return std::make_unique<Expr>(
        Expr{InterpolatedStringExpr(std::move(expr))});
  }

  // Grouping
  if (match({TokenType::LEFT_PAREN})) {
    ExprPtr expr = expression();
    consume(TokenType::RIGHT_PAREN, "Expect ')'.");
    return expr;
  }

  // List literal  [a, b, ...c, d]
  if (match({TokenType::LEFT_BRACKET})) {
    std::vector<Argument> elems;
    if (!check(TokenType::RIGHT_BRACKET)) {
      do {
        Argument a;
        if (match({TokenType::DOT_DOT_DOT})) {
          a.is_spread = true;
          a.value = expression();
        } else {
          a.value = expression();
        }
        elems.push_back(std::move(a));
      } while (match({TokenType::COMMA}));
    }
    consume(TokenType::RIGHT_BRACKET, "Expect ']'.");
    return std::make_unique<Expr>(Expr{ListExpr{std::move(elems)}});
  }

  // Map literal  { k: v, ...other }
  if (match({TokenType::LEFT_BRACE})) {
    std::vector<std::pair<ExprPtr, ExprPtr>> entries;
    if (!check(TokenType::RIGHT_BRACE)) {
      do {
        if (match({TokenType::DOT_DOT_DOT})) {
          // spread source -- store as synthetic "..." key
          auto src = expression();
          Token spread_tok = previous();
          // Encode as BinaryExpr with op=DOT_DOT_DOT for the compiler
          auto marker = std::make_unique<Expr>(Expr{LiteralExpr{spread_tok}});
          entries.push_back({std::move(marker), std::move(src)});
          continue;
        }
        ExprPtr key;
        if (check(TokenType::IDENTIFIER)) {
          Token t = advance();
          t.type = TokenType::STRING;
          key = std::make_unique<Expr>(Expr{LiteralExpr{t}});
        } else if (match({TokenType::LEFT_BRACKET})) {
          key = expression();
          consume(TokenType::RIGHT_BRACKET, "Expect ']'.");
        } else {
          key = expression();
        }
        consume(TokenType::COLON, "Expect ':' in map.");
        ExprPtr val = expression();
        entries.push_back({std::move(key), std::move(val)});
      } while (match({TokenType::COMMA}));
    }
    consume(TokenType::RIGHT_BRACE, "Expect '}'.");
    return std::make_unique<Expr>(Expr{MapExpr{std::move(entries)}});
  }

  // Anonymous lambda: fn(x, y) { ... }
  if (match({TokenType::FN})) {
    consume(TokenType::LEFT_PAREN, "Expect '('.");
    auto params = parse_params();
    consume(TokenType::RIGHT_PAREN, "Expect ')'.");
    consume(TokenType::LEFT_BRACE, "Expect '{'.");
    auto body_block = block();
    auto body_decls = std::make_unique<std::vector<DeclPtr>>(
        std::move(body_block->declarations));

    std::vector<Token> param_tokens;
    std::vector<bool> is_rest;
    for (auto &p : params) {
      param_tokens.push_back(p.name);
      is_rest.push_back(p.is_rest);
    }
    LambdaExpr lam{std::move(param_tokens), std::move(is_rest),
                   std::move(body_decls)};
    return std::make_unique<Expr>(Expr{std::move(lam)});
  }

  error(peek(), "Expect expression.");
  throw ParseError("Expect expression.", peek().loc);
}

} // namespace lumen
