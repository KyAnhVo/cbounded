#include <iostream>
#include <llvm/IR/Function.h>
#include <llvm/Support/raw_ostream.h>
#include <string>

#include "program.hpp"

int main(int argc, char* argv[])
{
    // Get the dir name
    if (argc < 2) {
        std::cerr << "Usage: cbounded [build_dir]\n";
        return 1;
    }

    std::string build_dir = argv[1];
    program::Program program(build_dir);
    if (!program) {
        std::cerr << "Cannot open program at " << build_dir << '\n';
        return 1;
    }

    llvm::outs() << "===================================" << " SCC's "
                 << "===================================" << "\n\n";

    program.visit_sccs([&program](const std::vector<llvm::Function*>& fns) {
        program.print_scc(fns);
        llvm::outs() << "\n";
    });

    llvm::outs() << "\n\n";
    llvm::outs() << "=================================" << "Functions "
                 << "=================================" << "\n\n";

    program.visit_functions([](const llvm::Function* f) {
        program::Program::print_function(f);
        llvm::outs() << "\n";
    });
    return 0;
}

// ================================= Functions =================================
