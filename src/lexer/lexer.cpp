#include "lexer.h"
#include <cctype>

namespace lumen {

Lexer::Lexer(std::string_view source)
    : source(source), start(0), current(0), line(1), column(1),
      start_column(1) {}

bool Lexer::is_at_end() const { return current >= (int)source.length(); }

char Lexer::advance() {
  column++;
  return source[current++];
}

char Lexer::peek() const {
  if (is_at_end())
    return '\0';
  return source[current];
}

char Lexer::peek_next() const {
  if (current + 1 >= (int)source.length())
    return '\0';
  return source[current + 1];
}

char Lexer::peek_at(int offset) const {
  int idx = current + offset;
  if (idx >= (int)source.length())
    return '\0';
  return source[idx];
}

bool Lexer::match(char expected) {
  if (is_at_end() || source[current] != expected)
    return false;
  current++;
  column++;
  return true;
}

Token Lexer::make_token(TokenType type) {
  return Token{type,
               source.substr(start, current - start),
               {line, start_column, current - start}};
}

Token Lexer::error_token(std::string_view message) {
  return Token{
      TokenType::ERROR, message, {line, start_column, current - start}};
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
      current++;
      column = 1;
      break;
    case '/':
      if (peek_next() == '/') {
        current += 2;
        column += 2;
        while (peek() != '\n' && !is_at_end())
          advance();
      } else {
        return;
      }
      break;
    case '-':
      if (peek_next() == '-') {
        current += 2;
        column += 2;
        if (peek() == '[' && peek_next() == '[') {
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
            current += 2;
            column += 2;
          }
        } else {
          while (peek() != '\n' && !is_at_end())
            advance();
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

// ---- Multiline / raw strings ----

Token Lexer::triple_string(bool is_raw) {
  // Consume the opening """ or r"""
  while (!is_at_end()) {
    if (peek() == '"' && peek_next() == '"' && peek_at(2) == '"') {
      current += 3;
      column += 3;
      return make_token(is_raw ? TokenType::RAW_STRING
                               : TokenType::TRIPLE_STRING);
    }
    if (peek() == '\n') {
      line++;
      column = 0;
    }
    advance();
  }
  return error_token("Unterminated triple-quoted string.");
}

Token Lexer::raw_string(char quote_char) {
  while (peek() != quote_char && !is_at_end()) {
    if (peek() == '\n') {
      line++;
      column = 1;
    }
    advance(); // no escape processing for raw
  }
  if (is_at_end())
    return error_token("Unterminated raw string.");
  advance(); // closing quote
  return make_token(TokenType::RAW_STRING);
}

Token Lexer::string(char quote_char) {
  while (peek() != quote_char && !is_at_end()) {
    if (peek() == '\n') {
      line++;
      column = 1;
    }
    if (peek() == '\\')
      advance(); // skip escape char
    advance();
  }
  if (is_at_end())
    return error_token("Unterminated string.");
  advance(); // closing quote
  return make_token(TokenType::STRING);
}

// ---- Regex literals /pattern/flags ----
// Called after consuming the opening '/'
Token Lexer::regex_literal() {
  while (!is_at_end() && peek() != '/' && peek() != '\n') {
    if (peek() == '\\')
      advance(); // escape
    advance();
  }
  if (is_at_end() || peek() == '\n')
    return error_token("Unterminated regex literal.");
  advance(); // closing /
  // consume flags: i g m s
  while (!is_at_end() && std::isalpha(peek()))
    advance();
  return make_token(TokenType::REGEX);
}

Token Lexer::number() {
  // Hex: 0x...
  if (peek() == 'x' || peek() == 'X') {
    advance();
    while (std::isxdigit(peek()))
      advance();
    return make_token(TokenType::NUMBER);
  }
  while (std::isdigit(peek()))
    advance();
  // Fractional
  if (peek() == '.' && std::isdigit(peek_next())) {
    advance();
    while (std::isdigit(peek()))
      advance();
  }
  // Exponent e/E
  if ((peek() == 'e' || peek() == 'E')) {
    advance();
    if (peek() == '+' || peek() == '-')
      advance();
    while (std::isdigit(peek()))
      advance();
  }
  return make_token(TokenType::NUMBER);
}

Token Lexer::identifier() {
  while (std::isalnum(peek()) || peek() == '_')
    advance();
  return make_token(identifier_type());
}

TokenType Lexer::check_keyword(int start_offset, int length,
                               std::string_view rest, TokenType type) {
  if (current - start == start_offset + length &&
      source.substr(start + start_offset, length) == rest)
    return type;
  return TokenType::IDENTIFIER;
}

TokenType Lexer::identifier_type() {
  switch (source[start]) {
  case 'a':
    if (current - start > 1)
      switch (source[start + 1]) {
      case 's':
        return check_keyword(2, 0, "", TokenType::AS);
      case 'b':
        return check_keyword(2, 6, "stract", TokenType::ABSTRACT);
      case 'n':
        return check_keyword(2, 1, "d", TokenType::AND);
      case 'w':
        return check_keyword(2, 3, "ait", TokenType::AWAIT);
      }
    break;
  case 'b':
    return check_keyword(1, 4, "reak", TokenType::BREAK);
  case 'c':
    if (current - start > 1)
      switch (source[start + 1]) {
      case 'l':
        return check_keyword(2, 3, "ass", TokenType::CLASS);
      case 'a':
        return check_keyword(2, 2, "se", TokenType::CASE);
      case 'o':
        if (current - start > 3 && source[start + 2] == 'n')
          switch (source[start + 3]) {
          case 's':
            return check_keyword(4, 1, "t", TokenType::CONST);
          case 't':
            return check_keyword(4, 4, "inue", TokenType::CONTINUE);
          }
        break;
      }
    break;
  case 'd':
    return check_keyword(1, 4, "efer", TokenType::DEFER);
  case 'e':
    if (current - start > 1)
      switch (source[start + 1]) {
      case 'l':
        return check_keyword(2, 2, "se", TokenType::ELSE);
      case 'x':
        return check_keyword(2, 4, "port", TokenType::EXPORT);
      case 'r':
        return check_keyword(2, 1, "r", TokenType::ERR);
      }
    break;
  case 'f':
    if (current - start > 1)
      switch (source[start + 1]) {
      case 'a':
        return check_keyword(2, 3, "lse", TokenType::FALSE);
      case 'n':
        return check_keyword(2, 0, "", TokenType::FN);
      case 'o':
        return check_keyword(2, 1, "r", TokenType::FOR);
      case 'i':
        return check_keyword(2, 5, "nally", TokenType::FINALLY);
      case 'r':
        return check_keyword(2, 2, "om", TokenType::FROM);
      }
    break;
  case 'g':
    return check_keyword(1, 4, "uard", TokenType::GUARD);
  case 'i':
    if (current - start > 1)
      switch (source[start + 1]) {
      case 'f':
        return check_keyword(2, 0, "", TokenType::IF);
      case 'n':
        if (current - start == 2)
          return TokenType::IN;
        return check_keyword(2, 8, "terface", TokenType::INTERFACE);
      case 'm':
        if (current - start > 2 && source[start + 2] == 'p')
          return check_keyword(3, 3, "ort", TokenType::IMPORT);
        return check_keyword(2, 6, "plements", TokenType::IMPLEMENTS);
      case 's':
        return check_keyword(2, 0, "", TokenType::IS);
      }
    break;
  case 'l':
    return check_keyword(1, 2, "et", TokenType::LET);
  case 'm':
    return check_keyword(1, 4, "atch", TokenType::MATCH);
  case 'n':
    return check_keyword(1, 2, "il", TokenType::NIL);
  case 'o':
    if (current - start > 1 && source[start + 1] == 'k')
      return check_keyword(2, 0, "", TokenType::OK);
    return check_keyword(1, 1, "r", TokenType::OR);
  case 'p':
    return check_keyword(1, 4, "rint", TokenType::PRINT);
  case 'r':
    if (current - start > 1)
      switch (source[start + 1]) {
      case 'e':
        return check_keyword(2, 4, "turn", TokenType::RETURN);
      case 'a':
        return check_keyword(2, 3, "ise", TokenType::RAISE);
      }
    break;
  case 's':
    if (current - start > 1)
      switch (source[start + 1]) {
      case 'u':
        return check_keyword(2, 3, "per", TokenType::SUPER);
      case 'e':
        return check_keyword(2, 2, "lf", TokenType::THIS);
      case 't':
        return check_keyword(2, 4, "atic", TokenType::STATIC);
      }
    break;
  case 't':
    if (current - start > 1)
      switch (source[start + 1]) {
      case 'r':
        if (current - start > 2 && source[start + 2] == 'u')
          return check_keyword(3, 1, "e", TokenType::TRUE);
        return check_keyword(2, 1, "y", TokenType::TRY);
      case 'h':
        return check_keyword(2, 2, "is", TokenType::THIS);
      }
    break;
  case 'v':
    if (current - start > 1)
      switch (source[start + 1]) {
      case 'a':
        if (current - start > 2 && source[start + 2] == 'r')
          return check_keyword(3, 0, "", TokenType::VAR);
        return check_keyword(2, 1, "l", TokenType::VAL);
      }
    break;
  case 'w':
    if (current - start > 1)
      switch (source[start + 1]) {
      case 'h':
        return check_keyword(2, 3, "ile", TokenType::WHILE);
      case 'i':
        return check_keyword(2, 2, "th", TokenType::WITH);
      }
    break;
  case 'y':
    return check_keyword(1, 4, "ield", TokenType::YIELD);
  case 'R':
    return check_keyword(1, 5, "esult", TokenType::RESULT);
  }
  return TokenType::IDENTIFIER;
}

// ---- Determine if '/' starts a regex (vs division) ----
bool token_can_precede_regex(TokenType t) {
  switch (t) {
  case TokenType::EQUAL:
  case TokenType::LEFT_PAREN:
  case TokenType::LEFT_BRACKET:
  case TokenType::COMMA:
  case TokenType::COLON:
  case TokenType::RETURN:
  case TokenType::IF:
  case TokenType::WHILE:
  case TokenType::AND_AND:
  case TokenType::OR_OR:
  case TokenType::BANG:
  case TokenType::PIPE_GREATER:
  case TokenType::SEMICOLON:
  case TokenType::_EOF:
    return true;
  default:
    return false;
  }
}

Token Lexer::next_token() {
  skip_whitespace();
  start = current;
  start_column = column;
  if (is_at_end())
    return make_token(TokenType::_EOF);

  char c = advance();

  // f-string f"..." or f'...'
  if (c == 'f' && (peek() == '"' || peek() == '\'')) {
    char q = advance(); // consume the opening quote
    Token t = string(q);
    t.type = TokenType::INTERPOLATED_STRING;
    return t;
  }

  // raw string r"..." or r"""..."""
  if (c == 'r' && (peek() == '"' || peek() == '\'')) {
    char q = advance();
    if (q == '"' && peek() == '"' && peek_next() == '"') {
      current += 2;
      column += 2;
      return triple_string(true);
    }
    return raw_string(q);
  }

  if (std::isalpha(c) || c == '_')
    return identifier();
  if (std::isdigit(c))
    return number();

  switch (c) {
  case '(':
    return make_token(TokenType::LEFT_PAREN);
  case ')':
    return make_token(TokenType::RIGHT_PAREN);
  case '{':
    return make_token(TokenType::LEFT_BRACE);
  case '}':
    return make_token(TokenType::RIGHT_BRACE);
  case '[':
    return make_token(TokenType::LEFT_BRACKET);
  case ']':
    return make_token(TokenType::RIGHT_BRACKET);
  case ';':
    return make_token(TokenType::SEMICOLON);
  case ':':
    return make_token(TokenType::COLON);
  case ',':
    return make_token(TokenType::COMMA);
  case '@':
    return make_token(TokenType::AT);
  case '#':
    return make_token(TokenType::HASH);
  case '%':
    return make_token(match('=') ? TokenType::MODULO_EQUAL : TokenType::MODULO);
  case '.':
    if (peek() == '.' && peek_next() == '.') {
      current += 2;
      column += 2;
      return make_token(TokenType::DOT_DOT_DOT);
    }
    if (match('.'))
      return make_token(TokenType::DOT_DOT);
    return make_token(TokenType::DOT);
  case '-':
    if (match('>'))
      return make_token(TokenType::ARROW);
    return make_token(match('=') ? TokenType::MINUS_EQUAL : TokenType::MINUS);
  case '+':
    return make_token(match('=') ? TokenType::PLUS_EQUAL : TokenType::PLUS);
  case '/':
    if (match('='))
      return make_token(TokenType::SLASH_EQUAL);
    if (!last_tokens.empty() && token_can_precede_regex(last_tokens.back()))
      return regex_literal();
    return make_token(TokenType::SLASH);
  case '*':
    if (peek() == '*') {
      advance();
      return make_token(match('=') ? TokenType::STAR_STAR_EQUAL
                                   : TokenType::STAR_STAR);
    }
    return make_token(match('=') ? TokenType::STAR_EQUAL : TokenType::STAR);
  case '!':
    return make_token(match('=') ? TokenType::BANG_EQUAL : TokenType::BANG);
  case '=':
    if (match('='))
      return make_token(TokenType::EQUAL_EQUAL);
    if (match('>'))
      return make_token(TokenType::FAT_ARROW);
    return make_token(TokenType::EQUAL);
  case '<':
    return make_token(match('=') ? TokenType::LESS_EQUAL : TokenType::LESS);
  case '>':
    return make_token(match('=') ? TokenType::GREATER_EQUAL
                                 : TokenType::GREATER);
  case '&':
    if (match('&'))
      return make_token(TokenType::AND_AND);
    return error_token("Expected '&' after '&'.");
  case '|':
    if (match('|'))
      return make_token(TokenType::OR_OR);
    if (match('>'))
      return make_token(TokenType::PIPE_GREATER);
    return make_token(TokenType::PIPE);
  case '?':
    if (peek() == '.') {
      advance();
      return make_token(TokenType::QUESTION_DOT);
    }
    if (peek() == '?') {
      advance();
      if (match('='))
        return make_token(TokenType::QUESTION_QUESTION_EQUAL);
      return make_token(TokenType::QUESTION_QUESTION);
    }
    return make_token(TokenType::QUESTION);
  case '"':
    if (peek() == '"' && peek_next() == '"') {
      current += 2;
      column += 2;
      return triple_string(false);
    }
    return string('"');
  case '\'':
    return string('\'');
  }
  return error_token("Unexpected character.");
}

std::vector<Token> Lexer::tokenize() {
  std::vector<Token> tokens;
  do {
    Token t = next_token();
    last_tokens.push_back(t.type);
    if (last_tokens.size() > 3)
      last_tokens.erase(last_tokens.begin());
    tokens.push_back(t);
    if (t.type == TokenType::_EOF || t.type == TokenType::ERROR)
      break;
  } while (true);
  return tokens;
}

} // namespace lumen
