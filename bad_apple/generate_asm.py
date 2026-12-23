FRAME_WIDTH = 256
FRAME_HEIGHT = 144
FRAME_SIZE = FRAME_WIDTH * FRAME_HEIGHT
FRAMES_COUNT = 5478
RAW_FILE_PATH = "bad_apple.raw"
ASM_FILE_PATH = "bad_apple.asm"

def u32_to_i32(x):
    x &= 0xFFFFFFFF
    return x - 0x100000000 if x & 0x80000000 else x

with open(ASM_FILE_PATH, "w") as asmf:
    asmf.write(f"""
        stagegetres rg2 rg3
        cmp rg2 256
        jl exit
        cmp rg3 144
        jl exit

        stagesetfmt 0 # gray8

        mov rg5 0

        clock rfr

        mov rg4 0
        frame_loop:
            call draw_frame
            add rg4 1
            cmp rg4 {FRAMES_COUNT}
            jl frame_loop

        halt

        exit:
            out -1
            halt

        draw_frame:
            mov rf1 0
            y_loop:
                mov rf4 rg2
                mul rf4 rf1
                mul rf4 4
                add rf4 2000000000

                mov rf5 256
                mul rf5 rf1
                mul rf5 4
                add rf5 video_data
                add rf5 rg5

                mov rf3 256
                mul rf3 4
                add rf3 rf5

                x_loop:
                    mov [rf4] [rf5]
                    add rf4 4
                    add rf5 4

                    cmp rf5 rf3
                    jl x_loop

                add rf1 1
                cmp rf1 144
                jl y_loop
            add rg5 {FRAME_WIDTH * FRAME_HEIGHT * 4}
            stageupd

            sleep_loop:
               clock rf1
               sub rf1 rfr
               cmp rf1 40
               jl sleep_loop
            add rfr 40

            ret

        video_data= int[{FRAME_WIDTH * FRAME_HEIGHT * FRAMES_COUNT}] {{""")


    with open(RAW_FILE_PATH, "rb") as vidf:
        while True:
            plane = vidf.read(FRAME_SIZE)
            if len(plane) != FRAME_SIZE:
                break

            for y in range(FRAME_HEIGHT):
                for x in range(FRAME_WIDTH):
                    faddr = (y * FRAME_WIDTH + x)
                    fval = plane[faddr]

                    asmf.write(f"{u32_to_i32(fval)} ")

    asmf.write("}\n")



