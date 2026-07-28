#include <gtest/gtest.h>
#include <ember/gc.hpp>
#include <ember/object.hpp>
#include <sstream>
#include <ember/interpret.hpp>
using namespace ember;
static std::string run(std::string_view s){ std::ostringstream o; interpret(s,o); return o.str(); }

TEST(GCSweep, FreesWhiteKeepsBlack) {
    GC gc;
    auto* keep = gc.alloc<ObjString>(); keep->marked = true;   // pretend reachable
    gc.alloc<ObjString>();                                     // white -> should die
    gc.sweep();
    int n = 0; for (Obj* o = gc.objects; o; o = o->next) ++n;
    EXPECT_EQ(n, 1);
    EXPECT_FALSE(gc.objects->marked);   // survivor unmarked for next cycle
}

TEST(GCSweep, ThresholdGrows) {
    GC gc; gc.bytes_allocated = 5000; gc.update_threshold();
    EXPECT_GT(gc.next_gc, 5000u);
}

// Under stress-GC this program collects on every allocation yet stays correct.
TEST(GCSweep, CorrectUnderHeavyAllocation) {
    EXPECT_EQ(run(
      "let make = fn(n) { return fn() { return n } }\n"
      "let g = make(7)\n"
      "let s = \"\"\n"
      "let i = 0\n"
      "while i < 50 { s = s + \"x\"  i = i + 1 }\n"
      "print(g())\n"), "7\n");
}
