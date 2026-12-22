# Demonstrates function calls.

inp rg1

mov rf1 rg1
call check_input

mov rf1 rg1
call progression
out rfr

halt

progression: # rf1 = n
    mov rfr rf1
    add rf1 1
    mul rfr rf1
    div rfr 2
    ret

check_input: # rf1 = n
    cmp rf1 0
    jg check_input_ok
    out -1
    halt

    check_input_ok:
        ret
