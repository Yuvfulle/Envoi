#include "lexer.h"

#include "../diag/diagnostic.h"

#include <string>
#include <utility>

namespace envoi {

static bool is_letter(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static bool is_digit(unsigned char c) {
    return c >= '0' && c <= '9';
}

static bool is_ident_start(unsigned char c) {
    return is_letter(c) || c == '_';
}

static bool is_ident_cont(unsigned char c) {
    return is_letter(c) || is_digit(c) || c == '_';
}

static const Keyword* find_keyword(const std::string& s) {//потом на стрингвью поменяю
    for (const auto& keyword : KEYWORDS) {
        if (s == keyword.name) return &keyword;
    }
    return nullptr;
}

unsigned char Lexer::peek(std::size_t offset) const {
    std::size_t i = pos_ + offset;

    if (i < text_.size()) {
        return text_[i];

    }
    return '\0';
}

unsigned char Lexer::advance() {
    char c = text_[pos_++ ];

    if (c == '\n') { 
        ++line_; 
        column_ = 1; 

    }
    else{ 
        ++column_; 
    }
    return c;
}

bool Lexer::match(char expected) {
    if (at_end() || peek() != expected) {
        return false;
    }
    advance();
    return true;
}

void Lexer::report(int line, int column, std::string message) {
    reporter_.error(Location{source_.filename(), line, column}, std::move(message));
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> out;
    while (true) {
        auto token = next_token();
        if (!token) continue; 

        out.push_back(*token);

        if (out.back().token_type == TokenType::EndOfFile) {
            break;
        };
    }
    return out;
}

bool Lexer::newline_suppressed() const {
    if (brackets_.empty()){
        return false;
    }

    if(brackets_.back().brace_type == '{') {
        return false;

    }else{
        return true;
    }
}

std::optional<Token> Lexer::next_token() {
    while (true) {
        if (at_end()) {
            return Token{TokenType::EndOfFile, "", line_, column_};
        }

        unsigned char c = peek();

        if (c == ' ' || c == '\t' || c == '\r') {
            advance();
            continue;
        }

        if (c == '\n') {
            int line = line_, column = column_;
            advance();

            if (newline_suppressed()) {
                continue;
            }
            return Token{TokenType::Newline, "", line, column};
        }


        if (c == '#' && peek(1) == '*') {
            skip_block_comment();
            continue;
        }

        if (c == '#') {
            skip_line_comment();
            continue;
        }

        if (c >= 128) {

            report(line_, column_, "\"" + std::to_string(c) + "\" isn't ASCII byte");

            while (!at_end() && peek() >= 128) {
                advance();
            }
            return std::nullopt;
        }

        if (c == '@') {
            return read_at_ident();
        }
        if (is_ident_start(c)) {
            return read_identifier();
        }
        if (is_digit(c)){
            return read_number();
        }
        if (c == '"'){
            return read_string();
        }

        return read_symbol();
    }
}

void Lexer::skip_block_comment() {
    int start_line = line_, start_col = column_;
    advance(); advance();
    int depth = 1;
    while (!at_end()) {

        if (peek() == '#' && peek(1) == '*') {
            advance(); advance();
            ++depth;
            continue;
        }

        if (peek() == '*' && peek(1) == '#') {
            advance(); advance();
            if (--depth == 0) return;
            continue;
        }

        advance();
    }
    report(start_line, start_col, "unterminated block comment");
}

void Lexer::skip_line_comment() {
    advance();
    while (!at_end() && peek() != '\n') {
        advance();
    }
}

Token Lexer::read_identifier() {
    int line = line_, column = column_;

    std::string str;
    while (!at_end()) {
        unsigned char ch = peek();

        if (!is_ident_cont(ch)) {
            break;
        }

        str.push_back(advance());
    }

    const Keyword* key_word = find_keyword(str);
    TokenType type = TokenType::Identifier;

    if (key_word) {
        type = key_word->token_type;
    }
    
    return Token{type, std::move(str), line, column};
}

std::optional<Token> Lexer::read_at_ident() {
    int line = line_, column = column_;
    advance();

    if (at_end() || !is_ident_start(peek())) {
        report(line, column, "'@' needs to be used with identifiers");
        return std::nullopt;
    }

    std::string name;
    while (!at_end() && is_ident_cont(peek())) {
        name.push_back(advance());
    }

    if (find_keyword(name)) {
        report(line, column,"keyword:'" + name + "' aren't allowed to use with @");
        return std::nullopt;
    }
    
    std::string lexeme = "@" + name;
    return Token{TokenType::AtIdent, std::move(lexeme), line, column};
}



std::optional<Token> Lexer::read_number() {
    int line = line_, column = column_;
    std::string string;

    while (!at_end() && is_digit(peek())) {
        string.push_back(advance());
    }

    bool is_float = false;
    if (peek() == '.' && is_digit(peek(1))) {
        string.push_back(advance());

        is_float = true;

        while (!at_end() && is_digit(peek())) {
            string.push_back(advance());
        }
    }

    bool invalid_number = (string.size() > 1 && string[0] == '0' && string[1] != '.');

    while (!at_end() && is_ident_cont(peek())) {
        invalid_number = true;
        string.push_back(advance());
    }
    
    if (invalid_number) {
        report(line, column, "invalid number literal: '" + string + "'");
        return std::nullopt;
    }

    if (is_float) {
        return Token{TokenType::FloatLiteral, std::move(string), line, column};
    }

    static const std::string int_max_str = "9223372036854775807";

    if (string.size() > int_max_str.size() || (string.size() == int_max_str.size() && string > int_max_str)) {
        report(line, column,"number out of range: '" + string + "'");
        return std::nullopt;
    }

    return Token{TokenType::IntLiteral, std::move(string), line, column};
}




std::optional<Token> Lexer::read_string() {
    int line = line_, column = column_;
    advance(); 

    std::string contains;
    while (!at_end() && peek() != '\n') {
        int char_line = line_, char_column = column_;
        unsigned char c = advance();

        if (c == '"') {
            return Token{TokenType::StringLiteral, std::move(contains),line, column};
        }

        if (c != '\\') {
            contains.push_back(c);
            continue;
        }


        if (at_end() || peek() == '\n') break;

        unsigned char esc = advance();
        switch (esc) {
            case '\\': contains.push_back('\\'); break;
            case '"':  contains.push_back('"');  break;
            case 'n':  contains.push_back('\n'); break;
            case 't':  contains.push_back('\t'); break;
            case 'r':  contains.push_back('\r'); break;
            default: {
                report(char_line, char_column,"invalid sequence: " + std::to_string(esc));
                break;
            }
        }
    }

    report(line, column, "unterminated string literal");
    return std::nullopt;
}

std::optional<Token> Lexer::consume_close_bracket(char open, char close,TokenType type, int line, int column) {
    if (!brackets_.empty() && brackets_.back().brace_type == open) {
        brackets_.pop_back();
    }
    return Token{type, std::string(1, close), line, column};
}

std::optional<Token> Lexer::read_symbol() {
    int line = line_, column = column_;
    unsigned char c = advance();

    switch (c) {
        case '(': brackets_.push_back({'(', line, column}); return Token{TokenType::LParen,   "(", line, column};
        case ')': return consume_close_bracket('(', ')', TokenType::RParen,   line, column);

        case '[': brackets_.push_back({'[', line, column}); return Token{TokenType::LBracket, "[", line, column};
        case ']': return consume_close_bracket('[', ']', TokenType::RBracket, line, column);

        case '{': brackets_.push_back({'{', line, column}); return Token{TokenType::LBrace,   "{", line, column};
        case '}': return consume_close_bracket('{', '}', TokenType::RBrace,   line, column);

        case ',': return Token{TokenType::Comma,     ",", line, column};
        case '.': return Token{TokenType::Dot,       ".", line, column};
        case ';': return Token{TokenType::Semicolon, ";", line, column};

        case '+': return Token{TokenType::Plus,    "+", line, column};
        case '*': return Token{TokenType::Star,    "*", line, column};
        case '/': return Token{TokenType::Slash,   "/", line, column};
        case '%': return Token{TokenType::Percent, "%", line, column};

        case '-':
            if (match('>')) return Token{TokenType::Arrow, "->", line, column};
            return Token{TokenType::Minus, "-", line, column};

        case ':':
            if (match('=')) return Token{TokenType::Assign, ":=", line, column};
            return Token{TokenType::Colon, ":", line, column};

        case '<':
            if (match('=')) return Token{TokenType::Le, "<=", line, column};
            return Token{TokenType::Lt, "<", line, column};

        case '>':
            if (match('=')) return Token{TokenType::Ge, ">=", line, column};
            return Token{TokenType::Gt, ">", line, column};

        case '=':
            if (match('=')) return Token{TokenType::EqEq, "==", line, column};
            report(line, column,
                "use ':=' to assign or '==' to compare");
            return std::nullopt;

        case '!':
            if (match('=')) return Token{TokenType::NotEq, "!=", line, column};
            return Token{TokenType::Not, "!", line, column};

        case '&':
            if (match('&')) return Token{TokenType::AndAnd, "&&", line, column};
            report(line, column, "single '&' is not a token; use '&&'");
            return std::nullopt;

        case '|':
            if (match('|')) return Token{TokenType::OrOr, "||", line, column};
            report(line, column, "single '|' is not a token; use '||'");
            return std::nullopt;
    }

    report(line, column, "unexpected character: " + std::to_string(c));
    return std::nullopt;
}

}
