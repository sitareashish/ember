#include <cstdio>
#include <sstream>
#include <ember/interpret.hpp>
// Allocate ~1M closures/strings with steady churn, then print pause percentiles.
int main() {
    std::ostringstream o;
    const char* p =
      "let mk = fn(n){ return fn(){ return n } }\n"
      "let keep = mk(0)\n"
      "let i = 0\n"
      "while i < 1000000 { let g = mk(i)  let s = \"o\" + \"k\"  i = i + 1 }\n"
      "print(i)\n";
    ember::VM vm;
    ember::interpret_on(vm, p, o);   // variant that reuses a VM so we can read stats
    const auto& h = vm.gc_pauses();
    std::printf("GC pauses: p50=%lluus p99=%luus p99.9=%luus (n=%llu)\n",
        (unsigned long)(h.percentile(50)/1000), (unsigned long)(h.percentile(99)/1000),
        (unsigned long)(h.percentile(99.9)/1000), (unsigned long long)h.count);
    return 0;
}
