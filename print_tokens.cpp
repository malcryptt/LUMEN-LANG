#include "src/lexer/lexer.h"
#include <iostream>
int main() {
    lumen::Lexer lexer("fn add(a, b) { return a + b; }");
    for (auto t : lexer.tokenize()) std::cout << t.to_string() << "\n";
}
