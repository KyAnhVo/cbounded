#include "program.hpp"

#include <llvm/ADT/SCCIterator.h>
#include <llvm/Analysis/CallGraph.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>

#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "load_file.hpp"

// ================== Constructors / Destructors =====================

Program::Program(const std::string& build_path)
    : ctx(std::make_unique<llvm::LLVMContext>()), module(nullptr)
{
    std::optional<std::vector<load_file::CompileEntry>> compile_entries =
        load_file::load_compilation_database(build_path);
    if (!compile_entries.has_value()) {
        return;
    }

    std::vector<std::unique_ptr<llvm::Module>> modules;
    for (const auto& compile_entry : compile_entries.value()) {
        std::optional<std::string> ll_path =
            load_file::cpp_to_llvm_ir(compile_entry);
        if (!ll_path.has_value()) {
            return;
        }

        std::unique_ptr<llvm::Module> file_module =
            load_file::load_llvm_ir_to_memory(ll_path.value(), *this->ctx);

        std::error_code err = llvm::sys::fs::remove(ll_path.value());

        if (!file_module) {
            return;
        }
        modules.push_back(std::move(file_module));
    }

    this->module = load_file::mem2reg(
        load_file::link_modules(std::move(modules), *this->ctx));
}

Program::~Program()
{
    this->module.reset();
}

Program::Program(Program&& other) noexcept
    : ctx(std::move(other.ctx)), module(std::move(other.module))
{
}

Program& Program::operator=(Program&& other) noexcept
{
    if (this != &other) {
        this->module.reset();
        this->module = std::move(other.module);
        this->ctx = std::move(other.ctx);
    }
    return *this;
}

// ======================= Actual logics ============================

void Program::print() const noexcept
{
    if (!this->module) {
        llvm::errs() << "<Program: no module loaded>\n";
        return;
    }
    this->module->print(llvm::outs(), /*AAW=*/nullptr);
    llvm::outs().flush();
}

void Program::print_scc() const noexcept
{
    if (!this->module) {
        return;
    }

    llvm::CallGraph call_graph(*this->module);
    unsigned index = 0;

    for (auto it = llvm::scc_begin(&call_graph); !it.isAtEnd(); ++it) {
        const auto& scc = *it;
        llvm::outs() << "SCC " << index++
                     << (it.hasCycle() ? " (recursive)" : "") << ":\n";

        for (llvm::CallGraphNode* node : scc) {
            llvm::Function* fn = node->getFunction();

            if (!fn || fn->isDeclaration()) {
                continue;
            }

            llvm::outs() << "    " << fn->getName() << "()\n";
        }
    }

    llvm::outs().flush();
}
