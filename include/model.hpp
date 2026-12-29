#ifndef CBOUNDED_MODEL_HPP
#define CBOUNDED_MODEL_HPP

#include <llvm/IR/Argument.h>
#include <map>
#include <optional>

#include <llvm/IR/Function.h>
#include <llvm/IR/Value.h>
#include <variant>
#include <vector>

namespace model {
enum class SymbolKind { Integer, Strlen, Capacity };

/** e.g. n, strlen(src), capacity(dst) */
struct Symbol {
    SymbolKind kind;
    const llvm::Value* value = nullptr;

    /**
     * To use with map (not unordered since hash is more annoying to write)
     */
    auto operator<=>(const Symbol&) const = default;
};

/**
 * We express the condition as a linear combination of inputs,
 * which we "hope" that most of the real world codes do this. This is,
 * in fact, a pretty save bet for string manipulation codes in general.
 */
struct LinearExpr {
    std::map<Symbol, std::int64_t> terms;
    std::int64_t constant = 0;

    /** checks if a LinearExpr is a constant */
    [[nodiscard]] bool is_constant() const noexcept;

    /** Add two linear expressions together */
    LinearExpr operator+(const LinearExpr&) const noexcept;

    /** subtract two linear expressions from one another */
    LinearExpr operator-(const LinearExpr&) const noexcept;

    /** Multiply 2 linear expressions together, fail if neither is a constant */
    std::optional<LinearExpr> operator*(const LinearExpr&) const noexcept;

    /** Scale the linear expression with a constant term */
    LinearExpr operator*(const std::int64_t) const noexcept;

    /** Substitute each linear expr into its keyed symbol */
    [[nodiscard]] std::optional<LinearExpr>
    substitue(const std::map<Symbol, LinearExpr>&) const noexcept;

    /** Mostly for worklist checking */
    bool operator==(const LinearExpr&) const noexcept = default;
};

/**
 * A requirement compares and checks that `needed <= available`.
 *
 * e.g. for strcpy(dst, src), the Requirement object created is
 * ```c
 * Requirement req {
 *  .needed: strlen(dst) + 1,
 *  .available: capacity(dst)
 * };
 * ```
 */
struct Requirement {
    LinearExpr needed;
    LinearExpr available;

    /** Mostly for worklist checking */
    bool operator==(const Requirement&) const noexcept = default;
};

struct Precondition {
    bool unknown = false;
    std::vector<Requirement> requirements;

    /** Mostly for worklist checking */
    bool operator==(const Precondition&) const noexcept = default;
};

/** nullopt is unknown */
struct PtrFacts {
    std::optional<LinearExpr> strlen;
    std::optional<LinearExpr> capacity;

    /** Mostly for worklist checking */
    bool operator==(const PtrFacts&) const noexcept = default;
};

/** monostate: unknown or not int/ptr, LinearExpr: int, PtrFacts: ptr */
using ReturnFacts = std::variant<std::monostate, LinearExpr, PtrFacts>;

struct Postcondition {
    /** if it is not an int type or a ptr, its value is a nullopt */
    ReturnFacts ret;
    std::map<const llvm::Argument*, PtrFacts> args;

    /** Mostly for worklist checking */
    bool operator==(const Postcondition&) const noexcept = default;
};

struct FunctionSummary {
    const llvm::Function* fn = nullptr;
    Precondition pre;
    Postcondition post;

    /** Mostly for worklist checking */
    bool operator==(const FunctionSummary&) const noexcept = default;
};
} // namespace model

#endif
