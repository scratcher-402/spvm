# Draws a circle on the screen.

stagegetres rg2 rg3
out rg2
out rg3


mov rf1 rg2
mov rf2 rg3
call min
mov rg1 rfr
div rg1 2
out rg1

mov rf5 rg1
mul rf5 rf5

stagesetfmt 0 # gray8

clock rg4
mov [6700] rg4

mov rg4 0
y_loop:
    mov rg5 0
    x_loop:
        mov rzv rg4
        mul rzv rg2
        add rzv rg5
        mul rzv 4
        add rzv 2000000000

        mov rf1 rg1
        mov rf2 rg4
        mov rf3 rg5
        call dist
        cmp rfr rf5
        jle in_circle
        jg out_circle

        in_circle:
            mov [rzv] 255
            jmp end_if
        out_circle:
            mov [rzv] 20
        end_if:
            add rg5 1
            cmp rg5 rg2
            jl x_loop
    add rg4 1
    cmp rg4 rg3
    jl y_loop

stageupd

clock rg4
mov rg5 [6700]
sub rg4 rg5
out rg4

halt

min:
    cmp rf1 rf2
    jl min_first
    min_second:
        mov rfr rf2
        ret
    min_first:
        mov rfr rf1
        ret

dist: # rf1 - radius, rf2 - y, rf3 - x
    sub rf2 rf1
    mul rf2 rf2
    mov rfr rf2

    sub rf3 rf1
    mul rf3 rf3
    add rfr rf3

    ret
