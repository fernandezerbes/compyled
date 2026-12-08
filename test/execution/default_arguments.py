# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

def combine(a: int, b: int = 10, c: int = 100) -> int:
    return a + b * 2 + c * 3


print(combine(1))
print(combine(1, 2))
print(combine(1, 2, 3,))
