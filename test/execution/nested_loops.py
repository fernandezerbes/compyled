# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

count: int = 0
for i in range(6):
    for j in range(6):
        if j > i:
            break
        if (i + j) % 2 != 0:
            continue
        count += i * 10 + j
print(count)

row: int = 0
col: int = 0
while row < 3:
    col = 0
    while col < 3:
        print(row, col)
        col += 1
    row += 1
