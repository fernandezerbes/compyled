# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

def gcd(a: int, b: int) -> int:
    t: int = 0
    while b != 0:
        t = b
        b = a % b
        a = t
    return a


print(gcd(1071, 462), gcd(17, 5), gcd(100, 100), gcd(7, 0))
