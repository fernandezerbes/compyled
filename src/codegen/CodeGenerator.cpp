
#include "CodeGenerator.h"
#include <filesystem>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/CodeGen.h>
#include <llvm/Support/Program.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Target/TargetOptions.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>
#include <stdexcept>
#include <string>
#include <system_error>

namespace compyled::codegen {

void generateObjectFile(llvm::Module &Module, const std::filesystem::path &ObjectFilePath) {
  // Adapted from https://llvm.org/docs/tutorial/MyFirstLanguageFrontend/LangImpl08.html
  llvm::InitializeNativeTarget();
  llvm::InitializeNativeTargetAsmParser();
  llvm::InitializeNativeTargetAsmPrinter();

  auto TargetTriple = llvm::sys::getDefaultTargetTriple();
  Module.setTargetTriple(llvm::Triple(std::move(TargetTriple)));

  auto Error = std::string{};
  auto Target = llvm::TargetRegistry::lookupTarget(Module.getTargetTriple(), Error);

  if (!Error.empty()) {
    throw std::runtime_error("Target not found");
  }

  auto TargetOptions = llvm::TargetOptions();
  constexpr auto CPU = "generic";
  constexpr auto Features = "";
  auto TargetMachine = Target->createTargetMachine(Module.getTargetTriple(), CPU, Features,
                                                   TargetOptions, llvm::Reloc::PIC_);

  auto ErrorCode = std::error_code();
  auto ObjectFileStream = llvm::raw_fd_ostream(ObjectFilePath.c_str(), ErrorCode);
  if (ErrorCode) {
    throw std::runtime_error("Could not create output file");
  }

  auto PassManager = llvm::legacy::PassManager();
  auto FileType = llvm::CodeGenFileType::ObjectFile;

  if (TargetMachine->addPassesToEmitFile(PassManager, ObjectFileStream, nullptr, FileType)) {
    throw std::runtime_error("The target machine can't emit a file of this type");
  }

  PassManager.run(Module);
  ObjectFileStream.flush();
}

void generateExecutableFile(const std::filesystem::path &ObjectFilePath,
                            const std::filesystem::path &ExecutableFilePath) {
  auto cc = llvm::sys::findProgramByName("cc");
  if (!cc) {
    throw std::runtime_error(
        "compyled needs a C compiler installed on the system for linking with C functions");
  }

  // Link libmath so that calls to pow and other math functions are resolved.
  if (llvm::sys::ExecuteAndWait(
          *cc, {*cc, ObjectFilePath.c_str(), "-o", ExecutableFilePath.c_str(), "-lm"}) < 0) {
    throw std::runtime_error("Error linking object file");
  }
}

} // namespace compyled::codegen