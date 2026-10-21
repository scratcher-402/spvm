#pragma once

#include <stdint.h>
#include <stdbool.h>

// Set up stack library
#define Stack_element_t int
#define SP_STACK_ALWAYS_VALIDATE
#define STACK_ELEMENT_DEFAULT_VALUE 0
#include "cmd.h"
#include "../lib/stack.h"

typedef struct {
	uint8_t* code;
	size_t code_size;
	size_t instr_ptr;
	Instruction curr_instr;
	Stack* stk;
	bool is_running;
} VirtualMachine;

typedef enum {
	RUNTIME_OK = 0,
	RUNTIME_ERR_STACK_OVERFLOW,
	RUNTIME_ERR_STACK_EMPTY,
	RUNTIME_ERR_ZERO_DIV,
	RUNTIME_ERR_UNKNOWN_OPCODE,
	RUNTIME_ERR_MEMORY_ACCESS,
} RuntimeError;

extern const char* runtime_error_messages[];

typedef RuntimeError (*OperationFunc_t)(VirtualMachine* vm);

void vm_new(VirtualMachine** vmptr);

void vm_load_code(VirtualMachine* vm, uint8_t* code, size_t code_size);

RuntimeError vm_run(VirtualMachine* vm);

void vm_halt(VirtualMachine* vm);

void vm_free(VirtualMachine** vmptr);
