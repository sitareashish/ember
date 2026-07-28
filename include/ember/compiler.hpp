#pragma once
#include <stdexcept>
#include <string>
#include <vector>

#include "ember/ast.hpp"
#include "ember/chunk.hpp"

namespace ember {

struct CompileError : std::runtime_error {
    int line;
    CompileError(std::string m, int l) : std::runtime_error(std::move(m)), line(l) {}
};

struct Local { std::string name; int depth; bool initialized; };

class Compiler {
public:
    Chunk compile(const std::vector<StmtPtr>& program) {
        locals_.push_back({"", 0, true});   // reserve slot 0
        for (auto& s : program) stmt(*s);
        chunk_.write(Op::RETURN, 0);
        return std::move(chunk_);
    }

private:
    Chunk chunk_;
    std::vector<Local> locals_;
    int scope_depth_ = 0;

    void emit(Op op, int line) { chunk_.write(op, line); }
    void emit_operand(Op op, uint8_t b, int line) { chunk_.write(op, line); chunk_.write_byte(b, line); }
    void emit_const(Value v, int line) { emit_operand(Op::CONST, (uint8_t)chunk_.add_constant(v), line); }
    uint8_t name_const(const std::string& s) { return (uint8_t)chunk_.add_constant(make_str_placeholder(s)); }

    // Day 6: globals keyed by name; we store the name string in the constant pool
    // as a NUMBER-indexed handle. To keep Value simple pre-objects, we intern
    // names in a side table and store the index as a NUMBER constant.
    std::vector<std::string> names_;
    Value make_str_placeholder(const std::string& s) {
        names_.push_back(s);
        return Value::number((double)(names_.size() - 1));
    }
public:
    const std::vector<std::string>& names() const { return names_; }
private:

    void begin_scope() { scope_depth_++; }
    void end_scope(int line) {
        scope_depth_--;
        while (locals_.size() > 1 && locals_.back().depth > scope_depth_) {
            emit(Op::POP, line);
            locals_.pop_back();
        }
    }

    int resolve_local(const std::string& name, int line) {
        for (int i = (int)locals_.size() - 1; i >= 1; --i) {
            if (locals_[i].name == name) {
                if (!locals_[i].initialized)
                    throw CompileError("cannot read local '" + name + "' in its own initializer", line);
                return i;
            }
        }
        return -1;
    }

    void declare_local(const std::string& name, int line) {
        for (int i = (int)locals_.size() - 1; i >= 1; --i) {
            if (locals_[i].depth < scope_depth_) break;
            if (locals_[i].name == name)
                throw CompileError("'" + name + "' already declared in this scope", line);
        }
        locals_.push_back({name, scope_depth_, false});
    }

    void stmt(const Stmt& s) {
        std::visit([&](const auto& n) {
            using T = std::decay_t<decltype(n)>;
            if constexpr (std::is_same_v<T, PrintStmt>) { expr(*n.expr); emit(Op::PRINT, s.line); }
            else if constexpr (std::is_same_v<T, ExprStmt>) { expr(*n.expr); emit(Op::POP, s.line); }
            else if constexpr (std::is_same_v<T, LetStmt>) let_stmt(n, s.line);
            else if constexpr (std::is_same_v<T, AssignStmt>) assign_stmt(n, s.line);
            else if constexpr (std::is_same_v<T, Block>) {
                begin_scope(); for (auto& st : n.stmts) stmt(*st); end_scope(s.line);
            }
            else throw CompileError("statement not supported until a later day", s.line);
        }, s.node);
    }

    void let_stmt(const LetStmt& n, int line) {
        if (scope_depth_ > 0) {
            declare_local(n.name, line);
            if (n.init) expr(*n.init); else emit(Op::NIL, line);
            locals_.back().initialized = true;   // slot stays on stack = the local
        } else {
            if (n.init) expr(*n.init); else emit(Op::NIL, line);
            emit_operand(Op::DEFINE_GLOBAL, name_const(n.name), line);
        }
    }

    void assign_stmt(const AssignStmt& n, int line) {
        expr(*n.value);
        int slot = resolve_local(n.name, line);
        if (slot >= 0) emit_operand(Op::STORE_LOCAL, (uint8_t)slot, line);
        else           emit_operand(Op::STORE_GLOBAL, name_const(n.name), line);
    }

    void expr(const Expr& e) {
        std::visit([&](const auto& n) {
            using T = std::decay_t<decltype(n)>;
            if constexpr (std::is_same_v<T, NumLit>) emit_const(Value::number(n.value), e.line);
            else if constexpr (std::is_same_v<T, BoolLit>) emit(n.value ? Op::TRUE : Op::FALSE, e.line);
            else if constexpr (std::is_same_v<T, NilLit>) emit(Op::NIL, e.line);
            else if constexpr (std::is_same_v<T, Var>) {
                int slot = resolve_local(n.name, e.line);
                if (slot >= 0) emit_operand(Op::LOAD_LOCAL, (uint8_t)slot, e.line);
                else           emit_operand(Op::LOAD_GLOBAL, name_const(n.name), e.line);
            }
            else if constexpr (std::is_same_v<T, Unary>) { expr(*n.rhs); emit(n.op == TokKind::MINUS ? Op::NEG : Op::NOT, e.line); }
            else if constexpr (std::is_same_v<T, Binary>) { expr(*n.lhs); expr(*n.rhs); emit(binop(n.op), e.line); }
            else throw CompileError("expression not supported until a later day", e.line);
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
            default: throw CompileError("bad binary op", 0);
        }
    }
};

}  // namespace ember
