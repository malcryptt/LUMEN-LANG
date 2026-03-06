#pragma once

#include "../lexer/lexer.h"
#include "ast.h"
#include <vector>
#include <string>
#include <memory>
#include <stdexcept>

namespace lumen {

class ParseError : std::runtime_error {
public:
    Location loc;
    explicit ParseError(const std::string& msg, Location loc) : std::runtime_error(msg), loc(loc) {}
};

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens);
    std::vector<DeclPtr> parse();

    bool has_error() const { return had_error; }

private:
    std::vector<Token> tokens;
    int current;
    bool had_error;

    // Navigation and Matching Helpers
    Token peek() const;
    Token previous() const;
    bool is_at_end() const;
    bool check(TokenType type) const;
    Token advance();
    bool match(const std::vector<TokenType>& types);
    Token consume(TokenType type, const std::string& message);

    void error(Token token, const std::string& message);
    void synchronize();

    // Recursive Descent Methods
    DeclPtr declaration();
    DeclPtr class_declaration();
    DeclPtr fn_declaration(const std::string& kind);
    DeclPtr let_declaration();
    DeclPtr statement();
    DeclPtr for_statement();
    DeclPtr if_statement();
    DeclPtr print_statement();
    DeclPtr return_statement();
    DeclPtr while_statement();
    std::unique_ptr<BlockStmt> block();
    DeclPtr expression_statement();

    ExprPtr expression();
    ExprPtr assignment();
    ExprPtr logic_or();
    ExprPtr logic_and();
    ExprPtr equality();
    ExprPtr comparison();
    ExprPtr term();
    ExprPtr factor();
    ExprPtr unary();
    ExprPtr call();
    ExprPtr finish_call(ExprPtr callee);
    ExprPtr primary();
};

} // namespace lumen
