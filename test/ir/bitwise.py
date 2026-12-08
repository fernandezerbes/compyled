# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define void @bitwise(i64 %a, i64 %b)
def bitwise(a: int, b: int) -> None:
    r: int = 0
    # CHECK: and i64
    r = a & b
    # CHECK: or i64
    r = a | b
    # CHECK: xor i64
    r = a ^ b
    # CHECK: shl i64
    r = a << b
    # CHECK: ashr i64
    r = a >> b
