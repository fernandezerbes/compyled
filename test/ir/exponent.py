# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define void @exponent(i64 %n, double %x)
def exponent(n: int, x: float) -> None:
    # CHECK: [[N:%.*]] = load i64, ptr %n.addr
    # CHECK: [[BASE:%.*]] = sitofp i64 [[N]] to double
    # CHECK: call double @llvm.pow.f64(double [[BASE]], double 5.000000e-01)
    r: float = n ** 0.5
    # CHECK: call double @llvm.pow.f64(double {{.*}}, double {{.*}})
    r = x ** x
