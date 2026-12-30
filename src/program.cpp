#include "program.hpp"

#include <iterator>
#include <llvm/ADT/PostOrderIterator.h>
#include <llvm/ADT/SCCIterator.h>
#include <llvm/ADT/SmallString.h>
#include <llvm/Analysis/CallGraph.h>
#include <llvm/IR/Argument.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/DebugInfoMetadata.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/Instruction.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/Path.h>
#include <llvm/Support/WithColor.h>
#include <llvm/Support/raw_ostream.h>

#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "load_file.hpp"

using namespace program; // for convenience

// ================================ Diagnostics ================================

Diagnosis Diagnosis::from_instruction(const llvm::Instruction& inst,
                                      DiagLevel level, std::string msg)
{
    const llvm::DILocation* loc = inst.getDebugLoc().get();
    if (!loc) {
        return Diagnosis{.path = llvm::SmallString<256>("<unknown>"),
                         .line = 0,
                         .column = 0,
                         .severity = level,
                         .msg = std::move(msg)};
    }

    llvm::SmallString<256> path(loc->getFilename());
    llvm::sys::path::make_absolute(loc->getDirectory(), path);
    return Diagnosis{.path = path,
                     .line = loc->getLine(),
                     .column = loc->getColumn(),
                     .severity = level,
                     .msg = std::move(msg)};
}

// ========================== Constructor/Destructor ===========================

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
            load_file::c_to_llvm_ir(compile_entry);
        if (!ll_path.has_value()) {
            return;
        }

        std::unique_ptr<llvm::Module> file_module =
            load_file::load_llvm_ir_to_memory(ll_path.value(), *this->ctx);

        std::ignore = llvm::sys::fs::remove(ll_path.value());

        if (!file_module) {
            return;
        }
        modules.push_back(std::move(file_module));
    }

    this->module =
        load_file::normalize(load_file::link_modules(modules, *this->ctx));
}

Program::~Program()
{
    this->module.reset();
}

Program::Program(Program&& other) noexcept
    : ctx(std::move(other.ctx)), module(std::move(other.module)),
      summaries(std::move(other.summaries))
{
}

Program& Program::operator=(Program&& other) noexcept
{
    if (this != &other) {
        this->module.reset();
        this->module = std::move(other.module);
        this->ctx = std::move(other.ctx);
        this->summaries = std::move(other.summaries);
    }
    return *this;
}

// =============================== Actual Logic ================================

Program::AnalysisResult
Program::analyze_function(const llvm::Function*) noexcept
{
    Program::AnalysisResult diags;

    // TODO: implement function analysis

    return diags;
}

Program::AnalysisResult
Program::analyze_scc(const std::vector<llvm::Function*>&) noexcept
{
    Program::AnalysisResult diags;

    // TODO: implement scc analysis

    return diags;
}

Program::AnalysisResult Program::analyze_program() noexcept
{
    Program::AnalysisResult diags;

    this->visit_sccs([this, &diags](std::vector<llvm::Function*>& scc) {
        Program::AnalysisResult scc_result = this->analyze_scc(scc);
        diags.insert(diags.end(), std::make_move_iterator(scc_result.begin()),
                     std::make_move_iterator(scc_result.end()));
    });

    return diags;
}

// ================================== Utility ==================================

void Program::print() const noexcept
{
    if (!this->module) {
        llvm::errs() << "<Program: no module loaded>\n";
        return;
    }
    this->module->print(llvm::outs(), /*AAW=*/nullptr);
    llvm::outs().flush();
}

void Program::print_scc(std::vector<llvm::Function*>& fns) const noexcept
{
    static unsigned index = 0;

    if (fns.empty()) {
        return;
    }
    llvm::raw_ostream& out = llvm::outs();

    out << "SCC " << index++ << (fns.size() > 1 ? " (recursive)" : "") << "\n";

    for (llvm::Function* fn : fns) {
        const bool last_fn = fn == fns.back(); // equivalent ptrs

        out << (last_fn ? "└── " : "├── ") << "fn " << fn->getName();
        if (!fn->getReturnType()->isVoidTy()) {
            out << " -> " << *fn->getReturnType();
        }
        out << "\n";

        for (llvm::Argument& arg : fn->args()) {
            const bool last_arg = arg.getArgNo() + 1 == fn->arg_size();

            out << (last_fn ? "    " : "│   ") << (last_arg ? "└── " : "├── ")
                << arg.getName() << ": " << *arg.getType() << "\n";
        }
    }
    out << "\n";
}

void Program::print_function(llvm::Function* fn) noexcept
{
    std::string fn_str;
    llvm::raw_string_ostream fn_rso(fn_str);
    fn->printAsOperand(fn_rso);

    llvm::WithColor(llvm::outs(), llvm::raw_ostream::BLUE)
        << "fn " << fn_str << "(";

    bool first = true;
    for (auto& arg : fn->args()) {
        llvm::WithColor(llvm::outs(), llvm::raw_ostream::BLUE)
            << (first ? "" : ", ");
        llvm::WithColor(llvm::outs(), llvm::raw_ostream::BLUE)
            << arg.getName() << ": " << *arg.getType();
        first = false;
    }

    llvm::WithColor(llvm::outs(), llvm::raw_ostream::BLUE) << "):\n";

    std::string sep = "    ";
    for (llvm::BasicBlock& block : *fn) {
        std::string label_str;
        llvm::raw_string_ostream label_rso(label_str);
        block.printAsOperand(label_rso, false);
        llvm::WithColor(llvm::outs(), llvm::raw_ostream::GREEN)
            << sep << label_str << ":\n";

        for (llvm::Instruction& instr : block) {
            std::string instr_str;
            llvm::raw_string_ostream instr_rso(instr_str);
            instr.print(instr_rso);
            llvm::WithColor(llvm::outs(), llvm::raw_ostream::WHITE)
                << sep << sep << instr_str << '\n';
        }
    }
}

void Program::visit_functions(
    llvm::function_ref<void(const llvm::Function*)> callback) const noexcept
{
    if (!this->module) {
        return;
    }
    llvm::CallGraph call_graph(*this->module);
    llvm::PostOrderTraversal<llvm::CallGraph*> rpot(&call_graph);
    for (llvm::CallGraphNode* node : rpot) {
        llvm::Function* f = node->getFunction();
        if (!f || f->isDeclaration()) {
            continue;
        }
        callback(f);
    }
}

void Program::visit_sccs(llvm::function_ref<void(std::vector<llvm::Function*>&)>
                             callback) const noexcept
{
    if (!this->module) {
        return;
    }
    llvm::CallGraph call_graph(*this->module);

    for (auto it = llvm::scc_begin(&call_graph); !it.isAtEnd(); ++it) {
        // Collect defined functions first, so we know which one is last
        std::vector<llvm::Function*> fns;
        for (llvm::CallGraphNode* node : *it) {
            llvm::Function* fn = node->getFunction();
            if (fn && !fn->isDeclaration()) {
                fns.push_back(fn);
            }
        }
        if (fns.empty()) {
            continue;
        }
        callback(fns);
    }
}
