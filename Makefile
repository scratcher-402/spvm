CC = gcc
CFLAGS = -O2
LDFLAGS = 
TARGETS = vm_interpret
SRCS = $(addprefix src/, cmd.c parse.c exec.c)
LIB_SRCS = $(addprefix lib/, spdebug.c)
BIN_DIR = bin/

.PHONY: all clean

all: $(TARGETS)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(TARGETS): %: src/%.c | $(BIN_DIR)
	$(CC) $(CFLAGS) $(SRCS) $(LIB_SRCS) $< -o $(BIN_DIR)/$@ $(LDFLAGS)

clean:
	rm -rf $(BIN_DIR)
