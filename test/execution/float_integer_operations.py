# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

x: float = 7.5
print(x + 2 > 9, x - 2 < 6, x * 2 > 14, x / 2 > 3)
print(1.5e3 > 1499, .5 > 0, 1e-1 < 1)
