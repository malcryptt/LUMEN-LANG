#include <iostream>
#include <json/json.h>
#include <string>

int main() {
  std::string line;
  // Basic LSP server loop waiting for JSON-RPC messages on stdin
  while (std::getline(std::cin, line)) {
    if (line.find("Content-Length:") == 0) {
      // Very simplified MVP stub
      std::cout << "Content-Length: 0\r\n\r\n";
    }
  }
  return 0;
}
