#ifndef CBOUNDED_PROGRAM_HPP
#define CBOUNDED_PROGRAM_HPP

#include "model.hpp"
#include <expected>
#include <llvm/ADT/STLFunctionalExtras.h>
#include <llvm/ADT/SmallString.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/Instruction.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <variant>

namespace program {

// =============================================================================
// ================================ Diagnostics ================================
// =============================================================================

/** Diagnostic level */
enum class DiagLevel { Info, Warning, Error };
struct Diagnostic {

    // ============================== Properties ===============================

    llvm::SmallString<256> path;
    std::uint32_t line = 0;
    std::uint32_t column = 0;

    DiagLevel severity;
    std::string msg;

    // ================================ Methods ================================

    static Diagnostic from_instruction(const llvm::Instruction&, DiagLevel,
                                       std::string);
};

// =============================================================================
// ================================== Program ==================================
// =============================================================================

/**
 * Represents a program's module, consists of all the c files of the program.
 * This acts as a program's `ctx` and `module` holder, so ctx and module are
 * never seperated.
 *
 * @Note: Only movable, non-copyable
 */
class Program {
    using AnalysisResult =
        std::expected<std::monostate, std::vector<Diagnostic>>;

    /*
     * The context lives on the heap so its address never changes: the module
     * (and every Type*, Function*, ... inside it) points into it, so moving
     * an Program must not move the context itself.
     *
     * The context must outlive the module: destroying a context that still
     * has modules crashes. The destructor and move assignment enforce that
     * order explicitly instead of relying on member declaration order.
     */
    std::unique_ptr<llvm::LLVMContext> ctx;
    std::unique_ptr<llvm::Module> module;

    /** Function summary storage */
    std::unordered_map<const llvm::Function*, model::FunctionSummary> summaries;

  public:
    // ====================== "Constructor / Destructor" =======================

    Program() = delete;
    Program(const Program& other) = delete;
    Program& operator=(const Program&) = delete;

    /**
     * Construct via a build path (see load_file::load_compilation_database
     * for where compile_commands.json is searched)
     *
     * @Note If construction fails, the object converts to false.
     */
    explicit Program(const std::string& build_path);

    ~Program();
    Program(Program&& other) noexcept;
    Program& operator=(Program&& other) noexcept;

    // ============================== Conversions ==============================

    explicit operator bool() const noexcept
    {
        return this->module != nullptr;
    }

    // ============================= Actual logic ==============================

  private:
    /** Analyze the function based on other facts from other functions */
    AnalysisResult analyze_function(const llvm::Function*) noexcept;

    /** Analyze an SCC based on the facts of previous SCC's */
    AnalysisResult analyze_scc(const std::vector<llvm::Function*>&) noexcept;

  public:
    /** Analyze the whole program */
    AnalysisResult analyze_program() noexcept;

    // ================================ Utility ================================

    /**
     * Print the whole linked module as textual LLVM IR to stdout. Prints a
     * note to stderr instead if the module failed to load.
     */
    void print() const noexcept;

    /**
     * Print, for each scc, its functions and arguments
     */
    void print_scc() const noexcept;

    /**
     * Pretty print function to llvm::outs() (usually stdout unless changed)
     */
    static void print_function(llvm::Function*) noexcept;

    /**
     * @brief Iterate and callback on functions that are not declarations in
     * post order traversal (POT).
     *
     * Calling in POT means callee before caller. For example, in the following
     * code, `callback(f)` is ran before `callback(g)`
     * ```c
     * int f(unsigned int x) { return (x == 0 || x == 1) : 1 ? f(x - 1); }
     * int g(unsigned int x, unsigned int y) { return f(x) + f(y); }
     * ```
     */
    void visit_functions_pot(
        llvm::function_ref<void(llvm::Function*)>) const noexcept;
};
} // namespace program

#endif
