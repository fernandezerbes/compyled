# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

def collatz_length(n: int) -> int:
    length: int = 1
    while n != 1:
        n = n // 2 if n % 2 == 0 else 3 * n + 1
        length += 1
    return length


best: int = 1
best_length: int = 1
length: int = 0
for start in range(1, 1000):
    length = collatz_length(start)
    if length > best_length:
        best = start
        best_length = length
print(best, best_length)
