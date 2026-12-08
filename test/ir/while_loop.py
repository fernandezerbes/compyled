# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define void @count(i64 %n)
def count(n: int) -> None:
    # CHECK: br label %[[COND:.*]]
    # CHECK: [[COND]]:
    # CHECK: [[CMP:%.*]] = icmp sgt i64 {{.*}}, 0
    # CHECK: br i1 [[CMP]], label %[[BODY:.*]], label %[[ELSE:.*]]
    # CHECK: [[BODY]]:
    while n > 0:
        n -= 1
        # continue jumps to the condition, break skips the else block
        if n == 5:
            # CHECK: br label %[[COND]]
            continue
        if n == 2:
            # CHECK: br label %[[END:.*]]
            break
    # CHECK: br label %[[COND]]
    else:
        # CHECK: [[ELSE]]:
        # CHECK: store i64 7, ptr %n.addr
        # CHECK: br label %[[END]]
        n = 7
    # CHECK: [[END]]:
