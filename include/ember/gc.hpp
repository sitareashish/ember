#pragma once
#include <vector>
#include "ember/object.hpp"
#include "ember/value.hpp"

namespace ember {

struct VM;  // fwd; defined in vm.hpp

struct GC {
    Obj*              objects = nullptr;   // every allocated object
    std::vector<Obj*> gray;                // worklist of gray objects
    std::size_t       bytes_allocated = 0;
    std::size_t       next_gc = 1024 * 1024;
#ifdef EMBER_STRESS_GC
    bool              stress = true;       // collect on every alloc (Day 13)
#else
    bool              stress = false;
#endif

    // central allocator: constructs T, links it onto the object list
    template <class T, class... Args>
    T* alloc(Args&&... args) {
        T* o = new T(std::forward<Args>(args)...);
        o->next = objects; objects = o;
        bytes_allocated += sizeof(T);
        return o;
    }

    // ---- MARK PHASE ----
    void mark_object(Obj* o) {
        if (!o || o->marked) return;
        o->marked = true;
        gray.push_back(o);
    }
    void mark_value(Value v) { if (v.is_object()) mark_object(v.obj); }

    void blacken(Obj* o) {
        switch (o->type) {
            case ObjType::STRING: break;                 // no outgoing refs
            case ObjType::UPVALUE:
                mark_value(static_cast<ObjUpvalue*>(o)->closed); break;
            case ObjType::FUNCTION: {
                auto* fn = static_cast<ObjFunction*>(o);
                for (auto& c : fn->chunk.constants) mark_value(c);
                break;
            }
            case ObjType::CLOSURE: {
                auto* cl = static_cast<ObjClosure*>(o);
                mark_object(cl->fn);
                for (auto* uv : cl->upvalues) mark_object(uv);
                break;
            }
        }
    }

    void trace_references() {
        while (!gray.empty()) { Obj* o = gray.back(); gray.pop_back(); blacken(o); }
    }

    // mark_roots + collect live in vm.hpp where VM internals are visible.
};

}  // namespace ember
