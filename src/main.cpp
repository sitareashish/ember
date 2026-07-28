#include <fstream>
#include <iostream>
#include <sstream>

#include "ember/interpret.hpp"

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "usage: ember <file.em>\n"; return 64; }
    std::ifstream f(argv[1]);
    if (!f) { std::cerr << "cannot open " << argv[1] << "\n"; return 74; }
    std::stringstream ss; ss << f.rdbuf();
    auto r = ember::interpret(ss.str(), std::cout);
    return r == ember::InterpretResult::OK ? 0 : 70;
}
