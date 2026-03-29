#pragma once

#include "token.h"
#include <string>
#include <string_view>
#include <vector>

namespace lumen {

class Lexer {
public:
  explicit Lexer(std::string_view source);

  Token next_token();
  std::vector<Token> tokenize();

private:
  std::string_view source;
  int start;
  int current;
  int line;
  int column;
  int start_column;
  // Ring buffer for last 3 token types -- used for regex disambiguation
  std::vector<TokenType> last_tokens;

  bool is_at_end() const;
  char advance();
  char peek() const;
  char peek_next() const;
  char peek_at(int offset) const;
  bool match(char expected);

  void skip_whitespace();
  Token make_token(TokenType type);
  Token error_token(std::string_view message);

  Token string(char quote_char);
  Token raw_string(char quote_char);
  Token triple_string(bool is_raw);
  Token regex_literal();
  Token number();
  Token identifier();
  TokenType check_keyword(int start_offset, int length, std::string_view rest,
                          TokenType type);
  TokenType identifier_type();
};

} // namespace lumen
