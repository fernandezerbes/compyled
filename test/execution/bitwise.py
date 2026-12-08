# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

a: int = 202
b: int = 87
print(a & b, a | b, a ^ b)
print(a << 3, a >> 2, ~a, -a >> 1)
print(a & b | a ^ b)
print(True & False, True | False, True ^ True)
