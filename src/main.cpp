#include <iostream>
#include <llvm/IR/Function.h>
#include <llvm/Support/raw_ostream.h>
#include <string>

#include "program.hpp"

int main(int argc, char* argv[])
{
    // Get the dir name
    if (argc < 2) {
        std::cerr << "Usage: cbounded [build_dir]" << std::endl;
        exit(1);
    }
    std::string build_dir = argv[1];
    program::Program program(build_dir);

    llvm::outs() << "===================================" << " SCC's "
                 << "===================================" << "\n\n";
    program.print_scc();

    llvm::outs() << "\n\n";
    llvm::outs() << "=================================" << "Functions "
                 << "=================================" << "\n\n";

    program.iterate_functions_and_do([&program](llvm::Function* f) {
        program.print_function(f);
        llvm::outs() << "\n";
    });
    return 0;
}

// ================================= Functions =================================
