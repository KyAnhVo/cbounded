#ifndef CBOUNDED_LIBC_SUMMARIES_HPP
#define CBOUNDED_LIBC_SUMMARIES_HPP

#include <llvm/IR/Function.h>

#include "model.hpp"

namespace libc_summaries {
model::FunctionSummary strcpy(const llvm::Function& fn);
model::FunctionSummary strlen(const llvm::Function& fn);
model::FunctionSummary free(const llvm::Function& fn);
model::FunctionSummary malloc(const llvm::Function& fn);
} // namespace libc_summaries

#endif
