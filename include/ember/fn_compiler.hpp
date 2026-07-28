#pragma once
// Day 8 layers function compilation on top of the Day 6/7 Compiler by treating
// each fn body as a nested compile with its own locals table and chunk.
// See compiler.hpp; here we document the call/return codegen contract:
//
//   Call expr:   compile callee; compile each arg; emit CALL <argc>
//   fn literal:  compile params as locals 1..arity into a fresh ObjFunction,
//                emit body, ensure trailing "return nil", store fn as a constant,
//                and emit CONST <fn> in the enclosing chunk.
//   return stmt: compile value (or NIL), emit RETURN.
//
// The full mechanical patch is applied by build_day8.py below.
