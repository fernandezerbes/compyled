#pragma once

#include <filesystem>
#include <llvm/IR/Module.h>

namespace compyled::codegen {

void generateObjectFile(llvm::Module &Module, const std::filesystem::path &ObjectFilePath);

void generateExecutableFile(const std::filesystem::path &ObjectFilePath,
                            const std::filesystem::path &ExecutableFilePath);

} // namespace compyled::codegen