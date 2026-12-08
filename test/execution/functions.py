# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

def add(a: int, b: int) -> int:
    return a + b


def scale(x: float, factor: int) -> float:
    return x * factor


def is_even(n: int) -> bool:
    return n % 2 == 0


def twice(n: int) -> int:
    return add(n, n)


print(add(2, 3), add(add(1, 2), twice(10)))
print(scale(1.5, 4) > 5, scale(1.5, 4) < 7)
print(is_even(4), is_even(5))
print(twice(21))
