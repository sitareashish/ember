#include <gtest/gtest.h>
#include <sstream>
#include <ember/interpret.hpp>
using namespace ember;
static std::string run(std::string_view s){ std::ostringstream o; interpret(s,o); return o.str(); }

TEST(Flow, IfTrue)   { EXPECT_EQ(run("if 1 < 2 { print(10) }"), "10\n"); }
TEST(Flow, IfFalse)  { EXPECT_EQ(run("if 1 > 2 { print(10) }"), ""); }
TEST(Flow, IfElse)   { EXPECT_EQ(run("if false { print(1) } else { print(2) }"), "2\n"); }
TEST(Flow, WhileLoop){ EXPECT_EQ(run("let i = 0\nwhile i < 5 { print(i)\ni = i + 1 }"), "0\n1\n2\n3\n4\n"); }
TEST(Flow, AndShortCircuit){ EXPECT_EQ(run("print(false and 1)"), "false\n"); }
TEST(Flow, OrShortCircuit) { EXPECT_EQ(run("print(true or 1)"), "true\n"); }
TEST(Flow, NestedLoopSum) {
    EXPECT_EQ(run("let s = 0\nlet i = 1\nwhile i <= 3 { s = s + i\ni = i + 1 }\nprint(s)"), "6\n");
}
