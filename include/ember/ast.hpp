#pragma once
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include "ember/token.hpp"

namespace ember {

struct Expr; struct Stmt;
using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

struct NumLit  { double value; };
struct StrLit  { std::string value; };
struct BoolLit { bool value; };
struct NilLit  {};
struct Var     { std::string name; };
struct Unary   { TokKind op; ExprPtr rhs; };      // - or not
struct Binary  { TokKind op; ExprPtr lhs, rhs; }; // arithmetic + comparison
struct Logical { TokKind op; ExprPtr lhs, rhs; }; // and / or (short-circuit)
struct Call    { ExprPtr callee; std::vector<ExprPtr> args; };
struct FnExpr  { std::vector<std::string> params; std::vector<StmtPtr> body; };

struct Expr {
    std::variant<NumLit, StrLit, BoolLit, NilLit, Var,
                 Unary, Binary, Logical, Call, FnExpr> node;
    int line = 0;
};

struct LetStmt    { std::string name; ExprPtr init; };
struct AssignStmt { std::string name; ExprPtr value; };
struct ExprStmt   { ExprPtr expr; };
struct PrintStmt  { ExprPtr expr; };
struct ReturnStmt { ExprPtr value; };  // value may be null -> nil
struct Block      { std::vector<StmtPtr> stmts; };
struct IfStmt     { ExprPtr cond; std::vector<StmtPtr> then_b, else_b; bool has_else; };
struct WhileStmt  { ExprPtr cond; std::vector<StmtPtr> body; };

struct Stmt {
    std::variant<LetStmt, AssignStmt, ExprStmt, PrintStmt,
                 ReturnStmt, Block, IfStmt, WhileStmt> node;
    int line = 0;
};

template <class T> ExprPtr make_expr(T n, int line) {
    auto e = std::make_unique<Expr>(); e->node = std::move(n); e->line = line; return e;
}
template <class T> StmtPtr make_stmt(T n, int line) {
    auto s = std::make_unique<Stmt>(); s->node = std::move(n); s->line = line; return s;
}

// Canonical S-expression serialization for golden tests.
std::string to_sexpr(const Expr& e);

inline std::string op_str(TokKind k) {
    switch (k) {
        case TokKind::PLUS: return "+"; case TokKind::MINUS: return "-";
        case TokKind::STAR: return "*"; case TokKind::SLASH: return "/";
        case TokKind::PERCENT: return "%";
        case TokKind::EQ: return "=="; case TokKind::NEQ: return "!=";
        case TokKind::LT: return "<"; case TokKind::LE: return "<=";
        case TokKind::GT: return ">"; case TokKind::GE: return ">=";
        case TokKind::AND: return "and"; case TokKind::OR: return "or";
        case TokKind::NOT: return "not";
        default: return "?";
    }
}

inline std::string num_str(double d) {
    if (d == static_cast<long long>(d)) return std::to_string(static_cast<long long>(d));
    return std::to_string(d);
}

inline std::string to_sexpr(const Expr& e) {
    return std::visit([](const auto& n) -> std::string {
        using T = std::decay_t<decltype(n)>;
        if constexpr (std::is_same_v<T, NumLit>)  return num_str(n.value);
        else if constexpr (std::is_same_v<T, StrLit>)  return "\"" + n.value + "\"";
        else if constexpr (std::is_same_v<T, BoolLit>) return n.value ? "true" : "false";
        else if constexpr (std::is_same_v<T, NilLit>)  return "nil";
        else if constexpr (std::is_same_v<T, Var>)     return n.name;
        else if constexpr (std::is_same_v<T, Unary>)
            return "(" + op_str(n.op) + " " + to_sexpr(*n.rhs) + ")";
        else if constexpr (std::is_same_v<T, Binary> || std::is_same_v<T, Logical>)
            return "(" + op_str(n.op) + " " + to_sexpr(*n.lhs) + " " + to_sexpr(*n.rhs) + ")";
        else if constexpr (std::is_same_v<T, Call>) {
            std::string s = "(call " + to_sexpr(*n.callee);
            for (auto& a : n.args) s += " " + to_sexpr(*a);
            return s + ")";
        }
        else if constexpr (std::is_same_v<T, FnExpr>) {
            std::string s = "(fn";
            for (auto& p : n.params) s += " " + p;
            return s + ")";
        }
        else return "?";
    }, e.node);
}

}  // namespace ember
