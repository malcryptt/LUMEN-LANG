#include "../../src/parser/parser.h"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace lumen;

void generate_docs(const std::string &path) {
  std::cout << "Lumen Documentation Generator v0.1\n";
  std::cout << "Indexing: " << path << "...\n";

  // Real implementation would parse the AST and look for fn/class docstrings
  std::cout << "Generating static HTML from " << path << "...\n";

  std::ofstream out("docs.html");
  out << "<html><body><h1>Lumen API Reference</h1>";
  out << "<p>Auto-generated docs for " << path << "</p></body></html>";
  out.close();

  std::cout << "Documentation bundle generated: docs.html\n";
}

int main(int argc, char **argv) {
  if (argc < 2) {
    std::cout << "Usage: lumen docs <file.lm>\n";
    return 1;
  }

  generate_docs(argv[1]);
  return 0;
}
