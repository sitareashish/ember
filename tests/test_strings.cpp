#include <gtest/gtest.h>
#include <sstream>
#include <ember/interpret.hpp>
using namespace ember;
static std::string run(std::string_view s){ std::ostringstream o; interpret(s,o); return o.str(); }

TEST(Str, Print)        { EXPECT_EQ(run("print(\"hello\")"), "hello\n"); }
TEST(Str, Concat)       { EXPECT_EQ(run("print(\"foo\" + \"bar\")"), "foobar\n"); }
TEST(Str, EqualInterned){ EXPECT_EQ(run("print(\"ab\" == \"a\" + \"b\")"), "true\n"); }
TEST(Str, CrossTypeNeq) { EXPECT_EQ(run("print(1 == \"1\")"), "false\n"); }
TEST(Sem, Truthiness)   { EXPECT_EQ(run("if 0 { print(\"t\") } else { print(\"f\") }"), "t\n"); }
TEST(Sem, NilFalsy)     { EXPECT_EQ(run("if nil { print(\"t\") } else { print(\"f\") }"), "f\n"); }
TEST(Sem, AddTypeError) { EXPECT_NE(run("print(1 + \"x\")").find("two numbers or two strings"), std::string::npos); }
