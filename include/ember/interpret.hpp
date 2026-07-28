#pragma once
#include <ostream>
#include <string_view>

#include "ember/compiler.hpp"
#include "ember/lexer.hpp"
#include "ember/parser.hpp"
#include "ember/vm.hpp"

namespace ember {

inline InterpretResult interpret(std::string_view src, std::ostream& out) {
    try {
        Parser parser(Lexer(src).tokenize());
        auto program = parser.parse_program();
        Compiler compiler;
        Chunk chunk = compiler.compile(program);
        VM vm;
        return vm.run(chunk, out);
    } catch (const ParseError& e) {
        out << "parse error [line " << e.line << "]: " << e.what() << "\n";
        return InterpretResult::COMPILE_ERROR;
    } catch (const std::exception& e) {
        out << "compile error: " << e.what() << "\n";
        return InterpretResult::COMPILE_ERROR;
    }
}

}  // namespace ember
