# Prints the sequence of numbers from N to 0.

inp rg1
cmp rg1 0
jg loop_start
halt

loop_start:
    sub rg1 1
    out rg1
    cmp rg1 0
    jg loop_start
halt

