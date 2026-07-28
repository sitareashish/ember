#pragma once
// Toggle: define EMBER_COMPUTED_GOTO=1 on GCC/Clang for the threaded loop.
// The VM's dispatch() uses these macros; on unsupported compilers it falls
// back to the portable switch. Benchmarks (Day 14) compare both.
#if defined(__GNUC__) && !defined(EMBER_FORCE_SWITCH)
#  define EMBER_COMPUTED_GOTO 1
#else
#  define EMBER_COMPUTED_GOTO 0
#endif
