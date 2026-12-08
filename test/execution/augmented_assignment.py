# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

a: int = 100
a += 5
print(a)
a -= 15
print(a)
a *= 3
print(a)
a //= 7
print(a)
a %= 11
print(a)
a <<= 4
print(a)
a >>= 2
print(a)
a &= 13
print(a)
a |= 48
print(a)
a ^= 21
print(a)
f: float = 10.0
f /= 4
f += 1
print(f > 3, f < 4)
