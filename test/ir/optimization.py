# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O2 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# The call to add is inlined and constant folded
# CHECK-LABEL: define {{.*}}i32 @main()
# CHECK-NOT: call {{.*}}@add
# CHECK: call {{.*}}@printf({{.*}}, i64 {{.*}}5)


# Local variables are promoted to registers
# CHECK-LABEL: define {{.*}}i64 @triangle(i64 {{.*}}%n)
# CHECK-NOT: alloca
# CHECK-NOT: load
# CHECK-NOT: store
# CHECK: ret i64
def triangle(n: int) -> int:
    total: int = 0
    for i in range(n):
        total += i
    return total


def add(a: int, b: int) -> int:
    return a + b


print(add(2, 3))
