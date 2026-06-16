#pragma once

#include "../diag/diagnostic.h"
#include "../diag/source.h"
#include "token.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace envoi {
class Lexer {
public:
    Lexer(const Source& source, Reporter& reporter): source_(source), reporter_(reporter), text_(source.text()) {}

    std::vector<Token> tokenize();
private:
    std::optional<Token> next_token();

    void skip_block_comment();
    void skip_line_comment();

    Token read_identifier();

    std::optional<Token> read_at_ident();
    std::optional<Token> read_number();
    std::optional<Token> read_string();
    std::optional<Token> read_symbol();
    std::optional<Token> consume_close_bracket(char open, char close, TokenType token_type, int line, int col);

    unsigned char peek(std::size_t offset = 0) const;

    unsigned char advance();

    bool match(char expected);

    bool at_end() const { 
        return pos_ == text_.size(); 
    }

    bool newline_suppressed() const;

    void report(int line, int column, std::string msg);

    const Source& source_;
    Reporter& reporter_;

    const std::string& text_;

    std::size_t pos_ = 0;
    int line_ = 1;
    int column_ = 1;

    struct OpenBracket {
        char brace_type;
        int  line;
        int  col;
    };

    std::vector<OpenBracket> brackets_;
};

}
