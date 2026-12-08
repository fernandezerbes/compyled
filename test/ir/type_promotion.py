# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define void @promote(i64 %i, double %f, i1 %b)
def promote(i: int, f: float, b: bool) -> None:
    # CHECK: [[I:%.*]] = load i64, ptr %i.addr
    # CHECK: [[I_FP:%.*]] = sitofp i64 [[I]] to double
    # CHECK: store double [[I_FP]], ptr %x.addr
    x: float = i

    # CHECK: [[I:%.*]] = load i64, ptr %i.addr
    # CHECK: [[F:%.*]] = load double, ptr %f.addr
    # CHECK: [[I_FP:%.*]] = sitofp i64 [[I]] to double
    # CHECK: fadd double [[I_FP]], [[F]]
    x = i + f

    # CHECK: [[F:%.*]] = load double, ptr %f.addr
    # CHECK: [[B:%.*]] = load i1, ptr %b.addr
    # CHECK: [[B_FP:%.*]] = uitofp {{.*}}i1 [[B]] to double
    # CHECK: fmul double [[F]], [[B_FP]]
    x = f * b

    # CHECK: [[B:%.*]] = load i1, ptr %b.addr
    # CHECK: [[I:%.*]] = load i64, ptr %i.addr
    # CHECK: [[B_INT:%.*]] = zext {{.*}}i1 [[B]] to i64
    # CHECK: add i64 [[B_INT]], [[I]]
    y: int = b + i

    # True division always produces a float
    # CHECK: sitofp i64 {{.*}} to double
    # CHECK: sitofp i64 {{.*}} to double
    # CHECK: fdiv double
    x = i / i
