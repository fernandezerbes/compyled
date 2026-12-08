# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

def is_prime(n: int) -> bool:
    result: bool = n > 1
    d: int = 2
    while d * d <= n:
        if n % d == 0:
            result = False
            break
        d += 1
    return result


for n in range(60):
    if is_prime(n):
        print(n)
