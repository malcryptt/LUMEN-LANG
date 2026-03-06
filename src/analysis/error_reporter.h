#pragma once

#include "../lexer/token.h"
#include <string>
#include <string_view>
#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>

namespace lumen {

class ErrorReporter {
public:
    static void report(const std::string& file, const std::string& source, const Location& loc, const std::string& code, const std::string& message) {
        std::cerr << "error[" << code << "]: " << message << "\n";
        std::cerr << "  --> " << file << ":" << loc.line << ":" << loc.column << "\n";
        
        std::stringstream ss(source);
        std::string line;
        int current_line = 1;

        while (std::getline(ss, line)) {
            if (current_line == loc.line) {
                std::cerr << "   |\n";
                // Formatting width
                std::string line_num = std::to_string(loc.line);
                std::cerr << line_num << " | " << line << "\n";
                
                std::string padding(line_num.length() + 3 + (loc.column - 1), ' ');
                std::string carets_str(std::max(1, loc.length), '^');

                std::cerr << padding << carets_str << " " << message << "\n";
                std::cerr << "   |\n";
                break;
            }
            current_line++;
        }
    }
};

} // namespace lumen
