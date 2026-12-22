#pragma once

#include <stdint.h>

typedef enum {
	// Stack operations
	OP_PUSH = 0,
	OP_POP = 1,

	// Arithmetic operations
	OP_ADD = 2,
	OP_SUB = 3,
	OP_MUL = 4,
	OP_DIV = 5,
	OP_CMP = 6,

	// Bitwise operations
	OP_AND = 7,
	OP_OR = 8,
	OP_REV = 9,
	OP_XOR = 10,
	OP_SHL = 11,
	OP_SHR = 12,

	// Memory manipulation
	OP_MOV = 13,
	OP_MOVS = 14,
	OP_MOVC = 15,

	// Jumps
	OP_JMP = 16,
	OP_JE = 17,
	OP_JNE = 18,
	OP_JG = 19,
	OP_JL = 20,
	OP_JGE = 21,
	OP_JLE = 22,

	// Input and output
	OP_INP = 23,
	OP_OUT = 24,

	// Functions
	OP_CALL = 25,
	OP_RET = 26,

	// Timer
	OP_CLOCK = 27,

	// Video output
	OP_STGGETRES = 28,
	OP_STGGETFMT = 29,
	OP_STGSETFMT = 30,
	OP_STGUPD = 31,

	// Stop execution
	OP_HALT = 32
} Operation;

#define OPERATIONS_COUNT 33

typedef enum {
	PARAM_TYPE_NONE = 0,
	PARAM_TYPE_CONST = 1,
	PARAM_TYPE_REGISTER = 2,
	PARAM_TYPE_CONST_ADDR = 3,
	PARAM_TYPE_REGISTER_ADDR = 4,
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
	REG_RG2 = 1,
	REG_RG3 = 2,
	REG_RG4 = 3,
	REG_RG5 = 4,
	REG_RF1 = 5,
	REG_RF2 = 6,
	REG_RF3 = 7,
	REG_RF4 = 8,
	REG_RF5 = 9,
	REG_RFR = 10,
	REG_RZV = 11,
	REG_RJMP = 12,
	REG_RSS = 13,
} Register;

extern const char* register_names[REGISTERS_COUNT];
