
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
- Code generation, currently for x86 only
- [`int`](https://docs.python.org/3/builtins/stdtypes.html#numeric-types-int-float-complex), [`float`](https://docs.python.org/3/builtins/stdtypes.html#numeric-types-int-float-complex), and [`bool`](https://docs.python.org/3/builtins/stdtypes.html#typebool) types
- A built-in implementation of `print` that supports a variable number of arguments, implemented via C's [printf](https://man7.org/linux/man-pages/man3/printf.3.html) function.

## In Progress
- [Semantic analysis](https://en.wikipedia.org/wiki/Semantic_analysis_(compilers))

# Example usage

The following is an example program that can be currently `compyled`:

```python
# fast_exponentiation.py

def power_mod(base: int, exponent: int, modulus: int) -> int:
    result: int = 1
    base %= modulus
    while exponent > 0:
        if exponent & 1 == 1:
            result = result * base % modulus
        exponent >>= 1
        base = base * base % modulus
    return result


print(power_mod(2, 10, 1000), power_mod(3, 200, 10007), power_mod(7, 0, 13))
```

Note that all variables must be typed and every definition needs a value. To compile this, you can compile and run with:

```bash
# Compile
cpy -O0 fast_exponentiation.py -emit-llvm
# Run
./fast_exponentiation.py
24 2574 1
```

Since we used the `emit-llvm` flag, `cpy` also emits the LLVM IR file, in this case for the `O2` level of optimization:


```LLVM
; ModuleID = 'fast_exponentiation'
source_filename = "fast_exponentiation.py"

@print.fmt = private unnamed_addr constant [10 x i8] c"%d %d %d\0A\00", align 1

; Function Attrs: nofree nounwind
define noundef i32 @main() local_unnamed_addr #0 {
if.end.i13.7:
  %0 = tail call i32 (ptr, ...) @printf(ptr nonnull dereferenceable(1) @print.fmt, i64 24, i64 2574, i64 1)
  ret i32 0
}

; Function Attrs: nofree norecurse nosync nounwind memory(none)
define i64 @power_mod(i64 %base, i64 %exponent, i64 %modulus) local_unnamed_addr #1 {
power_mod.entry:
  %cmp25 = icmp sgt i64 %exponent, 0
  br i1 %cmp25, label %while.body, label %return

while.body:                                       ; preds = %power_mod.entry, %if.end
  %mul12.pn = phi i64 [ %mul12, %if.end ], [ %base, %power_mod.entry ]
  %result.addr.027 = phi i64 [ %result.addr.1, %if.end ], [ 1, %power_mod.entry ]
  %exponent.addr.026 = phi i64 [ %shr, %if.end ], [ %exponent, %power_mod.entry ]
  %base.addr.028 = srem i64 %mul12.pn, %modulus
  %and = and i64 %exponent.addr.026, 1
  %cmp5.not = icmp eq i64 %and, 0
  br i1 %cmp5.not, label %if.end, label %if.then

if.then:                                          ; preds = %while.body
  %mul = mul i64 %base.addr.028, %result.addr.027
  %mod8 = srem i64 %mul, %modulus
  br label %if.end

if.end:                                           ; preds = %if.then, %while.body
  %result.addr.1 = phi i64 [ %mod8, %if.then ], [ %result.addr.027, %while.body ]
  %shr = lshr i64 %exponent.addr.026, 1
  %mul12 = mul i64 %base.addr.028, %base.addr.028
  %cmp.not = icmp samesign ult i64 %exponent.addr.026, 2
  br i1 %cmp.not, label %return, label %while.body

return:                                           ; preds = %if.end, %power_mod.entry
  %result.addr.0.lcssa = phi i64 [ 1, %power_mod.entry ], [ %result.addr.1, %if.end ]
  ret i64 %result.addr.0.lcssa
}

; Function Attrs: nofree nounwind
declare noundef i32 @printf(ptr noundef readonly captures(none), ...) local_unnamed_addr #0

attributes #0 = { nofree nounwind }
attributes #1 = { nofree norecurse nosync nounwind memory(none) }
```

As you can see, this level has no `alloca` instructions because `O2` runs [Mem2Reg](https://llvm.org/doxygen/Mem2Reg_8cpp_source.html). Recompiling with `O0` gives:

```LLVM
; ModuleID = 'fast_exponentiation'
source_filename = "fast_exponentiation.py"

@print.fmt = private unnamed_addr constant [10 x i8] c"%d %d %d\0A\00", align 1

define i32 @main() {
main.entry:
  %power_mod.ret = call i64 @power_mod(i64 2, i64 10, i64 1000)
  %power_mod.ret1 = call i64 @power_mod(i64 3, i64 200, i64 10007)
  %power_mod.ret2 = call i64 @power_mod(i64 7, i64 0, i64 13)
  %0 = call i32 (ptr, ...) @printf(ptr @print.fmt, i64 %power_mod.ret, i64 %power_mod.ret1, i64 %power_mod.ret2)
  ret i32 0
}

define i64 @power_mod(i64 %base, i64 %exponent, i64 %modulus) {
power_mod.entry:
  %base.addr = alloca i64, align 8
  store i64 %base, ptr %base.addr, align 4
  %exponent.addr = alloca i64, align 8
  store i64 %exponent, ptr %exponent.addr, align 4
  %modulus.addr = alloca i64, align 8
  store i64 %modulus, ptr %modulus.addr, align 4
  %result.addr = alloca i64, align 8
  store i64 1, ptr %result.addr, align 4
  %base1 = load i64, ptr %base.addr, align 4
  %modulus2 = load i64, ptr %modulus.addr, align 4
  %mod = srem i64 %base1, %modulus2
  store i64 %mod, ptr %base.addr, align 4
  br label %while.cond

while.cond:                                       ; preds = %if.end, %power_mod.entry
  %exponent3 = load i64, ptr %exponent.addr, align 4
  %cmp = icmp sgt i64 %exponent3, 0
  br i1 %cmp, label %while.body, label %return

while.body:                                       ; preds = %while.cond
  %exponent4 = load i64, ptr %exponent.addr, align 4
  %and = and i64 %exponent4, 1
  %cmp5 = icmp eq i64 %and, 1
  br i1 %cmp5, label %if.then, label %if.end

if.then:                                          ; preds = %while.body
  %result = load i64, ptr %result.addr, align 4
  %base6 = load i64, ptr %base.addr, align 4
  %mul = mul i64 %result, %base6
  %modulus7 = load i64, ptr %modulus.addr, align 4
  %mod8 = srem i64 %mul, %modulus7
  store i64 %mod8, ptr %result.addr, align 4
  br label %if.end

if.end:                                           ; preds = %if.then, %while.body
  %exponent9 = load i64, ptr %exponent.addr, align 4
  %shr = ashr i64 %exponent9, 1
  store i64 %shr, ptr %exponent.addr, align 4
  %base10 = load i64, ptr %base.addr, align 4
  %base11 = load i64, ptr %base.addr, align 4
  %mul12 = mul i64 %base10, %base11
  %modulus13 = load i64, ptr %modulus.addr, align 4
  %mod14 = srem i64 %mul12, %modulus13
  store i64 %mod14, ptr %base.addr, align 4
  br label %while.cond

return:                                           ; preds = %while.cond
  %result15 = load i64, ptr %result.addr, align 4
  ret i64 %result15
}

declare i32 @printf(ptr, ...)
```

# AI uses

> [!NOTE]
> AI usage disclosure: the source code of `compyled` is fully **human**-generated because one of the goals is to *learn* about compiler construction with LLVM. I've used AI-assisted code generation for testing (almost everything under [/test](test) and [/unittests](unittests)).
