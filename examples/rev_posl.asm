# Reverse an integer array using stack.

inp rg1 # Numbers count

cmp rg1 0
jl invalid_input
je exit

mov rg2 0
input_loop:
    inp rg3
    push rg3

    add rg2 1
    cmp rg2 rg1
    jl input_loop

mov rg2 0
output_loop:
    pop rg3
    out rg3

    add rg2 1
    cmp rg2 rg1
    jl output_loop
halt

invalid_input:
    halt

exit:
    halt
