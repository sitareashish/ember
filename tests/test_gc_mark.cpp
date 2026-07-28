#include <gtest/gtest.h>
#include <ember/gc.hpp>
#include <ember/object.hpp>
using namespace ember;

TEST(GCMark, MarksReachableClosureGraph) {
    GC gc;
    auto* fn  = gc.alloc<ObjFunction>();
    auto* cl  = gc.alloc<ObjClosure>(fn);
    auto* uv  = gc.alloc<ObjUpvalue>();
    uv->closed = Value::number(42); uv->location = &uv->closed;
    cl->upvalues.push_back(uv);
    auto* garbage = gc.alloc<ObjString>();  // unreferenced

    // root = the closure only
    gc.mark_object(cl);
    gc.trace_references();

    EXPECT_TRUE(cl->marked);
    EXPECT_TRUE(fn->marked);
    EXPECT_TRUE(uv->marked);
    EXPECT_FALSE(garbage->marked);   // proves precise reachability
}

TEST(GCMark, EveryAllocIsOnTheList) {
    GC gc;
    gc.alloc<ObjString>(); gc.alloc<ObjString>(); gc.alloc<ObjFunction>();
    int n = 0; for (Obj* o = gc.objects; o; o = o->next) ++n;
    EXPECT_EQ(n, 3);
}
