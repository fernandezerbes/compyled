#pragma once

#include <llvm/IR/Module.h>
#include <llvm/Passes/OptimizationLevel.h>

namespace compyled::ir::opt {

void runOptimizationPasses(llvm::Module &Module, const llvm::OptimizationLevel Level);

} // namespace compyled::ir::opt
