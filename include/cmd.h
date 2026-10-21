#pragma once

typedef enum {
	// Stack operations
	OP_PUSH = 0,
	OP_POP,

	// Arithmetic operations
	OP_ADD,
	OP_SUB,
	OP_MUL,
	OP_DIV,

	// Bitwise operations
	OP_AND,
	OP_OR,
	OP_REV,
	OP_XOR,

	// Input and output
	OP_OUT,

	// Stop execution
	OP_HALT
} Operation;

#define OPERATIONS_COUNT 12

typedef struct {
	Operation op;
	int params[4];
} Instruction;

extern const char* op_names[];
extern const unsigned int op_param_cnts[];

extern const Instruction DEFAULT_INSTRUCTION;
