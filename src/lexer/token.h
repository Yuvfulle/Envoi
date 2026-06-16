#pragma once

#include <string>

namespace envoi {

enum class TokenType {
    KwClass, KwMethod, KwInit, KwVar, KwReturn,
    KwSelf, KwSuper,
    KwIf, KwElse,
    KwWhile,
    KwNil, KwTrue, KwFalse,
    KwStop, KwAgain,
    KwNew, KwIs,
    KwUnlink,

    Identifier,
    AtIdent,            
    IntLiteral,
    FloatLiteral,
    StringLiteral,

    LParen, RParen,
    LBracket, RBracket,
    LBrace, RBrace,

    Comma, Dot, Colon,
    Arrow,
    Assign,

    Plus, Minus,
    Star, Slash, Percent,

    Lt, Gt, Le, Ge,
    EqEq, NotEq,

    AndAnd, OrOr, Not,

    Semicolon,
    Newline,

    EndOfFile,
};

struct Keyword {
    const char* name;
    TokenType token_type;
};

inline constexpr Keyword KEYWORDS[] = {
    {"class",  TokenType::KwClass},
    {"method", TokenType::KwMethod},
    {"init",   TokenType::KwInit},
    {"var",    TokenType::KwVar},
    {"return", TokenType::KwReturn},
    {"self",   TokenType::KwSelf},
    {"super",  TokenType::KwSuper},
    {"if",     TokenType::KwIf},
    {"else",   TokenType::KwElse},
    {"while",  TokenType::KwWhile},
    {"nil",    TokenType::KwNil},
    {"true",   TokenType::KwTrue},
    {"false",  TokenType::KwFalse},
    {"stop",   TokenType::KwStop},
    {"again",  TokenType::KwAgain},
    {"new",    TokenType::KwNew},
    {"is",     TokenType::KwIs},
    {"unlink", TokenType::KwUnlink},
};


inline const char* token_type_name(TokenType type) {
    switch (type) {
        case TokenType::KwClass:       return "class";
        case TokenType::KwMethod:      return "method";
        case TokenType::KwInit:        return "init";
        case TokenType::KwVar:         return "var";
        case TokenType::KwReturn:      return "return";
        case TokenType::KwSelf:        return "self";
        case TokenType::KwSuper:       return "super";
        case TokenType::KwIf:          return "if";
        case TokenType::KwElse:        return "else";
        case TokenType::KwWhile:       return "while";
        case TokenType::KwNil:         return "nil";
        case TokenType::KwTrue:        return "true";
        case TokenType::KwFalse:       return "false";
        case TokenType::KwStop:        return "stop";
        case TokenType::KwAgain:       return "again";
        case TokenType::KwNew:         return "new";
        case TokenType::KwIs:          return "is";
        case TokenType::KwUnlink:      return "unlink";

        case TokenType::Identifier:    return "Identifier";
        case TokenType::AtIdent:       return "AtIdent";
        case TokenType::IntLiteral:    return "IntLiteral";
        case TokenType::FloatLiteral:  return "FloatLiteral";
        case TokenType::StringLiteral: return "StringLiteral";

        case TokenType::LParen:        return "(";
        case TokenType::RParen:        return ")";
        case TokenType::LBracket:      return "[";
        case TokenType::RBracket:      return "]";
        case TokenType::LBrace:        return "{";
        case TokenType::RBrace:        return "}";

        case TokenType::Comma:         return ",";
        case TokenType::Dot:           return ".";
        case TokenType::Colon:         return ":";
        case TokenType::Arrow:         return "->";
        case TokenType::Assign:        return ":=";

        case TokenType::Plus:          return "+";
        case TokenType::Minus:         return "-";
        case TokenType::Star:          return "*";
        case TokenType::Slash:         return "/";
        case TokenType::Percent:       return "%";

        case TokenType::Lt:            return "<";
        case TokenType::Gt:            return ">";
        case TokenType::Le:            return "<=";
        case TokenType::Ge:            return ">=";
        case TokenType::EqEq:          return "==";
        case TokenType::NotEq:         return "!=";

        case TokenType::AndAnd:        return "&&";
        case TokenType::OrOr:          return "||";
        case TokenType::Not:          return "!";

        case TokenType::Semicolon:     return ";";
        case TokenType::Newline:       return "Newline";
        case TokenType::EndOfFile:     return "EndOfFile";
    }
}

struct Token {
    TokenType token_type = TokenType::EndOfFile;
    std::string lexeme;

    int line = 1;
    int column = 1;
};

}
