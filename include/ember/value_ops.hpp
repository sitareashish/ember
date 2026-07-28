#pragma once
#include "ember/value.hpp"
#include "ember/object.hpp"
namespace ember {

inline bool values_equal(Value a, Value b) {
    if (a.tag != b.tag) return false;
    switch (a.tag) {
        case Tag::NIL:    return true;
        case Tag::BOOL:   return a.b == b.b;
        case Tag::NUMBER: return a.n == b.n;
        case Tag::OBJECT: return a.obj == b.obj;   // interned strings => ptr eq
    }
    return false;
}

inline std::string to_display(Value v) {
    switch (v.tag) {
        case Tag::NIL:    return "nil";
        case Tag::BOOL:   return v.b ? "true" : "false";
        case Tag::NUMBER: { std::string s = std::to_string(v.n);
            if (s.find('.') != std::string::npos) { s.erase(s.find_last_not_of('0')+1); if (s.back()=='.') s.pop_back(); }
            return s; }
        case Tag::OBJECT: return as_string(v)->chars;
    }
    return "?";
}

}  // namespace ember
