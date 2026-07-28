#include <gtest/gtest.h>
#include <sstream>
#include <ember/interpret.hpp>
using namespace ember;
static std::string run(std::string_view s){ std::ostringstream o; interpret(s,o); return o.str(); }

TEST(Vars, GlobalDefineAndUse){ EXPECT_EQ(run("let x = 10\nprint(x + 5)"), "15\n"); }
TEST(Vars, GlobalReassign)   { EXPECT_EQ(run("let x = 1\nx = 2\nprint(x)"), "2\n"); }
TEST(Vars, Chained)          { EXPECT_EQ(run("let x = 10\nlet y = x * 2\nprint(y + 1)"), "21\n"); }
TEST(Vars, UndefinedIsError) { EXPECT_NE(run("print(nope)").find("undefined variable"), std::string::npos); }
TEST(Vars, LocalsInBlock)    { EXPECT_EQ(run("let a = 1\n{ let a = 99\nprint(a) }\nprint(a)"), "99\n1\n"); }
