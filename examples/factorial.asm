inp rg1

cmp rg1 0
je factorial_of_zero
jl invalid_input

cmp rg1 13
jge invalid_input # 32-bit int overflow

mov rzv 1
count_loop:
    mul rzv rg1
    sub rg1 1
    cmp rg1 0
    jg count_loop
out rzv
halt

factorial_of_zero:
    out 1
    halt

invalid_input:
    out -1
    halt
