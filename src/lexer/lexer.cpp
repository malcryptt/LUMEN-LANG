#include "lexer.h"
#include <cctype>

namespace lumen {

Lexer::Lexer(std::string_view source)
    : source(source), start(0), current(0), line(1), column(1), start_column(1) {}

bool Lexer::is_at_end() const {
    return current >= source.length();
}

char Lexer::advance() {
    current++;
    column++;
    return source[current - 1];
}

char Lexer::peek() const {
    if (is_at_end()) return '\0';
    return source[current];
}

char Lexer::peek_next() const {
    if (current + 1 >= source.length()) return '\0';
    return source[current + 1];
}

bool Lexer::match(char expected) {
    if (is_at_end()) return false;
    if (source[current] != expected) return false;
    current++;
    column++;
    return true;
}

Token Lexer::make_token(TokenType type) {
    std::string_view lexeme = source.substr(start, current - start);
    return Token{type, lexeme, Location{line, start_column, current - start}};
}

Token Lexer::error_token(std::string_view message) {
    return Token{TokenType::ERROR, message, Location{line, start_column, current - start}};
}

void Lexer::skip_whitespace() {
    for (;;) {
        char c = peek();
        switch (c) {
            case ' ':
            case '\r':
            case '\t':
                advance();
                break;
            case '\n':
                line++;
                column = 1; // It will be incremented by advance() if we consume it? Actually column tracks the *next* char.
                // Reset column *after* advance to get 1 for the first char of next line.
                // Let's adjust this: advance increments column. Newline resets it.
                current++;
                column = 1;
                break;
            case '-':
                if (peek_next() == '-') {
                    current += 2; // consume '--'
                    column += 2;
                    if (peek() == '[' && peek_next() == '[') {
                        // Multi-line comment --[[ ... ]]
                        current += 2;
                        column += 2;
                        while (!is_at_end() && !(peek() == ']' && peek_next() == ']')) {
                            if (peek() == '\n') {
                                line++;
                                column = 0;
                            }
                            advance();
                        }
                        if (!is_at_end()) {
                            current += 2; // consume ']]'
                            column += 2;
                        }
                    } else {
                        // Single-line comment
                        while (peek() != '\n' && !is_at_end()) advance();
                    }
                } else {
                    return;
                }
                break;
            default:
                return;
        }
    }
}

TokenType Lexer::check_keyword(int start_offset, int length, std::string_view rest, TokenType type) {
    if (current - start == start_offset + length &&
        source.substr(start + start_offset, length) == rest) {
        return type;
    }
    return TokenType::IDENTIFIER;
}

TokenType Lexer::identifier_type() {
    switch (source[start]) {
        case 'a': return check_keyword(1, 2, "nd", TokenType::AND);
        case 'b': return check_keyword(1, 4, "reak", TokenType::BREAK);
        case 'c':
            if (current - start > 1) {
                switch (source[start + 1]) {
                    case 'l': return check_keyword(2, 3, "ass", TokenType::CLASS);
                    case 'o': return check_keyword(2, 6, "ntinue", TokenType::CONTINUE);
                }
            }
            break;
        case 'e': return check_keyword(1, 3, "lse", TokenType::ELSE);
        case 'f':
            if (current - start > 1) {
                switch (source[start + 1]) {
                    case 'a': return check_keyword(2, 3, "lse", TokenType::FALSE);
                    case 'n': return check_keyword(2, 0, "", TokenType::FN);
                    case 'o': return check_keyword(2, 1, "r", TokenType::FOR);
                }
            }
            break;
        case 'i':
            if (current - start > 1) {
                switch (source[start + 1]) {
                    case 'f': return check_keyword(2, 0, "", TokenType::IF);
                    case 'n': return check_keyword(2, 0, "", TokenType::IN);
                    case 'm': return check_keyword(2, 4, "port", TokenType::IMPORT);
                }
            }
            break;
        case 'l': return check_keyword(1, 2, "et", TokenType::LET);
        case 'n': return check_keyword(1, 2, "il", TokenType::NIL);
        case 'o': return check_keyword(1, 1, "r", TokenType::OR);
        case 'p': return check_keyword(1, 4, "rint", TokenType::PRINT);
        case 'r': return check_keyword(1, 5, "eturn", TokenType::RETURN);
        case 's':
            if (current - start > 1) {
                switch (source[start + 1]) {
                    case 'u': return check_keyword(2, 3, "per", TokenType::SUPER);
                    case 'e': return check_keyword(2, 2, "lf", TokenType::THIS); // using THIS for 'self'
                }
            }
            break;
        case 't': return check_keyword(1, 3, "rue", TokenType::TRUE);
        case 'w': return check_keyword(1, 4, "hile", TokenType::WHILE);
    }
    return TokenType::IDENTIFIER;
}

Token Lexer::identifier() {
    while (std::isalnum(peek()) || peek() == '_') advance();
    return make_token(identifier_type());
}

Token Lexer::number() {
    while (std::isdigit(peek())) advance();

    // Look for a fractional part.
    if (peek() == '.' && std::isdigit(peek_next())) {
        // Consume the "."
        advance();
        while (std::isdigit(peek())) advance();
    }
    return make_token(TokenType::NUMBER);
}

Token Lexer::string(char quote_char) {
    while (peek() != quote_char && !is_at_end()) {
        if (peek() == '\n') {
            line++;
            column = 1;
        }
        // Handle escapes
        if (peek() == '\\') {
            advance();
        }
        advance();
    }

    if (is_at_end()) return error_token("Unterminated string.");

    // The closing quote
    advance();
    return make_token(TokenType::STRING);
}

Token Lexer::next_token() {
    skip_whitespace();
    start = current;
    start_column = column;

    if (is_at_end()) return make_token(TokenType::_EOF);

    char c = advance();

    if (std::isalpha(c) || c == '_') return identifier();
    if (std::isdigit(c)) return number();

    switch (c) {
        case '(': return make_token(TokenType::LEFT_PAREN);
        case ')': return make_token(TokenType::RIGHT_PAREN);
        case '{': return make_token(TokenType::LEFT_BRACE);
        case '}': return make_token(TokenType::RIGHT_BRACE);
        case '[': return make_token(TokenType::LEFT_BRACKET);
        case ']': return make_token(TokenType::RIGHT_BRACKET);
        case ';': return make_token(TokenType::SEMICOLON);
        case ':': return make_token(TokenType::COLON);
        case ',': return make_token(TokenType::COMMA);
        case '%': return make_token(TokenType::MODULO);
        case '.':
            if (match('.')) return make_token(TokenType::DOT_DOT);
            return make_token(TokenType::DOT);
        case '-':
            return make_token(match('=') ? TokenType::MINUS_EQUAL : TokenType::MINUS);
        case '+':
            return make_token(match('=') ? TokenType::PLUS_EQUAL : TokenType::PLUS);
        case '/':
            return make_token(match('=') ? TokenType::SLASH_EQUAL : TokenType::SLASH);
        case '*':
            if (match('*')) return make_token(TokenType::STAR_STAR);
            return make_token(match('=') ? TokenType::STAR_EQUAL : TokenType::STAR);
        case '!':
            return make_token(match('=') ? TokenType::BANG_EQUAL : TokenType::BANG);
        case '=':
            return make_token(match('=') ? TokenType::EQUAL_EQUAL : TokenType::EQUAL);
        case '<':
            return make_token(match('=') ? TokenType::LESS_EQUAL : TokenType::LESS);
        case '>':
            return make_token(match('=') ? TokenType::GREATER_EQUAL : TokenType::GREATER);
        case '&':
            if (match('&')) return make_token(TokenType::AND_AND);
            return error_token("Expected '&' after '&'.");
        case '|':
            if (match('|')) return make_token(TokenType::OR_OR);
            return error_token("Expected '|' after '|'.");
        case '"':
            return string('"');
    }

    return error_token("Unexpected character.");
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    Token current_token;
    do {
        current_token = next_token();
        tokens.push_back(current_token);
    } while (current_token.type != TokenType::_EOF && current_token.type != TokenType::ERROR);

    return tokens;
}

} // namespace lumen
