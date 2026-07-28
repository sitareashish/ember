#pragma once
#include <stdexcept>
#include <string>
#include <vector>

#include "ember/ast.hpp"
#include "ember/token.hpp"

namespace ember {

struct ParseError : std::runtime_error {
    int line;
    ParseError(std::string msg, int line_) : std::runtime_error(std::move(msg)), line(line_) {}
};

class Parser {
public:
    explicit Parser(std::vector<Token> toks) : toks_(std::move(toks)) {}

    std::vector<StmtPtr> parse_program() {
        std::vector<StmtPtr> stmts;
        while (!check(TokKind::END)) stmts.push_back(statement());
        return stmts;
    }

    ExprPtr parse_expression() { return expression(0); }

private:
    std::vector<Token> toks_;
    std::size_t i_ = 0;

    const Token& peek() const { return toks_[i_]; }
    const Token& prev() const { return toks_[i_ - 1]; }
    bool check(TokKind k) const { return peek().kind == k; }
    const Token& advance() { return toks_[i_++]; }
    bool match(TokKind k) { if (check(k)) { advance(); return true; } return false; }
    const Token& expect(TokKind k, const char* what) {
        if (!check(k)) throw ParseError(std::string("expected ") + what, peek().line);
        return advance();
    }

    // Left binding powers for infix operators.
    static int lbp(TokKind k) {
        switch (k) {
            case TokKind::OR: return 1;
            case TokKind::AND: return 2;
            case TokKind::EQ: case TokKind::NEQ: return 3;
            case TokKind::LT: case TokKind::LE:
            case TokKind::GT: case TokKind::GE: return 4;
            case TokKind::PLUS: case TokKind::MINUS: return 5;
            case TokKind::STAR: case TokKind::SLASH: case TokKind::PERCENT: return 6;
            case TokKind::LPAREN: return 8;  // call
            default: return 0;
        }
    }

    ExprPtr expression(int rbp) {
        ExprPtr left = nud(advance());
        while (lbp(peek().kind) > rbp) left = led(advance(), std::move(left));
        return left;
    }

    ExprPtr nud(const Token& t) {
        switch (t.kind) {
            case TokKind::NUMBER: return make_expr(NumLit{t.number}, t.line);
            case TokKind::STRING: return make_expr(StrLit{t.lexeme}, t.line);
            case TokKind::TRUE:   return make_expr(BoolLit{true}, t.line);
            case TokKind::FALSE:  return make_expr(BoolLit{false}, t.line);
            case TokKind::NIL:    return make_expr(NilLit{}, t.line);
            case TokKind::IDENT:  return make_expr(Var{t.lexeme}, t.line);
            case TokKind::MINUS:  return make_expr(Unary{TokKind::MINUS, expression(7)}, t.line);
            case TokKind::NOT:    return make_expr(Unary{TokKind::NOT, expression(7)}, t.line);
            case TokKind::LPAREN: { ExprPtr e = expression(0); expect(TokKind::RPAREN, "')'"); return e; }
            case TokKind::FN:     return fn_expr(t.line);
            default: throw ParseError("unexpected token in expression", t.line);
        }
    }

    ExprPtr led(const Token& t, ExprPtr left) {
        if (t.kind == TokKind::LPAREN) {  // call
            std::vector<ExprPtr> args;
            if (!check(TokKind::RPAREN)) {
                args.push_back(expression(0));
                while (match(TokKind::COMMA)) args.push_back(expression(0));
            }
            expect(TokKind::RPAREN, "')'");
            return make_expr(Call{std::move(left), std::move(args)}, t.line);
        }
        if (t.kind == TokKind::AND || t.kind == TokKind::OR)
            return make_expr(Logical{t.kind, std::move(left), expression(lbp(t.kind))}, t.line);
        return make_expr(Binary{t.kind, std::move(left), expression(lbp(t.kind))}, t.line);
    }

    ExprPtr fn_expr(int line) {
        expect(TokKind::LPAREN, "'(' after fn");
        std::vector<std::string> params;
        if (!check(TokKind::RPAREN)) {
            params.push_back(expect(TokKind::IDENT, "parameter").lexeme);
            while (match(TokKind::COMMA)) params.push_back(expect(TokKind::IDENT, "parameter").lexeme);
        }
        expect(TokKind::RPAREN, "')'");
        return make_expr(FnExpr{std::move(params), block_stmts()}, line);
    }

    std::vector<StmtPtr> block_stmts() {
        expect(TokKind::LBRACE, "'{'");
        std::vector<StmtPtr> out;
        while (!check(TokKind::RBRACE) && !check(TokKind::END)) out.push_back(statement());
        expect(TokKind::RBRACE, "'}'");
        return out;
    }

    StmtPtr statement() {
        int line = peek().line;
        if (match(TokKind::LET)) {
            std::string name = expect(TokKind::IDENT, "variable name").lexeme;
            expect(TokKind::ASSIGN, "'='");
            return make_stmt(LetStmt{std::move(name), expression(0)}, line);
        }
        if (match(TokKind::RETURN)) {
            if (check(TokKind::RBRACE) || check(TokKind::END))
                return make_stmt(ReturnStmt{nullptr}, line);
            return make_stmt(ReturnStmt{expression(0)}, line);
        }
        if (match(TokKind::IF)) {
            ExprPtr cond = expression(0);
            auto then_b = block_stmts();
            std::vector<StmtPtr> else_b; bool has_else = false;
            if (match(TokKind::ELSE)) { else_b = block_stmts(); has_else = true; }
            return make_stmt(IfStmt{std::move(cond), std::move(then_b), std::move(else_b), has_else}, line);
        }
        if (match(TokKind::WHILE)) {
            ExprPtr cond = expression(0);
            return make_stmt(WhileStmt{std::move(cond), block_stmts()}, line);
        }
        if (match(TokKind::PRINT)) {
            expect(TokKind::LPAREN, "'('");
            ExprPtr e = expression(0);
            expect(TokKind::RPAREN, "')'");
            return make_stmt(PrintStmt{std::move(e)}, line);
        }
        // expression or assignment
        ExprPtr e = expression(0);
        if (std::holds_alternative<Var>(e->node) && check(TokKind::ASSIGN)) {
            std::string name = std::get<Var>(e->node).name;
            advance();
            return make_stmt(AssignStmt{std::move(name), expression(0)}, line);
        }
        return make_stmt(ExprStmt{std::move(e)}, line);
    }
};

inline ExprPtr parse_expr(std::string_view src);  // convenience declared in tests

}  // namespace ember
