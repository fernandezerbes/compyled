# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

a: int = 3
b: int = 7
print(a < b, a <= b, a > b, a >= b, a == b, a != b)
x: float = 2.5
print(x < b, x <= a, x > a, x >= b, x == a, x != a)
print(a < x, a >= x, a == x, a != x)
print(-a < a, True == True, True != False)
