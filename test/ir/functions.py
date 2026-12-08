# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define i32 @main()
# CHECK: [[SUM:%.*]] = call i64 @add(i64 1, i64 2)
# CHECK: call i1 @positive(i64 [[SUM]])


# CHECK-LABEL: define i64 @add(i64 %a, i64 %b)
def add(a: int, b: int) -> int:
    # CHECK: [[R:%.*]] = add i64
    # CHECK: ret i64 [[R]]
    return a + b


# CHECK-LABEL: define i1 @positive(i64 %n)
def positive(n: int) -> bool:
    # CHECK: [[R:%.*]] = icmp sgt i64
    # CHECK: ret i1 [[R]]
    return n > 0


# CHECK-LABEL: define double @identity(double %x)
def identity(x: float) -> float:
    # CHECK: ret double
    return x


# A return is added to functions returning None
# CHECK-LABEL: define void @implicit_return(i64 %n)
def implicit_return(n: int) -> None:
    # CHECK: ret void
    n += 1


# CHECK-LABEL: define i64 @recurse(i64 %n)
def recurse(n: int) -> int:
    # CHECK: call i64 @recurse(i64
    return recurse(n - 1)


positive(add(1, 2))
