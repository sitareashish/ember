#pragma once
#include <cstdint>
#include <string>

namespace ember {

enum class Tag : uint8_t { NIL, BOOL, NUMBER };

struct Value {
    Tag tag = Tag::NIL;
    union { bool b; double n; };
    Value() : tag(Tag::NIL), n(0) {}
    static Value nil()          { return Value{}; }
    static Value boolean(bool x){ Value v; v.tag = Tag::BOOL; v.b = x; return v; }
    static Value number(double x){ Value v; v.tag = Tag::NUMBER; v.n = x; return v; }

    bool is_number() const { return tag == Tag::NUMBER; }
    bool is_bool()   const { return tag == Tag::BOOL; }
    bool is_nil()    const { return tag == Tag::NIL; }
    bool is_falsy()  const { return tag == Tag::NIL || (tag == Tag::BOOL && !b); }
};

inline bool values_equal(const Value& a, const Value& b) {
    if (a.tag != b.tag) return false;
    switch (a.tag) {
        case Tag::NIL:    return true;
        case Tag::BOOL:   return a.b == b.b;
        case Tag::NUMBER: return a.n == b.n;
    }
    return false;
}

inline std::string to_string(const Value& v) {
    switch (v.tag) {
        case Tag::NIL:  return "nil";
        case Tag::BOOL: return v.b ? "true" : "false";
        case Tag::NUMBER: {
            double d = v.n;
            if (d == static_cast<long long>(d)) return std::to_string(static_cast<long long>(d));
            std::string s = std::to_string(d);
            // trim trailing zeros for shortest round-trip-ish output
            s.erase(s.find_last_not_of('0') + 1, std::string::npos);
            if (!s.empty() && s.back() == '.') s.pop_back();
            return s;
        }
    }
    return "?";
}

}  // namespace ember
