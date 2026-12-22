# Counts Nth Fibonacci number.

inp rg1

cmp rg1 1
jl invalid_input

cmp rg1 2
jle first_or_second

mov rg2 2 # Current index
mov rg3 1 # F(n-1)
mov rg4 1 # F(n-2)

loop_start:
    add rg2 1
    mov rzv rg4
    add rzv rg3
    # now rzv = F(n)

    # Update previous values
    mov rg4 rg3
    mov rg3 rzv

    cmp rg2 rg1
    jl loop_start

out rzv
halt

first_or_second:
    out 1
    halt

invalid_input:
    out -1
    halt
