#pragma once
#include <string>

#include "ember/chunk.hpp"
#include "ember/value.hpp"

namespace ember {

enum class ObjType { FUNCTION, STRING, CLOSURE, UPVALUE };

struct Obj {
    ObjType type;
    bool    marked = false;   // GC color bit (Day 12)
    Obj*    next   = nullptr; // intrusive allocation list (Day 12)
};

struct ObjFunction : Obj {
    int         arity = 0;
    Chunk       chunk;
    std::string name;
    ObjFunction() { type = ObjType::FUNCTION; }
};

inline ObjFunction* as_function(Value v) { return reinterpret_cast<ObjFunction*>(v.obj); }

}  // namespace ember

namespace ember {

struct ObjUpvalue : Obj {
    Value*      location;         // points into the stack while open
    Value       closed;           // holds the value once closed
    ObjUpvalue* next_open = nullptr;
    ObjUpvalue() { type = ObjType::UPVALUE; }
};

struct ObjClosure : Obj {
    ObjFunction* fn = nullptr;
    std::vector<ObjUpvalue*> upvalues;
    explicit ObjClosure(ObjFunction* f) : fn(f) { type = ObjType::CLOSURE; }
};

inline ObjClosure* as_closure(Value v) { return reinterpret_cast<ObjClosure*>(v.obj); }

}  // namespace ember
