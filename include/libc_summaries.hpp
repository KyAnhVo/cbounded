#ifndef CBOUNDED_LIBC_SUMMARIES_HPP
#define CBOUNDED_LIBC_SUMMARIES_HPP

#include "model.hpp"

namespace libc_summaries {
model::FunctionSummary strcpy(const llvm::Function& fn);
} // namespace libc_summaries

#endif
