inp rg1
clock rg2
loop_start:
    clock rg3
    sub rg3 rg2
    cmp rg3 rg1
    jl loop_start
out rg1
halt
