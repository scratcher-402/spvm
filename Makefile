CC = gcc
CFLAGS = -O2 -fsanitize=address,undefined -g
LDFLAGS = -fsanitize=address,undefined
TARGETS = vm_asm vm_run # vm_disasm
BIN_DIR = bin/
OBJ_DIR = obj/
SRCS = $(addprefix src/, cmd.c parse.c exec.c code.c bin_format.c)
OBJS = $(patsubst src/%.c, obj/%.o, $(SRCS))
LIB_SRCS = $(addprefix lib/, spdebug.c)
LIB_OBJS = $(patsubst lib/%.c, obj/%.o, $(LIB_SRCS))

.PHONY: all clean

all: $(TARGETS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

obj/%.o: src/%.c | $(OBJ_DIR)
	$(CC) -c $(CFLAGS) $< -o $@

obj/%.o: lib/%.c | $(OBJ_DIR)
	$(CC) -c $(CFLAGS) $< -o $@

$(TARGETS): %: obj/%.o $(OBJS) $(LIB_OBJS) | $(BIN_DIR)
	$(CC) $^ -o $(BIN_DIR)/$@ $(LDFLAGS)

clean:
	rm -rf $(BIN_DIR) $(OBJ_DIR)
