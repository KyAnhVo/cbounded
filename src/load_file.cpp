#include "load_file.hpp"

#include <clang/Tooling/CompilationDatabase.h>
#include <clang/Tooling/JSONCompilationDatabase.h>
#include <llvm/ADT/SmallString.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/PassManager.h>
#include <llvm/IRReader/IRReader.h>
#include <llvm/Linker/Linker.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/Support/Errc.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/Path.h>
#include <llvm/Support/Program.h>
#include <llvm/Support/SourceMgr.h>
#include <llvm/Transforms/Scalar/SCCP.h>
#include <llvm/Transforms/Utils/Mem2Reg.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

// ==================================================================

std::optional<std::vector<load_file::CompileEntry>>
load_file::load_compilation_database(const std::string& path) noexcept
{
    std::vector<load_file::CompileEntry> compile_entries;

    // Find path file
    /**
     * Find actual file:
     * - <path>, if is a file
     * - <path>/compile_commands.json
     * - <path>/build/compile_commands.json
     */
    auto find_compilation_database =
        [](llvm::StringRef arg) -> std::optional<std::string> {
        namespace fs = llvm::sys::fs;
        if (fs::is_regular_file(arg)) {
            return arg.str();
        }
        if (!fs::is_directory(arg)) {
            return std::nullopt;
        }
        for (llvm::StringRef sub : {"", "build"}) {
            llvm::SmallString<256> p(arg);
            llvm::sys::path::append(p, sub, "compile_commands.json");
            if (fs::is_regular_file(p)) {
                return std::string(p);
            }
        }
        return std::nullopt;
    };
    auto compilation_database_path_optional = find_compilation_database(path);
    if (!compilation_database_path_optional) {
        return std::nullopt;
    }
    const std::string& compilation_database_path =
        *compilation_database_path_optional;

    // Parse the compile commands, POSIX only (no Windows, thanks)
    std::string err;
    auto db = clang::tooling::JSONCompilationDatabase::loadFromFile(
        compilation_database_path, err,
        clang::tooling::JSONCommandLineSyntax::Gnu);
    if (!db) {
        return std::nullopt;
    }
    auto cmd = db->getAllCompileCommands();
    std::unordered_set<std::string> seen_files;
    for (const clang::tooling::CompileCommand& c : cmd) {
        // skip files not .c
        if (!c.Filename.ends_with(".c")) {
            continue;
        }

        // Construct the absolute path
        llvm::SmallString<256> abs(c.Filename);
        llvm::sys::path::make_absolute(c.Directory, abs);
        llvm::sys::path::remove_dots(abs, true);

        // Skip seen files
        if (seen_files.contains(abs.str().str())) {
            continue;
        }

        // Add the entry in the return vector and the seen set
        seen_files.insert(abs.str().str());
        compile_entries.push_back(
            {.dir = c.Directory, .file = c.Filename, .args = c.CommandLine});
    }

    return !compile_entries.empty() ? std::optional(compile_entries)
                                    : std::nullopt;
}

// ==================================================================

