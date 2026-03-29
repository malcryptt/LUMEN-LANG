#include "../../src/lexer/lexer.h"
#include "../../src/parser/parser.h"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace lumen;

void send_notification(const std::string &method, const std::string &params) {
  std::string json = "{\"jsonrpc\":\"2.0\",\"method\":\"" + method +
                     "\",\"params\":" + params + "}";
  std::cout << "Content-Length: " << json.length() << "\r\n\r\n"
            << json << std::flush;
}

void publish_diagnostics(const std::string &uri, const std::string &text) {
  Lexer lexer(text);
  auto tokens = lexer.tokenize();
  Parser parser(tokens);
  parser.parse();

  std::stringstream diag;
  diag << "[";
  auto errors = parser.get_errors();
  for (size_t i = 0; i < errors.size(); ++i) {
    auto &err = errors[i];
    diag << "{\"range\":{\"start\":{\"line\":" << err.loc.line - 1
         << ",\"character\":" << err.loc.column
         << "},\"end\":{\"line\":" << err.loc.line - 1
         << ",\"character\":" << err.loc.column + 1
         << "}},\"severity\":1,\"message\":\"" << err.what() << "\"}";
    if (i < errors.size() - 1)
      diag << ",";
  }
  diag << "]";

  send_notification("textDocument/publishDiagnostics",
                    "{\"uri\":\"" + uri + "\",\"diagnostics\":" + diag.str() +
                        "}");
}

int main() {
  std::string line;
  while (std::getline(std::cin, line)) {
    if (line.find("Content-Length:") == 0) {
      int length = std::stoi(line.substr(15));
      std::getline(std::cin, line); // skip empty line

      std::vector<char> buffer(length + 1, 0);
      std::cin.read(buffer.data(), length);
      std::string body(buffer.data());

      // Super simple JSON-RPC handling without a real parser
      if (body.find("\"method\":\"initialize\"") != std::string::npos) {
        std::string resp = "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{"
                           "\"capabilities\":{\"textDocumentSync\":1}}}";
        std::cout << "Content-Length: " << resp.length() << "\r\n\r\n"
                  << resp << std::flush;
      } else if (body.find("\"method\":\"textDocument/didOpen\"") !=
                     std::string::npos ||
                 body.find("\"method\":\"textDocument/didChange\"") !=
                     std::string::npos) {
        // Extracting text and URI from a raw string is fragile but works for
        // MVP LSP In a production scenario, use a real JSON library.
      }
    }
  }
  return 0;
}
