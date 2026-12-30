#ifndef CBOUNDED_PROGRAM_HPP
#define CBOUNDED_PROGRAM_HPP

#include "model.hpp"
#include <llvm/ADT/STLFunctionalExtras.h>
#include <llvm/ADT/SmallString.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/Instruction.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>

#include <memory>
#include <string>
#include <unordered_map>

namespace program {

// ================================ Diagnostics ================================

/** Diagnostic level */
enum class DiagLevel { Info, Warning, Error };
struct Diagnosis {

    // ============================== Properties ===============================

    llvm::SmallString<256> path;
    std::uint32_t line = 0;
    std::uint32_t column = 0;

    DiagLevel severity;
    std::string msg;

    // ================================ Methods ================================

    static Diagnosis from_instruction(const llvm::Instruction&, DiagLevel,
                                      std::string);
};

// ================================== Program ==================================

/**
 * Represents a program's module, consists of all the c files of the program.
 * This acts as a program's `ctx` and `module` holder, so ctx and module are
 * never seperated.
 *
 * @Note: Only movable, non-copyable
 */
class Program {

    /*
     * The context lives on the heap so its address never changes: the module
     * (and every Type*, Function*, ... inside it) points into it, so moving
     * a Program must not move the context itself.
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
     * @note If construction fails, the object converts to false and can be
     * checked via
     * ```c
     * Program program(path);
     * if (!program) { error_handling(); }
     * ```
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

    using AnalysisResult = std::vector<Diagnosis>;

    /** Analyze the whole program */
    AnalysisResult analyze_program() noexcept;

  private:
    /** Analyze the function based on other facts from other functions */
    AnalysisResult analyze_function(const llvm::Function*) noexcept;

    /** Analyze an SCC based on the facts of previous SCC's */
    AnalysisResult analyze_scc(const std::vector<llvm::Function*>&) noexcept;

  public:
    // ================================ Utility ================================

    /**
     * Print the whole linked module as textual LLVM IR to stdout. Prints a
     * note to stderr instead if the module failed to load.
     */
    void print() const noexcept;

    /**
     * Print, for each scc, its functions and arguments
     */
    void print_scc(const std::vector<llvm::Function*>& fns) const noexcept;

    /**
     * Pretty print function to llvm::outs() (usually stdout unless changed)
     */
    static void print_function(const llvm::Function*) noexcept;

    /**
     * @brief Iterate and call callback on functions in post order.
     *
     * @param[in] callback The function to be called
     *
     * @note Calling in POT means callee before caller. For example, in the
     * following code, `callback(f)` is ran before `callback(g)`
     * ```c
     * int f(unsigned int x) { return (x == 0 || x == 1) : 1 ? f(x - 1); }
     * int g(unsigned int x, unsigned int y) { return f(x) + f(y); }
     * ```
     */
    void visit_functions(
        llvm::function_ref<void(const llvm::Function*)>) noexcept;

    /**
     * @brief Iterate and call callback on the scc's in reverse topological
     * ordering (callees called before callers)
     */
    void visit_sccs(
        llvm::function_ref<void(std::vector<llvm::Function*>&)>) noexcept;
};
} // namespace program

#endif
