# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define i32 @main()
# CHECK: call i64 @combine(i64 1, i64 10, i64 100)
# CHECK: call i64 @combine(i64 1, i64 2, i64 100)
# CHECK: call i64 @combine(i64 1, i64 2, i64 3)


# CHECK-LABEL: define i64 @combine(i64 %a, i64 %b, i64 %c)
def combine(a: int, b: int = 10, c: int = 100) -> int:
    return a + b + c


combine(1)
combine(1, 2)
combine(1, 2, 3)
