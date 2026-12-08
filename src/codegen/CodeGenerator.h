#pragma once

#include <llvm/IR/Module.h>
#include <string_view>

namespace compyled::codegen {

void generateObjectFile(llvm::Module &Module, const std::string_view Path);

}