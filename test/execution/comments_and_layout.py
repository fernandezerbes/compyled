# RUN: rm -rf %t && mkdir -p %t
# RUN: %python %s > %t/python.out
# RUN: cpy %s -O0 -o %t/O0
# RUN: %t/O0 > %t/O0.out
# RUN: diff %t/python.out %t/O0.out
# RUN: cpy %s -O2 -o %t/O2
# RUN: %t/O2 > %t/O2.out
# RUN: diff %t/python.out %t/O2.out

# A comment before any code

def f(a: int) -> int:  # trailing comment
    # indented comment

# unindented comment inside a body
        # over-indented comment
    return a + 1;


x: int = f(1); y: int = f(x);
print(x, y)  # done
# trailing comment at the end
    # indented trailing comment
