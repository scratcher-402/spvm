#pragma once

#include "cmd.h"

extern const char* op_names[];
extern const unsigned int op_param_cnts[];

typedef enum {
	PARSE_OK = 0,
	PARSE_ERR_EMPTY_STR,
	PARSE_ERR_EXPECTED_SPACE,
	PARSE_ERR_UNKNOWN_OP,
	PARSE_ERR_INVALID_PARAM,
	PARSE_ERR_PARAM_OUT_OF_RANGE,
	PARSE_ERR_UNEXPECTED_EOL,
	PARSE_ERR_EXTRA_SYMBOLS
} ParseError;

Instruction parse_instruction(const char** strp, ParseError* err);
