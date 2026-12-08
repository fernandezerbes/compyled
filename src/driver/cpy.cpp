#include "codegen/CodeGenerator.h"
#include "frontend/Parser.h"
#include "frontend/Tokenizer.h"
#include "ir/IRGenerator.h"
#include "ir/Optimizer.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <llvm/IR/Module.h>
#include <llvm/Passes/OptimizationLevel.h>
#include <llvm/Support/CommandLine.h>
#include <llvm/Support/raw_ostream.h>
#include <sstream>
#include <string>

using namespace llvm;

namespace options {

static cl::OptionCategory CpyCat("cpy Options");

static cl::opt<std::string> InputFile(cl::Positional, cl::desc("<input .py file path>"),
                                      cl::cat(CpyCat), cl::ValueRequired);
static cl::opt<std::string> ExecutableFile("o", cl::desc("Override executable file path"),
                                           cl::cat(CpyCat));
static cl::opt<bool> EmitLLVMIR("emit-llvm", cl::desc("Emit LLVM IR"), cl::cat(CpyCat),
                                cl::init(false));
static cl::opt<bool> SaveTemps("save-temps", cl::desc("Save temporary files"), cl::cat(CpyCat),
                               cl::init(false));

// Taken from https://github.com/llvm/llvm-project/blob/main/flang/tools/tco/tco.cpp
static cl::opt<unsigned> OptLevel("O",
                                  cl::desc("Optimization level. [-O0, -O1, -O2, or -O3] "
                                           "(default = '-O2')"),
                                  cl::Prefix, cl::init(2));

static std::optional<llvm::OptimizationLevel> getOptimizationLevel(const unsigned Level) {
  switch (Level) {
  default:
    return std::nullopt;
  case 0:
    return llvm::OptimizationLevel::O0;
  case 1:
    return llvm::OptimizationLevel::O1;
  case 2:
    return llvm::OptimizationLevel::O2;
  case 3:
    return llvm::OptimizationLevel::O3;
  }
}

} // namespace options

int main(int argc, char **argv) {
  using namespace compyled;
  if (!cl::ParseCommandLineOptions(argc, argv, "compyled: python ahead-of-time compiler",
                                   &errs())) {
    return EXIT_FAILURE;
  }

  if (options::InputFile.empty()) {
    std::cerr << "Input file not provided" << std::endl;
    return EXIT_FAILURE;
  }

  const auto InputFilePath = std::filesystem::path(options::InputFile.c_str());
  auto OutputFilePath = std::filesystem::current_path() / InputFilePath.filename();
  if (!options::ExecutableFile.empty()) {
    OutputFilePath = std::filesystem::path(options::ExecutableFile.c_str());
  }
  OutputFilePath.replace_extension(); // Remove any extension

  auto OptLevel = options::getOptimizationLevel(options::OptLevel);
  if (!OptLevel) {
    std::cerr << "Invalid optimization level -O" << options::OptLevel << std::endl;
    return EXIT_FAILURE;
  }

  auto FileStream = std::ifstream(InputFilePath);
  auto StringStream = std::stringstream();
  StringStream << FileStream.rdbuf();

  auto Tokenizer = lexer::Tokenizer(InputFilePath.filename().c_str(), StringStream.str());
  auto Program = parser::parseFile(Tokenizer);
  auto Generator = ir::IRGenerator(Program.get());

  Generator.generate();
  ir::opt::runOptimizationPasses(Generator.getModule(), *OptLevel);

  if (options::EmitLLVMIR) {
    auto IROutputPath = OutputFilePath;
    IROutputPath.replace_extension(".ll");
    ir::generateIRFile(Generator.getModule(), IROutputPath);
  }

  auto ObjectFilePath = OutputFilePath;
  ObjectFilePath.replace_extension(".o");
  codegen::generateObjectFile(Generator.getModule(), ObjectFilePath);

  codegen::generateExecutableFile(ObjectFilePath, OutputFilePath);

  if (!options::SaveTemps && !std::filesystem::remove(ObjectFilePath)) {
    std::cerr << "Could not delete object path" << std::endl;
    EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}