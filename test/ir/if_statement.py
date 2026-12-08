# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-LABEL: define i64 @classify(i64 %n)
def classify(n: int) -> int:
    r: int = 0
    # CHECK: [[NEG:%.*]] = icmp slt i64 {{.*}}, 0
    # CHECK: br i1 [[NEG]], label %[[THEN:.*]], label %[[ELIF:.*]]
    if n < 0:
        # CHECK: [[THEN]]:
        # CHECK: store i64 1, ptr %r.addr
        # CHECK: br label %[[END:.*]]
        r = 1
    # CHECK: [[ELIF]]:
    # CHECK: [[ZERO:%.*]] = icmp eq i64 {{.*}}, 0
    # CHECK: br i1 [[ZERO]], label %[[ELIF_THEN:.*]], label %[[ELSE:.*]]
    elif n == 0:
        # CHECK: [[ELIF_THEN]]:
        # CHECK: store i64 2, ptr %r.addr
        # CHECK: br label %[[END]]
        r = 2
    else:
        # CHECK: [[ELSE]]:
        # CHECK: store i64 3, ptr %r.addr
        # CHECK: br label %[[END]]
        r = 3
    # CHECK: [[END]]:
    # CHECK: ret i64
    return r


# CHECK-LABEL: define i64 @early(i64 %n)
def early(n: int) -> int:
    # CHECK: br i1 {{.*}}, label %[[THEN:.*]], label %[[END:.*]]
    if n > 0:
        # CHECK: [[THEN]]:
        # CHECK-NEXT: ret i64 1
        return 1
    # CHECK: [[END]]:
    # CHECK-NEXT: ret i64 0
    return 0
