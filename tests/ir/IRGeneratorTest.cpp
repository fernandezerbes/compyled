#include "ir/IRGenerator.h"
#include "frontend/Parser.h"
#include "frontend/Tokenizer.h"
#include <fstream>
#include <gtest/gtest.h>

using namespace compyled;

TEST(Basic, CanGenerateIR) {
  lexer::Tokenizer Tokenizer(
      "source.py", "def foo(a: int, b: float, c: bool) -> float:\n    b = b == c\n    return b\n");
  // lexer::Tokenizer Tokenizer("source.py",
  //                            "def foo(a: int, b: float, c: bool) -> float:\n    b = a + b\n    a
  //                            = " "a + c\n    b = c + b\n    b = a + b\n    return b\n");
  auto Program = parser::parseFile(Tokenizer);
  auto Generator = ir::IRGenerator(Program.get());
  Generator.generate();
  auto file = std::ofstream("program.ll");
  Generator.printIR(file);
}
