# XFAIL: *
# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

four: int = 4
print(four ** 0.5 > 1, four ** 0.5 < 3, four ** 1.5 > 7)
