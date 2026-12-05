#include "ir/IRGenerator.h"
#include "frontend/Parser.h"
#include "frontend/Tokenizer.h"
#include <fstream>
#include <gtest/gtest.h>

using namespace compyled;

TEST(Basic, CanGenerateIR) {
  // lexer::Tokenizer Tokenizer(
  //     "source.py", "def foo(a: int, b: float, c: bool) -> float:\n    b = a ** c\n    return
  //     b\n");
  // lexer::Tokenizer Tokenizer("source.py",
  //                            "def foo(a: int, b: float, c: bool) -> float:\n    b = a + b\n    a
  //                            = " "a + c\n    b = c + b\n    b = a + b\n    return b\n");

  // lexer::Tokenizer Tokenizer(
  //     "source.py", "def foo(a: int) -> int:\n    if a > 10:\n        return 5\n    elif "
  //                  "a > 7:\n        return 6\n    else:\n        return 1\n    return 123\n");
  lexer::Tokenizer Tokenizer("source.py",
                             "def foo(a: int) -> int:\n    if a > 10:\n        a = 10\n    elif a "
                             "> 7:\n        a = 7\n    else:\n        a = 1\n    return 123\n");

  // lexer::Tokenizer Tokenizer("source.py", "def foo(a: int) -> int:    return a\nfoo(666)\n");

  auto Program = parser::parseFile(Tokenizer);
  auto Generator = ir::IRGenerator(Program.get());
  Generator.generate();
  auto file = std::ofstream("program.ll");
  Generator.printIR(file);
}
