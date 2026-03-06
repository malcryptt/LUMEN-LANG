#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace lumen {

enum class TokenType {
    // Single-character tokens
    LEFT_PAREN, RIGHT_PAREN,
    LEFT_BRACE, RIGHT_BRACE,
    LEFT_BRACKET, RIGHT_BRACKET,
    COMMA, DOT, MINUS, PLUS,
    SEMICOLON, SLASH, STAR,
    MODULO, COLON,

    // One or two character tokens
    BANG, BANG_EQUAL,
    EQUAL, EQUAL_EQUAL,
    GREATER, GREATER_EQUAL,
    LESS, LESS_EQUAL,
    PLUS_EQUAL, MINUS_EQUAL,
    STAR_EQUAL, SLASH_EQUAL,
    DOT_DOT, STAR_STAR,

    // Logical Operators
    AND_AND, OR_OR,

    // Literals
    IDENTIFIER, STRING, NUMBER,

    // Keywords
    AND, CLASS, ELSE, FALSE, FN, FOR, IF, NIL, OR,
    PRINT, RETURN, SUPER, THIS, TRUE, LET, WHILE, IN,
    BREAK, CONTINUE, IMPORT,

    // Special
    ERROR, _EOF
};

struct Location {
    int line;
    int column;
    int length;
};

struct Token {
    TokenType type;
    std::string_view lexeme;
    Location loc;

    [[nodiscard]] std::string to_string() const;
};

std::string token_type_to_string(TokenType type);

} // namespace lumen
