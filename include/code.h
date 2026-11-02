#pragma once

#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include "../include/cmd.h"

typedef struct {
	uint8_t* code;
	size_t size;
	size_t capacity;
} CodeContainer;

typedef enum {
	FETCH_OK,
	FETCH_ERR_OPCODE,
	FETCH_ERR_END_OF_CODE,
	FETCH_ERR_INVALID_REGISTER,
	FETCH_ERR_INVALID_PARAM_TYPE,
} FetchError;

CodeContainer code_container_new();
int code_push_instr(CodeContainer* cc, Instruction ins);
void code_container_free(CodeContainer cc);
size_t get_instr_size(Instruction ins);
Instruction code_fetch_instr(uint8_t* code, size_t code_size, size_t* instr_ptr, FetchError* err);
int code_push_data(CodeContainer* cc, uint8_t* data, size_t data_length);
int code_read_from_file(CodeContainer* cc, FILE* file);

#define MIN_CONTAINER_CAPACITY 32
