#include <gtest/gtest.h>
#include <sstream>
#include <ember/interpret.hpp>
using namespace ember;
static std::string run(std::string_view s){ std::ostringstream o; interpret(s,o); return o.str(); }

static const char* COUNTER =
  "let make_counter = fn() { let count = 0\n"
  "  return fn() { count = count + 1  return count } }\n"
  "let c = make_counter()\nprint(c())\nprint(c())\nprint(c())\n";

TEST(Closure, CounterRemembers) { EXPECT_EQ(run(COUNTER), "1\n2\n3\n"); }

TEST(Closure, IndependentInstances) {
    EXPECT_EQ(run(std::string(COUNTER) + "let d = make_counter()\nprint(d())\nprint(c())\n"),
              "1\n2\n3\n1\n4\n");
}
TEST(Closure, CapturesParameter) {
    EXPECT_EQ(run("let adder = fn(x) { return fn(y) { return x + y } }\nprint(adder(3)(4))"), "7\n");
}
TEST(Closure, SharedCapture) {
    EXPECT_EQ(run(
      "let pair = fn() { let n = 0\n"
      "  let inc = fn() { n = n + 1 }\n"
      "  let get = fn() { return n }\n"
      "  inc()  inc()  return get() }\nprint(pair())"), "2\n");
}
