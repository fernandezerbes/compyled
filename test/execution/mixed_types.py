# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

i: int = 3
f: float = 0.5
t: bool = True
g: float = 4
print(i + f > 3, f * i < 2, g / 8 > 0, g > 3)
print(i + t, t + i, i * t, i - t)
print(i / 2 > 1, i / 2 < 2, i > f)
