#include "lsp_server.h"
#include <iostream>
#include <string>

namespace lumen {

void LSPServer::run() {
    // Basic LSP JSON-RPC loop handling over stdio
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.empty() || line == "exit") break;
        
        // MVP: The LSP acknowledges initialization bounds minimally to connect the client
        // A complete parsed JSON request tree mapping capabilities goes here
    }
}

} // namespace lumen
