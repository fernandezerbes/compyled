# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK: source_filename = "types.py"
# CHECK-LABEL: define i32 @main()
# CHECK: ret i32 0


# CHECK-LABEL: define void @types(i64 %i, double %f, i1 %b)
def types(i: int, f: float, b: bool) -> None:
    # CHECK: %i.addr = alloca i64
    # CHECK: store i64 %i, ptr %i.addr
    # CHECK: %f.addr = alloca double
    # CHECK: store double %f, ptr %f.addr
    # CHECK: %b.addr = alloca i1
    # CHECK: store i1 %b, ptr %b.addr

    # CHECK: %x.addr = alloca i64
    # CHECK: store i64 42, ptr %x.addr
    x: int = 42
    # CHECK: %y.addr = alloca double
    # CHECK: store double 2.500000e+00, ptr %y.addr
    y: float = 2.5
    # CHECK: %z.addr = alloca i1
    # CHECK: store i1 true, ptr %z.addr
    z: bool = True
    # CHECK: ret void
