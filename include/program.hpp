#ifndef CPPBOUNDED_PROGRAM_HPP
#define CPPBOUNDED_PROGRAM_HPP

#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>

#include <memory>
#include <string>

/**
 * Represents a program's module, consists of all the cpp files of the program.
 * This acts as a program's `ctx` and `module` holder, so ctx and module are
 * never seperated.
 *
 * @Note: Only movable, non-copyable
 */
class Program {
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

  public:
    // ================== Constructors / Destructors =====================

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

    // ====================== conversion operators ======================

    explicit operator bool() const noexcept
    {
        return this->module != nullptr;
    }

    // ======================= Actual logics ============================

    // ======================== Utilities ===============================

    /**
     * Print the whole linked module as textual LLVM IR to stdout. Prints a
     * note to stderr instead if the module failed to load.
     */
    void print() const noexcept;

    void print_scc() const noexcept;
};

#endif
