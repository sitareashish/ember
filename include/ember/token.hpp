#pragma once
#include <string>
#include <string_view>

namespace ember {

enum class TokKind {
    // literals
    NUMBER, STRING, IDENT,
    // keywords
    LET, FN, RETURN, IF, ELSE, WHILE, TRUE, FALSE, NIL, AND, OR, NOT, PRINT,
    // one-char
    PLUS, MINUS, STAR, SLASH, PERCENT,
    LPAREN, RPAREN, LBRACE, RBRACE, COMMA,
    LT, GT, ASSIGN,
    // two-char
    EQ, NEQ, LE, GE,
    // control
    END, ERROR,
};

struct Token {
    TokKind     kind = TokKind::ERROR;
    std::string lexeme;
    double      number = 0.0;
    int         line = 0;
    int         col  = 0;
};

inline const char* tok_name(TokKind k) {
    switch (k) {
        case TokKind::NUMBER: return "NUMBER";
        case TokKind::STRING: return "STRING";
        case TokKind::IDENT:  return "IDENT";
        case TokKind::LET: return "LET"; case TokKind::FN: return "FN";
        case TokKind::RETURN: return "RETURN"; case TokKind::IF: return "IF";
        case TokKind::ELSE: return "ELSE"; case TokKind::WHILE: return "WHILE";
        case TokKind::TRUE: return "TRUE"; case TokKind::FALSE: return "FALSE";
        case TokKind::NIL: return "NIL"; case TokKind::AND: return "AND";
        case TokKind::OR: return "OR"; case TokKind::NOT: return "NOT";
        case TokKind::PRINT: return "PRINT";
        case TokKind::PLUS: return "PLUS"; case TokKind::MINUS: return "MINUS";
        case TokKind::STAR: return "STAR"; case TokKind::SLASH: return "SLASH";
        case TokKind::PERCENT: return "PERCENT";
        case TokKind::LPAREN: return "LPAREN"; case TokKind::RPAREN: return "RPAREN";
        case TokKind::LBRACE: return "LBRACE"; case TokKind::RBRACE: return "RBRACE";
        case TokKind::COMMA: return "COMMA";
        case TokKind::LT: return "LT"; case TokKind::GT: return "GT";
        case TokKind::ASSIGN: return "ASSIGN";
        case TokKind::EQ: return "EQ"; case TokKind::NEQ: return "NEQ";
        case TokKind::LE: return "LE"; case TokKind::GE: return "GE";
        case TokKind::END: return "END"; case TokKind::ERROR: return "ERROR";
    }
    return "?";
}

}  // namespace ember
