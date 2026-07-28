#include <benchmark/benchmark.h>
#include <sstream>
#include <ember/interpret.hpp>
using namespace ember;
static void run(const char* src){ std::ostringstream o; interpret(src, o); benchmark::DoNotOptimize(o); }

static void BM_Fib30(benchmark::State& st) {
    const char* p = "let fib = fn(n){ if n<2 { return n } return fib(n-1)+fib(n-2) }\nprint(fib(30))";
    for (auto _ : st) run(p);
}
BENCHMARK(BM_Fib30)->Unit(benchmark::kMillisecond);

static void BM_Loop1e6(benchmark::State& st) {
    const char* p = "let i=0\nlet s=0\nwhile i<1000000 { s=s+i  i=i+1 }\nprint(s)";
    for (auto _ : st) run(p);
}
BENCHMARK(BM_Loop1e6)->Unit(benchmark::kMillisecond);

static void BM_ClosureAlloc(benchmark::State& st) {
    const char* p = "let mk=fn(n){ return fn(){ return n } }\nlet i=0\n"
                    "while i<100000 { let g=mk(i)  i=i+1 }\nprint(i)";
    for (auto _ : st) run(p);
}
BENCHMARK(BM_ClosureAlloc)->Unit(benchmark::kMillisecond);

BENCHMARK_MAIN();
