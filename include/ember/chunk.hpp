#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "ember/value.hpp"

namespace ember {

enum class Op : uint8_t {
    CONST, NIL, TRUE, FALSE, POP,
    ADD, SUB, MUL, DIV, MOD, NEG, NOT,
    EQ, NEQ, LT, LE, GT, GE,
    PRINT, RETURN,
};

struct Chunk {
    std::vector<uint8_t> code;
    std::vector<Value>   constants;
    std::vector<int>     lines;

    void write(Op op, int line)     { code.push_back(static_cast<uint8_t>(op)); lines.push_back(line); }
    void write_byte(uint8_t b, int line) { code.push_back(b); lines.push_back(line); }
    int  add_constant(Value v)      { constants.push_back(v); return static_cast<int>(constants.size()) - 1; }
};

// Static stack effect per opcode (defends Disaster C).
inline int stack_effect(Op op) {
    switch (op) {
        case Op::CONST: case Op::NIL: case Op::TRUE: case Op::FALSE: return +1;
        case Op::POP: case Op::ADD: case Op::SUB: case Op::MUL: case Op::DIV:
        case Op::MOD: case Op::EQ: case Op::NEQ: case Op::LT: case Op::LE:
        case Op::GT: case Op::GE: case Op::PRINT: return -1;
        case Op::NEG: case Op::NOT: return 0;
        case Op::RETURN: return 0;
    }
    return 0;
}

inline const char* op_name(Op op) {
    switch (op) {
        case Op::CONST: return "CONST"; case Op::NIL: return "NIL";
        case Op::TRUE: return "TRUE"; case Op::FALSE: return "FALSE";
        case Op::POP: return "POP"; case Op::ADD: return "ADD";
        case Op::SUB: return "SUB"; case Op::MUL: return "MUL";
        case Op::DIV: return "DIV"; case Op::MOD: return "MOD";
        case Op::NEG: return "NEG"; case Op::NOT: return "NOT";
        case Op::EQ: return "EQ"; case Op::NEQ: return "NEQ";
        case Op::LT: return "LT"; case Op::LE: return "LE";
        case Op::GT: return "GT"; case Op::GE: return "GE";
        case Op::PRINT: return "PRINT"; case Op::RETURN: return "RETURN";
    }
    return "?";
}

}  // namespace ember
