# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define void @integers(i64 %a, i64 %b)
def integers(a: int, b: int) -> None:
    r: bool = False
    # CHECK: icmp slt i64
    r = a < b
    # CHECK: icmp sle i64
    r = a <= b
    # CHECK: icmp sgt i64
    r = a > b
    # CHECK: icmp sge i64
    r = a >= b
    # CHECK: icmp eq i64
    r = a == b
    # CHECK: icmp ne i64
    r = a != b


# CHECK-LABEL: define void @floats(double %a, i64 %b)
def floats(a: float, b: int) -> None:
    r: bool = False
    # CHECK: sitofp
    # CHECK: fcmp olt double
    r = a < b
    # CHECK: fcmp ole double
    r = a <= b
    # CHECK: fcmp ogt double
    r = a > b
    # CHECK: fcmp oge double
    r = a >= b
    # CHECK: fcmp oeq double
    r = a == b
    # CHECK: fcmp {{[ou]}}ne double
    r = a != b
