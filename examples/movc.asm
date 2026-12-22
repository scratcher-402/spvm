# Demonstrates difference between `movc`, `movs` and `mov` instructions.

mov rzv 0
mov rg1 65793

movc rzv rg1
out rzv

movs rzv rg1
out rzv

mov rzv rg1
out rzv

halt
