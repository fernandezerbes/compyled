#include "ir/IRGenerator.h"
#include "frontend/Parser.h"
#include "frontend/Tokenizer.h"
#include <fstream>
#include <gtest/gtest.h>

using namespace compyled;

TEST(Basic, CanGenerateIR) {
  lexer::Tokenizer Tokenizer("source.py", "def fibonacci(n: int) -> int:\n"
                                          "    a: int = 0\n"
                                          "    b: int = 1\n"
                                          "    for i in range(n):\n"
                                          "        tempa: int = a\n"
                                          "        tempb: int = b\n"
                                          "        a = tempb\n"
                                          "        b = tempa + tempb\n"
                                          "    return a\n"
                                          "print(fibonacci(40))\n");
  auto Program = parser::parseFile(Tokenizer);
  auto Generator = ir::IRGenerator(Program.get());
  Generator.generate();
  auto file = std::ofstream("program.ll");
  Generator.printIR(file);
}
