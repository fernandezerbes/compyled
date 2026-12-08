# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define void @count(i64 %n)
def count(n: int) -> None:
    total: int = 0
    # CHECK: store i64 2, ptr %i.addr
    # CHECK: [[STOP:%.*]] = load i64, ptr %n.addr
    # CHECK: br label %[[COND:.*]]
    # CHECK: [[COND]]:
    # CHECK: [[I:%.*]] = load i64, ptr %i.addr
    # CHECK: [[CMP:%.*]] = icmp slt i64 [[I]], [[STOP]]
    # CHECK: br i1 [[CMP]], label %[[BODY:.*]], label %[[ELSE:.*]]
    # CHECK: [[BODY]]:
    # CHECK: [[INC:for.inc.*]]:
    # CHECK: [[NEXT:%.*]] = add i64 {{.*}}, 3
    # CHECK: store i64 [[NEXT]], ptr %i.addr
    # CHECK: br label %[[COND]]
    for i in range(2, n, 3):
        # continue jumps to the increment, break skips the else block
        if i == 5:
            # CHECK: br label %[[INC]]
            continue
        if i == 8:
            # CHECK: br label %[[END:.*]]
            break
        total += i
    else:
        # CHECK: [[ELSE]]:
        # CHECK: store i64 {{.*}}, ptr %total.addr
        # CHECK: br label %[[END]]
        total = -1
    # CHECK: [[END]]:
