# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

def power_mod(base: int, exponent: int, modulus: int) -> int:
    result: int = 1
    base %= modulus
    while exponent > 0:
        if exponent & 1 == 1:
            result = result * base % modulus
        exponent >>= 1
        base = base * base % modulus
    return result


print(power_mod(2, 10, 1000), power_mod(3, 200, 10007), power_mod(7, 0, 13))
