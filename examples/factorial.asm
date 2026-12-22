# Counts a factorial of an integer.
# Uses function calls and recursion.

inp rg1

cmp rg1 13
jge invalid_input # 32-bit int overflow
cmp rg1 0
jl invalid_input

mov rf1 rg1
call factorial
out rfr
halt




factorial: # rf1 = n
    cmp rf1 0
    jle factorial_of_zero
    push rf1
    sub rf1 1
    call factorial
    pop rf2
    mul rfr rf2
    ret

    factorial_of_zero:
        mov rfr 1
        ret

invalid_input:
    out -1
    halt
