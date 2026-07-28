#include <gtest/gtest.h>
#include <sstream>
#include <ember/interpret.hpp>
using namespace ember;
static std::string run(std::string_view s){ std::ostringstream o; interpret(s,o); return o.str(); }

TEST(Fn, CallSimple) {
    EXPECT_EQ(run("let add = fn(a, b) { return a + b }\nprint(add(2, 3))"), "5\n");
}
TEST(Fn, NoExplicitReturnIsNil) {
    EXPECT_EQ(run("let f = fn() { }\nprint(f())"), "nil\n");
}
TEST(Fn, Recursion) {
    EXPECT_EQ(run("let fib = fn(n) { if n < 2 { return n } return fib(n-1) + fib(n-2) }\nprint(fib(10))"), "55\n");
}
TEST(Fn, AcceptanceFib30) {
    EXPECT_EQ(run("let fib = fn(n) { if n < 2 { return n } return fib(n-1) + fib(n-2) }\nprint(fib(30))"), "832040\n");
}
TEST(Fn, ArityMismatchError) {
    EXPECT_NE(run("let f = fn(a){ return a }\nprint(f(1,2))").find("expected 1 args"), std::string::npos);
}
TEST(Fn, CallNonFunctionError) {
    EXPECT_NE(run("print(3(4))").find("can only call functions"), std::string::npos);
}
