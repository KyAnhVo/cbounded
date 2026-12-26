#include <iostream>
#include <string>

#include "program.hpp"

int main(int argc, char* argv[])
{
    // Get the dir name
    if (argc < 2) {
        std::cerr << "Usage: cbounded++ [build_dir]" << std::endl;
        exit(1);
    }
    std::string build_dir = argv[1];
    Program program(build_dir);
    program.print_scc();

    return 0;
}
