# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

def fibonacci(n: int) -> int:
    a: int = 0
    b: int = 1
    next_value: int = 0

    for i in range(n):
        next_value = a + b
        a = b
        b = next_value

    return a


print(fibonacci(40))
