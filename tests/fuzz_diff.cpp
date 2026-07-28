#include <rapidcheck.h>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <ember/normalize.hpp>

// ---- tiny grammar-directed generator over a fixed variable pool ----
struct Gen {
    rc::Random& rng;
    std::vector<std::string> vars{"a", "b", "c"};
    int pick(int n) { return (int)(rng.next() % (uint64_t)n); }

    std::string ident()  { return vars[pick((int)vars.size())]; }
    std::string literal(){ return std::to_string(pick(20) - 5); }

    std::string expr(int depth) {
        if (depth <= 0) return pick(2) ? literal() : ident();
        switch (pick(5)) {
            case 0: return literal();
            case 1: return ident();
            case 2: { static const char* op[] = {"+","-","*"};
                      return "(" + expr(depth-1) + op[pick(3)] + expr(depth-1) + ")"; }
            case 3: return "(" + expr(depth-1) + (pick(2)?"<":"==") + expr(depth-1) + ")";
            default:return "(" + expr(depth-1) + (pick(2)?" and ":" or ") + expr(depth-1) + ")";
        }
    }
    std::string program(int depth) {
        std::string s;
        for (auto& v : vars) s += "let " + v + " = " + literal() + "\n";
        int stmts = 1 + pick(4);
        for (int i = 0; i < stmts; ++i) {
            if (pick(3) == 0) s += ident() + " = " + expr(depth) + "\n";
            else              s += "print(" + expr(depth) + ")\n";
        }
        return s;
    }
};

// ---- shell out to the Python reference and normalize identically ----
static std::string run_python_normalized(const std::string& src) {
    FILE* f = fopen("/tmp/ember_fuzz.ember", "w"); fwrite(src.data(), 1, src.size(), f); fclose(f);
    std::array<char, 4096> buf{}; std::string out;
    FILE* pipe = popen("python3 reference/ember_ref.py --normalize /tmp/ember_fuzz.ember 2>/dev/null", "r");
    while (fgets(buf.data(), (int)buf.size(), pipe)) out += buf.data();
    pclose(pipe);
    return out;
}

int main(int argc, char** argv) {
    bool ok = rc::check("C++ VM matches Python reference", [](const rc::Random& seed_src) {
        rc::Random rng = seed_src;
        Gen g{rng};
        std::string prog = g.program(4);
        std::string cpp = ember::run_cpp_normalized(prog);
        std::string py  = run_python_normalized(prog);
        RC_ASSERT(cpp == py);
    });
    return ok ? 0 : 1;
}
