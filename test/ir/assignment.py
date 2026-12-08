# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define void @assignment()
def assignment() -> None:
    # CHECK: store i64 1, ptr %a.addr
    a: int = 1
    # CHECK: store i64 2, ptr %b.addr
    b: int = 2
    # CHECK-DAG: store i64 3, ptr %a.addr
    # CHECK-DAG: store i64 3, ptr %b.addr
    a = b = 3
    # CHECK: [[A:%.*]] = load i64, ptr %a.addr
    # CHECK: [[ADD:%.*]] = add i64 [[A]], 4
    # CHECK: store i64 [[ADD]], ptr %a.addr
    a += 4
    # CHECK: [[SUB:%.*]] = sub i64 {{.*}}, 5
    # CHECK: store i64 [[SUB]], ptr %a.addr
    a -= 5
    # CHECK: [[SHL:%.*]] = shl i64 {{.*}}, 6
    # CHECK: store i64 [[SHL]], ptr %a.addr
    a <<= 6
