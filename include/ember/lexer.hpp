#pragma once
#include <cctype>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "ember/token.hpp"

namespace ember {

class Lexer {
public:
    explicit Lexer(std::string_view src) noexcept : src_(src) {}

    std::vector<Token> tokenize() {
        std::vector<Token> out;
        for (;;) {
            Token t = next();
            out.push_back(t);
            if (t.kind == TokKind::END) break;
        }
        return out;
    }

private:
    std::string_view src_;
    std::size_t pos_ = 0;
    int line_ = 1;
    int col_  = 1;

    bool at_end() const noexcept { return pos_ >= src_.size(); }
    char peek()   const noexcept { return at_end() ? '\0' : src_[pos_]; }
    char peek2()  const noexcept { return pos_ + 1 < src_.size() ? src_[pos_ + 1] : '\0'; }

    char advance() noexcept {
        char c = src_[pos_++];
        if (c == '\n') { line_++; col_ = 1; } else { col_++; }
        return c;
    }

    void skip_trivia() {
        for (;;) {
            char c = peek();
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { advance(); }
            else if (c == '/' && peek2() == '/') {
                while (!at_end() && peek() != '\n') advance();
            } else break;
        }
    }

    Token make(TokKind k, std::string lexeme, int line, int col) {
        return Token{k, std::move(lexeme), 0.0, line, col};
    }

    static TokKind keyword_or_ident(const std::string& w) {
        static const std::unordered_map<std::string, TokKind> kw = {
            {"let", TokKind::LET}, {"fn", TokKind::FN}, {"return", TokKind::RETURN},
            {"if", TokKind::IF}, {"else", TokKind::ELSE}, {"while", TokKind::WHILE},
            {"true", TokKind::TRUE}, {"false", TokKind::FALSE}, {"nil", TokKind::NIL},
            {"and", TokKind::AND}, {"or", TokKind::OR}, {"not", TokKind::NOT},
            {"print", TokKind::PRINT},
        };
        auto it = kw.find(w);
        return it == kw.end() ? TokKind::IDENT : it->second;
    }

    Token next() {
        skip_trivia();
        int line = line_, col = col_;
        if (at_end()) return make(TokKind::END, "", line, col);

        char c = peek();

        if (std::isdigit(static_cast<unsigned char>(c))) return number(line, col);
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') return ident(line, col);
        if (c == '"') return string_lit(line, col);

        advance();  // consume the operator's first char
        switch (c) {
            case '+': return make(TokKind::PLUS, "+", line, col);
            case '-': return make(TokKind::MINUS, "-", line, col);
            case '*': return make(TokKind::STAR, "*", line, col);
            case '/': return make(TokKind::SLASH, "/", line, col);
            case '%': return make(TokKind::PERCENT, "%", line, col);
            case '(': return make(TokKind::LPAREN, "(", line, col);
            case ')': return make(TokKind::RPAREN, ")", line, col);
            case '{': return make(TokKind::LBRACE, "{", line, col);
            case '}': return make(TokKind::RBRACE, "}", line, col);
            case ',': return make(TokKind::COMMA, ",", line, col);
            case '=': if (peek() == '=') { advance(); return make(TokKind::EQ, "==", line, col); }
                      return make(TokKind::ASSIGN, "=", line, col);
            case '!': if (peek() == '=') { advance(); return make(TokKind::NEQ, "!=", line, col); }
                      return make(TokKind::ERROR, "unexpected '!'", line, col);
            case '<': if (peek() == '=') { advance(); return make(TokKind::LE, "<=", line, col); }
                      return make(TokKind::LT, "<", line, col);
            case '>': if (peek() == '=') { advance(); return make(TokKind::GE, ">=", line, col); }
                      return make(TokKind::GT, ">", line, col);
        }
        return make(TokKind::ERROR, std::string("unexpected char '") + c + "'", line, col);
    }

    Token number(int line, int col) {
        std::size_t start = pos_;
        while (std::isdigit(static_cast<unsigned char>(peek()))) advance();
        if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peek2()))) {
            advance();
            while (std::isdigit(static_cast<unsigned char>(peek()))) advance();
        }
        std::string lex(src_.substr(start, pos_ - start));
        Token t = make(TokKind::NUMBER, lex, line, col);
        t.number = std::stod(lex);
        return t;
    }

    Token ident(int line, int col) {
        std::size_t start = pos_;
        while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') advance();
        std::string w(src_.substr(start, pos_ - start));
        return make(keyword_or_ident(w), w, line, col);
    }

    Token string_lit(int line, int col) {
        advance();  // opening quote
        std::string buf;
        while (!at_end() && peek() != '"') {
            if (peek() == '\n') return make(TokKind::ERROR, "unterminated string", line, col);
            buf += advance();
        }
        if (at_end()) return make(TokKind::ERROR, "unterminated string", line, col);
        advance();  // closing quote
        return make(TokKind::STRING, buf, line, col);
    }
};

}  // namespace ember
