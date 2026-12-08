# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

def classify(n: int) -> int:
    result: int = 0
    if n < 0:
        result = -1
    elif n == 0:
        result = 0
    elif n < 10:
        result = 1
    else:
        result = 2
    return result


def sign(n: int) -> int:
    if n < 0:
        return -1
    if n > 0:
        return 1
    return 0


print(classify(-5), classify(0), classify(5), classify(50))
print(sign(-9), sign(0), sign(9))
if True:
    print(1)
if False: print(2)
else: print(3)
