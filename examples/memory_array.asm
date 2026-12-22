# Operations with an array in memory

mov rg1 6700 # Array base address

inp rg2 # Array size

# Check if array size is valid
cmp rg2 0
jle invalid_input
cmp rg2 1000
jg invalid_input

mov rf1 rg1
mov rf2 rg2
call init_array

mov rf1 rg1
mov rf2 rg2
call fill_array

mov rf1 rg1
mov rf2 rg2
call print_array

halt

invalid_input:
    out -1
    halt

init_array: # rf1 = base addr, rf2 = array size
    mov [rf1] 0
    add rf1 4
    sub rf2 1
    cmp rf2 0
    jg init_array
    ret

fill_array:
    mov [rf1] rf2
    add rf1 4
    sub rf2 1
    cmp rf2 0
    jg fill_array
    ret

print_array: # rf1 = base addr, rf2 = array size
    mov rf3 [rf1]
    out rf3
    add rf1 4
    sub rf2 1
    cmp rf2 0
    jg print_array
    ret
