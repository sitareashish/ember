#include <gtest/gtest.h>
#include <sstream>
#include <ember/interpret.hpp>

using namespace ember;

static std::string run(std::string_view src) {
    std::ostringstream os;
    interpret(src, os);
    return os.str();
}

TEST(VM, AcceptancePrintArithmetic) {
    EXPECT_EQ(run("print(1 + 2 * 3)"), "7\n");   // the milestone
}
TEST(VM, Precedence)   { EXPECT_EQ(run("print((1 + 2) * 3)"), "9\n"); }
TEST(VM, Subtraction)  { EXPECT_EQ(run("print(10 - 3 - 2)"), "5\n"); }
TEST(VM, Division)     { EXPECT_EQ(run("print(20 / 4 / 5)"), "1\n"); }
TEST(VM, Modulo)       { EXPECT_EQ(run("print(17 % 5)"), "2\n"); }
TEST(VM, UnaryNeg)     { EXPECT_EQ(run("print(-3 + 5)"), "2\n"); }
TEST(VM, Comparison)   { EXPECT_EQ(run("print(2 < 3)"), "true\n"); }
TEST(VM, Equality)     { EXPECT_EQ(run("print(2 == 2)"), "true\n"); }
TEST(VM, NotFalsy)     { EXPECT_EQ(run("print(not nil)"), "true\n"); }
TEST(VM, BoolLiteral)  { EXPECT_EQ(run("print(true)"), "true\n"); }

TEST(VM, TypeErrorReported) {
    std::string o = run("print(1 + true)");
    EXPECT_NE(o.find("operands must be numbers"), std::string::npos);
}
TEST(VM, DivideByZeroReported) {
    std::string o = run("print(1 / 0)");
    EXPECT_NE(o.find("division by zero"), std::string::npos);
}
