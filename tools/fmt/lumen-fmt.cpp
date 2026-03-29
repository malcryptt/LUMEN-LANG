#include "../../src/lexer/lexer.h"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace lumen;

void format_file(const std::string &path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::cerr << "Could not open file: " << path << "\n";
    return;
  }

  std::string source((std::istreambuf_iterator<char>(file)),
                     std::istreambuf_iterator<char>());
  file.close();

  Lexer lexer(source);
  auto tokens = lexer.tokenize();

  std::string formatted;
  int indent = 0;
  bool start_of_line = true;

  for (size_t i = 0; i < tokens.size(); ++i) {
    const auto &t = tokens[i];

    if (t.type == TokenType::_EOF)
      break;

    if (t.type == TokenType::LEFT_BRACE) {
      if (!start_of_line)
        formatted += " ";
      formatted += "{";
      indent++;
      formatted += "\n";
      for (int j = 0; j < indent * 2; ++j)
        formatted += " ";
      start_of_line = true;
      continue;
    }

    if (t.type == TokenType::RIGHT_BRACE) {
      indent--;
      if (!start_of_line)
        formatted += "\n";
      for (int j = 0; j < indent * 2; ++j)
        formatted += " ";
      formatted += "}";
      start_of_line = false; // usually followed by newline or semicolon
      continue;
    }

    if (t.type == TokenType::SEMICOLON) {
      formatted += ";\n";
      for (int j = 0; j < indent * 2; ++j)
        formatted += " ";
      start_of_line = true;
      continue;
    }

    if (!start_of_line) {
      // Space between tokens unless it's a punctuation
      if (t.type != TokenType::COMMA && t.type != TokenType::DOT)
        formatted += " ";
    }

    formatted += std::string(t.lexeme);
    start_of_line = false;
  }

  std::ofstream out(path);
  out << formatted;
  out.close();
  std::cout << "Formatted: " << path << "\n";
}

int main(int argc, char **argv) {
  if (argc < 2) {
    std::cout << "Usage: lumen fmt <file.lm>\n";
    return 1;
  }

  format_file(argv[1]);
  return 0;
}
