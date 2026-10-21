#pragma once

#include <stdint.h>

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

	// Memory manipulation
	OP_MOV,
	OP_MOVS,
	OP_MOVC,

	// Input and output
	OP_INP,
	OP_OUT,

	// Stop execution
	OP_HALT
} Operation;

#define OPERATIONS_COUNT 16

typedef enum {
	PARAM_TYPE_NONE = 0,
	PARAM_TYPE_CONST,
	PARAM_TYPE_REGISTER,
	PARAM_TYPE_MEMORY,
} ParamType;

typedef struct {
	Operation op;
	ParamType param_types[4];
	int32_t params[4];
} Instruction;

typedef struct {
	const char* name;
	unsigned int param_cnt;
	unsigned char param_flags[4];
} OperationInfo;

// Parameter flags
#define PARAM_CONST 1
#define PARAM_REGISTER 2
#define PARAM_MEMORY 4

extern const OperationInfo op_info[OPERATIONS_COUNT];

extern const Instruction DEFAULT_INSTRUCTION;

// Registers
#define REGISTERS_COUNT 12

typedef enum {
	REG_RG1 = 0,
	REG_RG2,
	REG_RG3,
	REG_RG4,
	REG_RG5,
	REG_RF1,
	REG_RF2,
	REG_RF3,
	REG_RF4,
	REG_RF5,
	REG_RFR,
	REG_RZV,
} Register;

extern const char* register_names[REGISTERS_COUNT];
