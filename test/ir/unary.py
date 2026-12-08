# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define void @unary(i64 %i, double %f, i1 %b)
def unary(i: int, f: float, b: bool) -> None:
    r: int = 0
    x: float = 0.0
    c: bool = False
    # CHECK: sub i64 0,
    r = -i
    # CHECK: xor i64 {{.*}}, -1
    r = ~i
    # CHECK: [[I:%.*]] = load i64, ptr %i.addr
    # CHECK-NEXT: store i64 [[I]], ptr %r.addr
    r = +i
    # CHECK: fneg double
    x = -f
    # CHECK: icmp eq i64 {{.*}}, 0
    c = not i
    # CHECK: fcmp {{[ou]}}eq double {{.*}}, 0.000000e+00
    c = not f
    # CHECK: xor i1 {{.*}}, true
    c = not b
