#!/bin/bash

SOURCES="example six_seven zero_div adder movc pelmeni factorial fib rev_posl functions memory_array timer circle data_section_array"

for a in $SOURCES; do
    bin/vm_asm -i "examples/${a}.asm" -o "examples_bin/${a}.spbc"
done
