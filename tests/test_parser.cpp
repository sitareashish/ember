#include <gtest/gtest.h>
#include <ember/lexer.hpp>
#include <ember/parser.hpp>

using namespace ember;

static std::string sexpr(std::string_view s) {
    Parser p(Lexer(s).tokenize());
    return to_sexpr(*p.parse_expression());
}

TEST(Parser, Literal)            { EXPECT_EQ(sexpr("42"), "42"); }
TEST(Parser, PrecedenceMulOverAdd){ EXPECT_EQ(sexpr("1 + 2 * 3"), "(+ 1 (* 2 3))"); }
TEST(Parser, ParensOverride)     { EXPECT_EQ(sexpr("(1 + 2) * 3"), "(* (+ 1 2) 3)"); }
TEST(Parser, LeftAssocSub)       { EXPECT_EQ(sexpr("1 - 2 - 3"), "(- (- 1 2) 3)"); }
TEST(Parser, UnaryBindsTight)    { EXPECT_EQ(sexpr("-1 + 2"), "(+ (- 1) 2)"); }
TEST(Parser, NotUnary)           { EXPECT_EQ(sexpr("not a and b"), "(and (not a) b)"); }
TEST(Parser, ComparisonBelowAdd) { EXPECT_EQ(sexpr("1 + 2 < 3"), "(< (+ 1 2) 3)"); }
TEST(Parser, EqualityBelowCompare){ EXPECT_EQ(sexpr("a < b == c"), "(== (< a b) c)"); }
TEST(Parser, OrBelowAnd)         { EXPECT_EQ(sexpr("a or b and c"), "(or a (and b c))"); }
TEST(Parser, CallBindsTightest)  { EXPECT_EQ(sexpr("f(1) + 2"), "(+ (call f 1) 2)"); }
TEST(Parser, NestedCalls)        { EXPECT_EQ(sexpr("f(g(1), 2)"), "(call f (call g 1) 2)"); }
TEST(Parser, ChainedMixed)       { EXPECT_EQ(sexpr("1 + 2 * 3 - 4 / 2"), "(- (+ 1 (* 2 3)) (/ 4 2))"); }

TEST(Parser, ProgramParsesStatements) {
    Parser p(Lexer("let x = 1 + 2\nprint(x)").tokenize());
    auto prog = p.parse_program();
    ASSERT_EQ(prog.size(), 2u);
    EXPECT_TRUE(std::holds_alternative<LetStmt>(prog[0]->node));
    EXPECT_TRUE(std::holds_alternative<PrintStmt>(prog[1]->node));
}

TEST(Parser, UnexpectedTokenThrows) {
    Parser p(Lexer("1 +").tokenize());
    EXPECT_THROW(p.parse_expression(), ParseError);
}
