# Prints a pre-initialized array from RAM.

mov rzv 0
mov rg1 array_size
mov rg1 [rg1]
mul rg1 4
loop_start:
    mov rg2 array
    add rg2 rzv
    mov rg3 [rg2]
    out rg3
    add rzv 4
    cmp rzv rg1
    jl loop_start
halt

array_size= int 10
array= int[10] {1 2 3 4 5 6 7 8 9}
