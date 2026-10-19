#pragma once

#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include "../include/cmd.h"

typedef struct {
	uint8_t* code;
	size_t size;
	size_t capacity;
} CodeContainer;

CodeContainer code_container_new(size_t capacity);
int code_push_instr(CodeContainer* cc, Instruction ins);
void code_container_free(CodeContainer cc);
Instruction code_fetch_instr(uint8_t* code, size_t code_size, size_t* instr_ptr);
