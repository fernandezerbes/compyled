# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

for i in range(10):
    if i == 2:
        continue
    if i == 5:
        break
    print(i)
else:
    print(-1)

j: int = 0
while j < 10:
    j += 1
    if j % 2 == 0:
        continue
    if j > 6:
        break
    print(j)
else:
    print(-2)
