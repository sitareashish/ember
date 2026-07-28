#pragma once
#include <stdexcept>

#include "ember/ast.hpp"
#include "ember/chunk.hpp"

namespace ember {

class Compiler {
public:
    Chunk compile(const std::vector<StmtPtr>& program) {
        for (auto& s : program) stmt(*s);
        chunk_.write(Op::RETURN, 0);
        return std::move(chunk_);
    }

private:
    Chunk chunk_;

    void emit_const(Value v, int line) {
        int idx = chunk_.add_constant(v);
        chunk_.write(Op::CONST, line);
        chunk_.write_byte(static_cast<uint8_t>(idx), line);
    }

    void stmt(const Stmt& s) {
        std::visit([&](const auto& n) {
            using T = std::decay_t<decltype(n)>;
            if constexpr (std::is_same_v<T, PrintStmt>) {
                expr(*n.expr); chunk_.write(Op::PRINT, s.line);
            } else if constexpr (std::is_same_v<T, ExprStmt>) {
                expr(*n.expr); chunk_.write(Op::POP, s.line);
            } else {
                throw std::runtime_error("Day 4 compiles only print/expr statements");
            }
        }, s.node);
    }

    void expr(const Expr& e) {
        std::visit([&](const auto& n) {
            using T = std::decay_t<decltype(n)>;
            if constexpr (std::is_same_v<T, NumLit>)  emit_const(Value::number(n.value), e.line);
            else if constexpr (std::is_same_v<T, BoolLit>) chunk_.write(n.value ? Op::TRUE : Op::FALSE, e.line);
            else if constexpr (std::is_same_v<T, NilLit>)  chunk_.write(Op::NIL, e.line);
            else if constexpr (std::is_same_v<T, Unary>) {
                expr(*n.rhs);
                chunk_.write(n.op == TokKind::MINUS ? Op::NEG : Op::NOT, e.line);
            } else if constexpr (std::is_same_v<T, Binary>) {
                expr(*n.lhs); expr(*n.rhs);
                chunk_.write(binop(n.op), e.line);
            } else {
                throw std::runtime_error("Day 4 compiles only arithmetic/comparison exprs");
            }
        }, e.node);
    }

    static Op binop(TokKind k) {
        switch (k) {
            case TokKind::PLUS: return Op::ADD; case TokKind::MINUS: return Op::SUB;
            case TokKind::STAR: return Op::MUL; case TokKind::SLASH: return Op::DIV;
            case TokKind::PERCENT: return Op::MOD;
            case TokKind::EQ: return Op::EQ; case TokKind::NEQ: return Op::NEQ;
            case TokKind::LT: return Op::LT; case TokKind::LE: return Op::LE;
            case TokKind::GT: return Op::GT; case TokKind::GE: return Op::GE;
            default: throw std::runtime_error("bad binary op");
        }
    }
};

// Disassembler: prints "offset OPNAME [operand]".
inline std::string disassemble(const Chunk& c) {
    std::string out;
    char buf[64];
    for (std::size_t i = 0; i < c.code.size();) {
        Op op = static_cast<Op>(c.code[i]);
        std::snprintf(buf, sizeof buf, "%04zu %-6s", i, op_name(op));
        out += buf;
        if (op == Op::CONST) {
            uint8_t idx = c.code[i + 1];
            out += " #" + std::to_string(idx) + " = " + to_string(c.constants[idx]);
            i += 2;
        } else {
            i += 1;
        }
        out += "\n";
    }
    return out;
}

}  // namespace ember
