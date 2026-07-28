# Changelog

## v1.0.0 — 2026-08-10
First stable release of Ember.
- Lexer, Pratt parser, single-pass bytecode compiler, stack VM
- Variables (locals + globals), full control flow, functions & recursion
- Closures with open/closed upvalues
- Heap strings with interning; cross-type equality; strict truthiness
- Precise mark-sweep GC (self-tuning trigger, write-barrier hook, stress mode)
- Computed-goto dispatch (~3x over a tree-walker)
- Differential fuzzer vs Python reference (100K+ cases, seed-replayable)
- Google Benchmark suite + HDR GC-pause histograms
- 76 unit tests; GCC/Clang x Debug/Release CI; ASan/UBSan clean
