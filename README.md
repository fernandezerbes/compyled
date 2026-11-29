
# `compyled`
*The beauty of [Python](https://www.python.org/) at machine speeds.*

`compyled` is an [ahead-of-time compiler](https://en.wikipedia.org/wiki/Ahead-of-time_compilation) for a typed subset of Python.
The goal of this project is to have the simplicity of Python without the runtime overhead of the CPython interpreter, learning about compiler construction and [LLVM](https://llvm.org/) along the way.

# Feature status
## Completed
- [Lexer](https://en.wikipedia.org/wiki/Lexical_analysis)
- [Recursive descent parser](https://en.wikipedia.org/wiki/Recursive_descent_parser) for an [LL1](https://en.wikipedia.org/wiki/LL_grammar) subset of the Python grammar

## In Progress
- [Semantic analysis](https://en.wikipedia.org/wiki/Semantic_analysis_(compilers))
- [LLVM IR](https://llvm.org/docs/LangRef.html) generation



> [!NOTE]
> AI usage disclosure: the source code of `compyled` is fully **human**-generated because one of the goals is to *learn* about compiler construction and LLVM. I've used AI-assisted code generation for unit-tests (everything under [/tests](tests)).
