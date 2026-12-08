
# `compyled`
*The beauty of [Python](https://www.python.org/) at machine speeds.*

`compyled` is an [ahead-of-time compiler](https://en.wikipedia.org/wiki/Ahead-of-time_compilation) for a typed subset of Python.
The goal of this project is to have the simplicity of Python without the runtime overhead of the CPython interpreter, learning about compiler construction and [LLVM](https://llvm.org/) along the way.

# How to use

To compile a python source file run:

```bash
cpy <python-file-path>
```

This will an executable in the current working directory with the same name as the python source and without extension.

You can also provide an output file path with the `-o` option:

```bash
cpy <python-file-path> -o <executable-file-path>
```

`compyled` supports different levels of optimization by passing `-OX` flags, where `X` is an integer from 0 (less agressive) to 3 (most aggresive).

```bash
cpy <python-file-path> -O3
```

It's also possible to emit the LLVM IR and keep object files with the `-emit-llvm` and `-save-temps` options respectively:

```bash
cpy <python-file-path> -emit-llvm -save-temps
```

# Feature status
## Completed
- [Lexer](https://en.wikipedia.org/wiki/Lexical_analysis)
- [Recursive descent parser](https://en.wikipedia.org/wiki/Recursive_descent_parser) for an [LL1](https://en.wikipedia.org/wiki/LL_grammar) subset of the Python grammar
- [LLVM IR](https://llvm.org/docs/LangRef.html) generation

## In Progress
- [Semantic analysis](https://en.wikipedia.org/wiki/Semantic_analysis_(compilers))



> [!NOTE]
> AI usage disclosure: the source code of `compyled` is fully **human**-generated because one of the goals is to *learn* about compiler construction and LLVM. I've used AI-assisted code generation for testing (almost everything under [/test](test) and [/unittests](unittests)).
