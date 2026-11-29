#include "ir/IRGenerator.h"
#include "frontend/Parser.h"
#include "frontend/Tokenizer.h"
#include <fstream>
#include <gtest/gtest.h>

using namespace compyled;

TEST(Basic, CanGenerateIR) {
  lexer::Tokenizer Tokenizer("source.py",
                             "def foo(a: int, b: float) -> None:\n    1.5 + 2\n    return\n");
  auto Program = parser::parseFile(Tokenizer);
  auto Generator = ir::IRGenerator(Program.get());
  Generator.generate();
  auto file = std::ofstream("program.ll");
  Generator.printIR(file);
}
