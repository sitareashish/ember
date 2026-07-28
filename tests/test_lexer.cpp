#include <gtest/gtest.h>
#include <ember/lexer.hpp>

using namespace ember;

static std::vector<Token> lex(std::string_view s) { return Lexer(s).tokenize(); }

TEST(Lexer, EmptyIsJustEnd) {
    auto t = lex("");
    ASSERT_EQ(t.size(), 1u);
    EXPECT_EQ(t[0].kind, TokKind::END);
}

TEST(Lexer, SingleNumber) {
    auto t = lex("42");
    EXPECT_EQ(t[0].kind, TokKind::NUMBER);
    EXPECT_DOUBLE_EQ(t[0].number, 42.0);
}

TEST(Lexer, FloatNumber) {
    auto t = lex("3.14");
    EXPECT_EQ(t[0].kind, TokKind::NUMBER);
    EXPECT_DOUBLE_EQ(t[0].number, 3.14);
}

TEST(Lexer, KeywordsVsIdent) {
    auto t = lex("if iffy let");
    EXPECT_EQ(t[0].kind, TokKind::IF);
    EXPECT_EQ(t[1].kind, TokKind::IDENT);
    EXPECT_EQ(t[1].lexeme, "iffy");
    EXPECT_EQ(t[2].kind, TokKind::LET);
}

TEST(Lexer, MaximalMunchTwoChar) {
    auto t = lex("== != <= >= < > =");
    EXPECT_EQ(t[0].kind, TokKind::EQ);
    EXPECT_EQ(t[1].kind, TokKind::NEQ);
    EXPECT_EQ(t[2].kind, TokKind::LE);
    EXPECT_EQ(t[3].kind, TokKind::GE);
    EXPECT_EQ(t[4].kind, TokKind::LT);
    EXPECT_EQ(t[5].kind, TokKind::GT);
    EXPECT_EQ(t[6].kind, TokKind::ASSIGN);
}

TEST(Lexer, StringLiteral) {
    auto t = lex("\"hello\"");
    EXPECT_EQ(t[0].kind, TokKind::STRING);
    EXPECT_EQ(t[0].lexeme, "hello");
}

TEST(Lexer, UnterminatedStringIsError) {
    auto t = lex("\"oops");
    EXPECT_EQ(t[0].kind, TokKind::ERROR);
}

TEST(Lexer, SkipsCommentsAndTracksLines) {
    auto t = lex("1 // comment\n2");
    EXPECT_EQ(t[0].kind, TokKind::NUMBER);
    EXPECT_EQ(t[0].line, 1);
    EXPECT_EQ(t[1].kind, TokKind::NUMBER);
    EXPECT_EQ(t[1].line, 2);
}

TEST(Lexer, FullExpression) {
    auto t = lex("let x = 1 + 2 * 3");
    ASSERT_EQ(t.size(), 9u);  // let x = 1 + 2 * 3 END
    EXPECT_EQ(t[0].kind, TokKind::LET);
    EXPECT_EQ(t[1].kind, TokKind::IDENT);
    EXPECT_EQ(t[2].kind, TokKind::ASSIGN);
    EXPECT_EQ(t[3].kind, TokKind::NUMBER);
    EXPECT_EQ(t[4].kind, TokKind::PLUS);
    EXPECT_EQ(t[8].kind, TokKind::END);
}
