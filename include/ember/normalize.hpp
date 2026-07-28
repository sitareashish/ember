#pragma once
#include <string>
#include <ember/interpret.hpp>
#include <sstream>
namespace ember {
// Run source through the C++ VM and return normalized stdout, or an error class.
inline std::string run_cpp_normalized(const std::string& src) {
    std::ostringstream o;
    auto r = interpret(src, o);
    if (r == InterpretResult::COMPILE_ERROR) return "<CompileError>";
    if (r == InterpretResult::RUNTIME_ERROR) {
        // collapse any runtime error to a class tag for cross-impl comparison
        std::string s = o.str();
        if (s.find("two numbers or two strings") != std::string::npos) return "<TypeError>";
        if (s.find("undefined") != std::string::npos)                 return "<NameError>";
        if (s.find("stack overflow") != std::string::npos)            return "<StackOverflow>";
        return "<RuntimeError>";
    }
    return o.str();
}
}  // namespace ember
