#!/bin/bash

SOURCES="example six_seven zero_div adder movc"

for a in $SOURCES; do
    bin/vm_asm -i "examples/${a}.asm" -o "examples_bin/${a}.spbc"
done