std::optional<std::string>
load_file::c_to_llvm_ir(const load_file::CompileEntry& entry) noexcept
{
    llvm::SmallString<128> path_to_file;
    std::error_code err;

    // ======================= Create the temp file ===========================

    // File will be of form cbounded-%%%%%%.ll
    if (llvm::sys::fs::createTemporaryFile("cbounded", "ll", path_to_file)) {
        return std::nullopt;
    }

    // ====================== construct the flags =============================

    enum class Act { Keep, Drop, DropWithNext };
    auto classify = [](llvm::StringRef a) -> Act {
        return llvm::StringSwitch<Act>(a)
            // output / mode
            .Cases(
                {"-c", "-E", "-M", "-MM", "-MD", "-MMD", "-MP", "-MG", "-MV"},
                Act::Drop)
            .Cases({"-o", "-MF", "-MT", "-MQ", "-MJ", "-dumpbase", "-dumpdir"},
                   Act::DropWithNext)
            .StartsWith("-o", Act::Drop)
            .StartsWith("-save-temps", Act::Drop)
            .StartsWith("-ftime-trace", Act::Drop)
            .StartsWith("-fdump-", Act::Drop)
            .Case("-gsplit-dwarf", Act::Drop)
            // instrumentation
            .StartsWith("-fsanitize", Act::Drop)
            .StartsWith("-fno-sanitize", Act::Drop)
            .StartsWith("-fprofile-", Act::Drop)
            .StartsWith("-fcoverage-", Act::Drop)
            .Cases({"--coverage", "-pg"}, Act::Drop)
            // LTO, errors, pch
            .StartsWith("-flto", Act::Drop)
            .Case("-fwhole-program-vtables", Act::Drop)
            .StartsWith("-Werror", Act::Drop)
            .Cases({"-pedantic-errors", "-Winvalid-pch"}, Act::Drop)
            // joined forms: -oa.o, -MFdeps.d, -MTx, -MQx, -O2
            .StartsWith("-MF", Act::Drop)
            .StartsWith("-MT", Act::Drop)
            .StartsWith("-MQ", Act::Drop)
            .StartsWith("-O", Act::Drop)
            .Default(Act::Keep);
    };

    std::vector<llvm::StringRef> flags = {"clang"};
    const auto& in = entry.args;
    for (size_t i = 1; i < in.size(); ++i) {
        llvm::StringRef a = in[i];

        // Manage the Xclang stuff
        if (a == "-Xclang" && i + 1 < in.size()) {
            llvm::StringRef wrapped = in[i + 1];

            // -Xclang -include-pch -Xclang <file>: drop everything
            // This is the precompiled header stuff.
            if (wrapped == "-include-pch") {
                i += (i + 3 < in.size() && in[i + 2] == "-Xclang" ? 3 : 1);
                continue;
            }

            // Don't care about other stuffs
            flags.push_back(a);
            flags.push_back(wrapped);
            i++;
            continue;
        }

        switch (classify(a)) {
        case Act::Drop:
            break;
        case Act::DropWithNext:
            i++;
            break;
        case Act::Keep:
            flags.push_back(a);
            break;
        }
    }

    /*
     * New flags to be appended.
     *
     * -S/c -emit-llvm: llvm text emit. Change to -c in prod
     * -O0: no optimization
     * -Xclang -disable-O0-optnone: -O0 makes optnone, mem2reg skips optnone, so
     *  we cant have optnone
     * -g: debug info
     * -w: turn off all warnings
     * -Qunused-arguments: silence warnings about unused args
     * -fno-discard-value-names: keep registers as names instead of numbers
     *  (e.g. %foo instead of %5)
     */
    std::vector<std::string> appended{
        "-S",      "-emit-llvm",          "-O0",
        "-Xclang", "-disable-O0-optnone", "-g",
        "-w",      "-Qunused-arguments",  "-fno-discard-value-names"};
    for (auto& a : appended) {
        flags.emplace_back(a);
    }

    // Working directory
    std::string working_directory_flag = "-working-directory=" + entry.dir;
    flags.emplace_back(working_directory_flag);

    // Output file is the temp file
    flags.emplace_back("-o");
    flags.push_back(path_to_file.str());

    // ==================== Call the function then return ======================

    // Find clang path
    llvm::ErrorOr<std::string> clang_path =
        llvm::sys::findProgramByName("clang");
    if (!clang_path) {
        err = llvm::sys::fs::remove(path_to_file);
        return std::nullopt;
    }

    // Run the actual program
    int rc = llvm::sys::ExecuteAndWait(*clang_path, flags);
    if (rc != 0) {
        err = llvm::sys::fs::remove(path_to_file);
        return std::nullopt;
    }

    // SmallString<128> -> StringRef -> std::string
    return path_to_file.str().str();
}

// ==================================================================

std::unique_ptr<llvm::Module>
load_file::link_modules(std::vector<std::unique_ptr<llvm::Module>>& modules,
                        llvm::LLVMContext& ctx) noexcept
{
    std::unique_ptr<llvm::Module> linked_module =
        std::make_unique<llvm::Module>("linked_module", ctx);
    llvm::Linker linker(*linked_module);

    for (auto& src : modules) {
        if (linker.linkInModule(std::move(src))) {
            return std::nullptr_t();
        }
    }

    return linked_module;
}

// ==================================================================

std::unique_ptr<llvm::Module>
load_file::load_llvm_ir_to_memory(const std::string& llvm_ir_file,
                                  llvm::LLVMContext& ctx) noexcept
{
    llvm::SMDiagnostic diag;
    return llvm::parseIRFile(llvm_ir_file, diag, ctx);
}

// ==================================================================

std::unique_ptr<llvm::Module>
load_file::normalize(std::unique_ptr<llvm::Module> module) noexcept
{
    if (!module) {
        return std::nullptr_t();
    }

    llvm::LoopAnalysisManager LAM;
    llvm::FunctionAnalysisManager FAM;
    llvm::CGSCCAnalysisManager CGAM;
    llvm::ModuleAnalysisManager MAM;

    llvm::PassBuilder PB;
    PB.registerModuleAnalyses(MAM);
    PB.registerCGSCCAnalyses(CGAM);
    PB.registerFunctionAnalyses(FAM);
    PB.registerLoopAnalyses(LAM);
    PB.crossRegisterProxies(LAM, FAM, CGAM, MAM);

    llvm::FunctionPassManager FPM;
    FPM.addPass(llvm::PromotePass()); // promote to ssa
    FPM.addPass(llvm::SCCPPass());    // constant propagation

    llvm::ModulePassManager MPM;
    MPM.addPass(llvm::createModuleToFunctionPassAdaptor(std::move(FPM)));
    MPM.run(*module, MAM);

    return module;
}
