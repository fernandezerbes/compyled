# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define void @arithmetic(i64 %a, i64 %b)
def arithmetic(a: int, b: int) -> None:
    r: int = 0
    # CHECK: [[A:%.*]] = load i64, ptr %a.addr
    # CHECK: [[B:%.*]] = load i64, ptr %b.addr
    # CHECK: [[ADD:%.*]] = add i64 [[A]], [[B]]
    # CHECK: store i64 [[ADD]], ptr %r.addr
    r = a + b
    # CHECK: sub i64
    r = a - b
    # CHECK: mul i64
    r = a * b
    # CHECK: sdiv i64
    r = a // b
    # CHECK: srem i64
    r = a % b

    # Multiplication binds tighter than addition
    # CHECK: [[MUL:%.*]] = mul i64
    # CHECK: add i64 {{.*}}, [[MUL]]
    r = a + b * a

    # Parentheses override precedence
    # CHECK: [[ADD:%.*]] = add i64
    # CHECK: mul i64 [[ADD]],
    r = (a + b) * a
