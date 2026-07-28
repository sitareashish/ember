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

#include <unordered_map>
namespace ember {

struct ObjString : Obj {
    std::string chars;
    uint32_t    hash = 0;
    ObjString() { type = ObjType::STRING; }
};

inline uint32_t fnv1a(const std::string& s) {
    uint32_t h = 2166136261u;
    for (unsigned char c : s) { h ^= c; h *= 16777619u; }
    return h;
}

inline std::unordered_map<std::string, ObjString*>& intern_table() {
    static std::unordered_map<std::string, ObjString*> t; return t;
}
inline ObjString* intern(std::string s) {
    auto it = intern_table().find(s);
    if (it != intern_table().end()) return it->second;
    auto* o = new ObjString(); o->hash = fnv1a(s); o->chars = std::move(s);
    intern_table()[o->chars] = o; return o;
}
inline ObjString* as_string(Value v) { return reinterpret_cast<ObjString*>(v.obj); }

}  // namespace ember
