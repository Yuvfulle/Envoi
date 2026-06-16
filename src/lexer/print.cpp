#include "print.h"

#include <iostream>

namespace envoi {

void print_tokens(const std::vector<Token>& tokens) {
    for (const Token& token : tokens) {
        std::cout 
        << token.line 
        << ":" 
        << token.column 
        << " " 
        << token_type_name(token.token_type);
        if (!token.lexeme.empty()) {
            std::cout << " \"";
            for (char c : token.lexeme) {
                switch (c) {
                    case '\n': std::cout << "\\n";  break;
                    case '\t': std::cout << "\\t";  break;
                    case '\r': std::cout << "\\r";  break;
                    case '\\': std::cout << "\\\\"; break;
                    case '"':  std::cout << "\\\""; break;
                    default:   std::cout << c;
                }
            }
            std::cout << "\"";
        }
        std::cout << "\n";
    }
}

} // namespace envoi
