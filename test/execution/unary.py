# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

a: int = 5
z: int = 0
f: float = 1.5
t: bool = True
print(-a, +a, ~a, - -a)
print(not a, not z, not t, not not t)
print(not f, not 0.0, -f < -1, -f > -2)
