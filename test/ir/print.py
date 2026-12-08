# RUN: rm -rf %t && mkdir -p %t
# RUN: cpy %s -O0 -emit-llvm -o %t/prog
# RUN: FileCheck %s < %t/prog.ll


# CHECK-DAG: @[[INTS:.*]] = private unnamed_addr constant {{.*}} c"{{%[a-z]*d}} {{%[a-z]*d}}\0A\00"
# CHECK-DAG: @[[EMPTY:.*]] = private unnamed_addr constant {{.*}} c"\0A\00"
# CHECK-DAG: @[[TRUE:.*]] = private unnamed_addr constant {{.*}} c"True\00"
# CHECK-DAG: @[[FALSE:.*]] = private unnamed_addr constant {{.*}} c"False\00"
# CHECK-DAG: @[[BOOL:.*]] = private unnamed_addr constant {{.*}} c"%s\0A\00"

# CHECK-LABEL: define i32 @main()
# CHECK: call i32 (ptr, ...) @printf(ptr @[[INTS]], i64 1, i64 2)
print(1, 2)
# CHECK: call i32 (ptr, ...) @printf(ptr @[[EMPTY]])
print()
# CHECK: br i1 true
# CHECK: store ptr @[[TRUE]], ptr [[RES:%.*]],
# CHECK: store ptr @[[FALSE]], ptr [[RES]],
# CHECK: [[STR:%.*]] = load ptr, ptr [[RES]]
# CHECK: call i32 (ptr, ...) @printf(ptr @[[BOOL]], ptr [[STR]])
print(True)

# CHECK: declare i32 @printf(ptr, ...)
# CHECK-NOT: declare i32 @printf
