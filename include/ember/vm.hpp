#pragma once
#include <cmath>
#include <ostream>
#include <string>

#include "ember/chunk.hpp"
#include "ember/value.hpp"

namespace ember {

enum class InterpretResult { OK, COMPILE_ERROR, RUNTIME_ERROR };

class VM {
public:
    InterpretResult run(const Chunk& chunk, std::ostream& out) {
        chunk_ = &chunk;
        ip_ = 0;
        sp_ = stack_;
        return dispatch(out);
    }

private:
    static constexpr int STACK_MAX = 256 * 64;
    const Chunk* chunk_ = nullptr;
    std::size_t  ip_ = 0;
    Value stack_[STACK_MAX];
    Value* sp_ = stack_;
    std::string error_;

    void push(Value v) { *sp_++ = v; }
    Value pop()        { return *--sp_; }
    Value peek(int d) const { return sp_[-1 - d]; }

    uint8_t read_byte() { return chunk_->code[ip_++]; }
    Value   read_const(){ return chunk_->constants[read_byte()]; }

    bool runtime_error(std::ostream& out, const std::string& msg) {
        int line = chunk_->lines[ip_ ? ip_ - 1 : 0];
        out << "runtime error [line " << line << "]: " << msg << "\n";
        return false;
    }

    bool binary_num(std::ostream& out, Op op) {
        if (!peek(0).is_number() || !peek(1).is_number())
            return runtime_error(out, "operands must be numbers");
        double b = pop().n, a = pop().n;
        switch (op) {
            case Op::ADD: push(Value::number(a + b)); break;
            case Op::SUB: push(Value::number(a - b)); break;
            case Op::MUL: push(Value::number(a * b)); break;
            case Op::DIV:
                if (b == 0) return runtime_error(out, "division by zero");
                push(Value::number(a / b)); break;
            case Op::MOD:
                if (b == 0) return runtime_error(out, "modulo by zero");
                push(Value::number(std::fmod(a, b))); break;
            case Op::LT: push(Value::boolean(a <  b)); break;
            case Op::LE: push(Value::boolean(a <= b)); break;
            case Op::GT: push(Value::boolean(a >  b)); break;
            case Op::GE: push(Value::boolean(a >= b)); break;
            default: break;
        }
        return true;
    }

    InterpretResult dispatch(std::ostream& out) {
        for (;;) {
            Op op = static_cast<Op>(read_byte());
            switch (op) {
                case Op::CONST: push(read_const()); break;
                case Op::NIL:   push(Value::nil()); break;
                case Op::TRUE:  push(Value::boolean(true)); break;
                case Op::FALSE: push(Value::boolean(false)); break;
                case Op::POP:   pop(); break;
                case Op::ADD: case Op::SUB: case Op::MUL: case Op::DIV: case Op::MOD:
                case Op::LT: case Op::LE: case Op::GT: case Op::GE:
                    if (!binary_num(out, op)) return InterpretResult::RUNTIME_ERROR;
                    break;
                case Op::EQ:  { Value b = pop(), a = pop(); push(Value::boolean(values_equal(a, b))); break; }
                case Op::NEQ: { Value b = pop(), a = pop(); push(Value::boolean(!values_equal(a, b))); break; }
                case Op::NEG:
                    if (!peek(0).is_number()) return (runtime_error(out, "operand must be a number"), InterpretResult::RUNTIME_ERROR);
                    push(Value::number(-pop().n)); break;
                case Op::NOT: push(Value::boolean(pop().is_falsy())); break;
                case Op::PRINT: out << to_string(pop()) << "\n"; break;
                case Op::RETURN: return InterpretResult::OK;
            }
        }
    }
};

}  // namespace ember
