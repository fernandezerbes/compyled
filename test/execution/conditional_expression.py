# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

def maximum(a: int, b: int) -> int:
    return a if a > b else b


a: int = 4
print(maximum(a, 9), maximum(9, a))
x: float = 1.5 if a > 0 else 2.5
print(x > 1, x < 2)
print(True if a == 4 else False)
