#pragma once

#include <stdint.h>
#include <stdbool.h>

// Set up stack library
#define Stack_element_t int32_t
#define SP_STACK_ALWAYS_VALIDATE
#define STACK_ELEMENT_DEFAULT_VALUE 0
#include "cmd.h"
#include "video.h"
#include "../lib/stack.h"

typedef struct {
	uint8_t* memory;
	size_t memory_size;
	size_t instr_ptr;
	Instruction curr_instr;
	int32_t registers[REGISTERS_COUNT];
	Stack* stk;
	Stack* ret_stk;
	VideoOutput* video;
	bool is_running;
} VirtualMachine;

typedef struct {
	size_t memory_size;
	uint32_t x_res;
	uint32_t y_res;
} VMConfig;

typedef enum {
	RUNTIME_OK = 0,
	RUNTIME_ERR_STACK_OVERFLOW,
	RUNTIME_ERR_STACK_EMPTY,
	RUNTIME_ERR_ZERO_DIV,
	RUNTIME_ERR_UNKNOWN_OPCODE,
	RUNTIME_ERR_MEMORY_ACCESS,
	RUNTIME_ERR_INVALID_REGISTER,
	RUNTIME_ERR_INVALID_PARAM_TYPE,
	RUNTIME_ERR_SYSTEM,
	RUNTIME_ERR_REGISTER_ACCESS,
	RUNTIME_ERR_VIDEO,
	RUNTIME_ERROR_INVALID_INSTRUCTION,
} RuntimeError;

extern const char* runtime_error_messages[];

typedef RuntimeError (*OperationFunc_t)(VirtualMachine* vm);

int vm_new(VirtualMachine** vmptr, const VMConfig* config);

int vm_load_code(VirtualMachine* vm, uint8_t* code, size_t code_size);

RuntimeError vm_run(VirtualMachine* vm);

void vm_halt(VirtualMachine* vm);

void vm_free(VirtualMachine** vmptr);

#define MIN_STACK_SIZE 256
#define MAX_STACK_SIZE 1024 * 256

#define DEFAULT_MEMORY_SIZE 16 * 1024 * 1024

#define PROTECTED_MEMBLOCK_SIZE 64

#define VIDEO_MEMORY_OFFSET 2 * 1000 * 1000 * 1000
