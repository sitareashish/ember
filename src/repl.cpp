#include <iostream>
#include <string>
#include <ember/interpret.hpp>
// Persistent globals across lines: reuse one VM via interpret_on.
int main() {
    ember::VM vm;
    std::cout << "Ember v1.0.0  —  Ctrl-D to exit\n";
    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        if (line.empty()) continue;
        ember::interpret_on(vm, line, std::cout);
    }
    std::cout << "\nbye\n";
    return 0;
}
