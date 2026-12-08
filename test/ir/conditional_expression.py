# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define i64 @maximum(i64 %a, i64 %b)
def maximum(a: int, b: int) -> int:
    # CHECK: [[COND:%.*]] = icmp sgt i64
    # CHECK: [[RES:%.*]] = alloca i64
    # CHECK: br i1 [[COND]], label %[[THEN:.*]], label %[[ELSE:.*]]
    # CHECK: [[THEN]]:
    # CHECK: [[A:%.*]] = load i64, ptr %a.addr
    # CHECK: store i64 [[A]], ptr [[RES]]
    # CHECK: br label %[[END:.*]]
    # CHECK: [[ELSE]]:
    # CHECK: [[B:%.*]] = load i64, ptr %b.addr
    # CHECK: store i64 [[B]], ptr [[RES]]
    # CHECK: br label %[[END]]
    # CHECK: [[END]]:
    # CHECK: [[R:%.*]] = load i64, ptr [[RES]]
    # CHECK: ret i64 [[R]]
    return a if a > b else b
