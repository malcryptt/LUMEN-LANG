#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace lumen {

enum class TokenType {
  // --- Single-character tokens ---
  LEFT_PAREN,
  RIGHT_PAREN,
  LEFT_BRACE,
  RIGHT_BRACE,
  LEFT_BRACKET,
  RIGHT_BRACKET,
  COMMA,
  DOT,
  MINUS,
  PLUS,
  SEMICOLON,
  SLASH,
  STAR,
  MODULO,
  COLON,
  AT,
  HASH,

  // --- One or two character tokens ---
  BANG,
  BANG_EQUAL,
  EQUAL,
  EQUAL_EQUAL,
  GREATER,
  GREATER_EQUAL,
  LESS,
  LESS_EQUAL,
  PLUS_EQUAL,
  MINUS_EQUAL,
  STAR_EQUAL,
  SLASH_EQUAL,
  MODULO_EQUAL,
  DOT_DOT,
  DOT_DOT_DOT, // .. and ...
  STAR_STAR,
  STAR_STAR_EQUAL,         // ** and **=
  ARROW,                   // ->
  FAT_ARROW,               // =>
  PIPE,                    // |
  PIPE_GREATER,            // |>
  QUESTION,                // ?
  QUESTION_DOT,            // ?.
  QUESTION_QUESTION,       // ??
  QUESTION_QUESTION_EQUAL, // ??=

  // --- Logical Operators ---
  AND_AND,
  OR_OR,

  // --- Literals ---
  IDENTIFIER,
  STRING,
  NUMBER,
  REGEX,
  TRIPLE_STRING,       // """..."""
  RAW_STRING,          // r"..." or r"""..."""
  INTERPOLATED_STRING, // f"..."

  // --- Keywords ---
  // Control flow
  AND,
  CLASS,
  ELSE,
  FALSE,
  FN,
  FOR,
  IF,
  NIL,
  OR,
  PRINT,
  RETURN,
  SUPER,
  THIS,
  TRUE,
  LET,
  WHILE,
  IN,
  BREAK,
  CONTINUE,
  IMPORT,
  FROM,
  AS,
  EXPORT,
  // New v2.0 keywords
  CONST,      // const X = ...
  VAL,        // val X = ...  (deep immutable)
  VAR,        // var X = ...  (mutable)
  WITH,       // with expr as X { }
  DEFER,      // defer expr
  GUARD,      // guard cond else { }
  MATCH,      // match expr { case X: }
  CASE,       // case
  INTERFACE,  // interface Drawable { }
  ABSTRACT,   // abstract class / abstract fn
  IMPLEMENTS, // optional explicit implements
  IS,         // type check: expr is Type
  RAISE,      // raise ErrorType(...)
  TRY,        // try { }
  CATCH,      // catch E as e { }
  FINALLY,    // finally { }
  RESULT,     // Result keyword
  OK,         // Ok(value)
  ERR,        // Err(msg)
  STATIC,     // static fn / @staticmethod
  ASYNC,      // async fn
  AWAIT,      // await expr
  YIELD,      // yield value (generator)
  DELETE,     // delete obj.prop

  // --- Special ---
  ERROR,
  _EOF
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
