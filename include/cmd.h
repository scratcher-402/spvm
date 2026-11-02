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
	OP_CMP,

	// Bitwise operations
	OP_AND,
	OP_OR,
	OP_REV,
	OP_XOR,
	OP_SHL,
	OP_SHR,

	// Memory manipulation
	OP_MOV,
	OP_MOVS,
	OP_MOVC,

	// Jumps
	OP_JMP,
	OP_JE,
	OP_JNE,
	OP_JG,
	OP_JL,
	OP_JGE,
	OP_JLE,

	// Input and output
	OP_INP,
	OP_OUT,

	// Functions
	OP_CALL,
	OP_RET,

	// Timer
	OP_CLOCK,

	// Video output
	OP_STGGETRES,
	OP_STGGETFMT,
	OP_STGSETFMT,
	OP_STGUPD,

	// Stop execution
	OP_HALT
} Operation;

#define OPERATIONS_COUNT 33

typedef enum {
	PARAM_TYPE_NONE = 0,
	PARAM_TYPE_CONST,
	PARAM_TYPE_REGISTER,
	PARAM_TYPE_CONST_ADDR,
	PARAM_TYPE_REGISTER_ADDR,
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
#define PARAM_CONST_ADDR 4
#define PARAM_REGISTER_ADDR 8

extern const OperationInfo op_info[OPERATIONS_COUNT];

extern const Instruction DEFAULT_INSTRUCTION;

// Registers
#define REGISTERS_COUNT 14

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
	REG_RJMP,
	REG_RSS,
} Register;

extern const char* register_names[REGISTERS_COUNT];
