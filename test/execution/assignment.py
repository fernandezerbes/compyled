# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

a: int = 1
b: int = 2
c: int = 3
a = b = c = 42
print(a, b, c)
a = b + c; b = a - c; print(a, b, c)
f: float = 0.0
f = 3
print(f > 2, f < 4)
