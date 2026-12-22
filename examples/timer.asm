# Implements sleep function

inp rg1
mov rf1 rg1
call sleep
out rg1
halt

sleep: # rf1 = time in ms
    clock rf2
    loop_start:
        clock rf3
        sub rf3 rf2
        cmp rf3 rf1
        jl loop_start
    ret
