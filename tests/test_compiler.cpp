#include <gtest/gtest.h>
#include <ember/compiler.hpp>
#include <ember/lexer.hpp>
#include <ember/parser.hpp>

using namespace ember;

static Chunk compile(std::string_view src) {
    Parser p(Lexer(src).tokenize());
    Compiler c;
    return c.compile(p.parse_program());
}

TEST(Compiler, ConstEmitsConstOpcode) {
    Chunk ch = compile("print(42)");
    EXPECT_EQ(static_cast<Op>(ch.code[0]), Op::CONST);
    EXPECT_EQ(static_cast<Op>(ch.code[2]), Op::PRINT);
    ASSERT_EQ(ch.constants.size(), 1u);
    EXPECT_DOUBLE_EQ(ch.constants[0].n, 42.0);
}

TEST(Compiler, PostorderForBinary) {
    // 1 + 2 * 3 -> CONST CONST CONST MUL ADD PRINT
    Chunk ch = compile("print(1 + 2 * 3)");
    std::vector<Op> ops;
    for (std::size_t i = 0; i < ch.code.size();) {
        Op op = static_cast<Op>(ch.code[i]);
        ops.push_back(op);
        i += (op == Op::CONST) ? 2 : 1;
    }
    std::vector<Op> want = {Op::CONST, Op::CONST, Op::CONST, Op::MUL, Op::ADD, Op::PRINT, Op::RETURN};
    EXPECT_EQ(ops, want);
}

TEST(Compiler, StackEffectBalances) {
    Chunk ch = compile("print(1 + 2 * 3 - 4)");
    int depth = 0, maxd = 0;
    for (std::size_t i = 0; i < ch.code.size();) {
        Op op = static_cast<Op>(ch.code[i]);
        depth += stack_effect(op);
        EXPECT_GE(depth, 0) << "stack underflow at " << i;
        maxd = std::max(maxd, depth);
        i += (op == Op::CONST) ? 2 : 1;
    }
    EXPECT_EQ(depth, 0);   // balanced program
    EXPECT_GT(maxd, 0);
}

TEST(Compiler, UnaryNeg) {
    Chunk ch = compile("print(-5)");
    EXPECT_EQ(static_cast<Op>(ch.code[0]), Op::CONST);
    EXPECT_EQ(static_cast<Op>(ch.code[2]), Op::NEG);
}

TEST(Compiler, DisassemblerReadable) {
    Chunk ch = compile("print(1 + 2)");
    std::string dis = disassemble(ch);
    EXPECT_NE(dis.find("CONST"), std::string::npos);
    EXPECT_NE(dis.find("ADD"), std::string::npos);
    EXPECT_NE(dis.find("PRINT"), std::string::npos);
}
