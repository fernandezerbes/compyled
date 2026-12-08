# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

total: int = 0
for i in range(5):
    total += i
print(total)

for j in range(3, 7):
    print(j)

for k in range(0, 20, 6):
    print(k)

for m in range(5, 5):
    print(m)
else:
    print(-1)

n: int = 4
for p in range(n):
    n = 100
    print(p)
