# Performs arithmetic operations to print 67.

mov rg1 6
mov rg2 10
mul rg1 rg2
push rg1

mov rg1 6
mov rg2 7
xor rg1 rg2
push rg1

pop rg1
pop rg2
add rg1 rg2
push rg1

mov rg1 7
and rg1 3
pop rg2
add rg1 rg2

mov rzv 50
div rzv 5
add rg1 rzv

mov rg5 6
mov rg4 1
or rg4 rg5
mov rzv rg4
sub rg1 rzv

out rg1
halt
