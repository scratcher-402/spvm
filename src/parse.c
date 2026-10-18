#include <assert.h>
#include <stddef.h>
#include <ctype.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>

// for debug
#include <stdio.h>

#include "../include/cmd.h"
#include "../include/parse.h"

// TODO: add logging

const char* op_names[] = {
	"push",
	"pop",

	"add",
	"sub",
	"mul",
	"div",

	"and",
	"or",
	"rev",
	"xor",

	"out",

	"halt"
};

const unsigned int op_param_cnts[] = {
	1, // push
	0, // pop

	0, // add
	0, // sub
	0, // mul
	0, // div

	0, // and
	0, // or
	0, // rev
	0, // xor

	0, // out

	0 // halt
};

static inline void string_seek(const char** strp) {
	while (**strp != '\0' && isspace(**strp)) (*strp)++;
}

static Operation read_operation(const char** strp, ParseError* err) {
	assert(strp != NULL);
	assert(err != NULL);

	string_seek(strp);
	
	if (**strp == '\0') {
		*err = PARSE_ERR_EMPTY_STR;
		return OP_HALT;
	}

	const char* str = *strp;

	Operation opr;
	bool found = false;
	for (unsigned int op = 0; op < OPERATIONS_COUNT; op++) {
		if (strncmp(str, op_names[op], strlen(op_names[op])) == 0) {
			found = true;
			opr = (Operation)op;
		}
	}

	if (found) {
		*strp += strlen(op_names[opr]);

		if (**strp == '\0' || isspace(**strp)) {
			*strp += 1;

			*err = PARSE_OK;
			return opr;
		} else {
			*err = PARSE_ERR_EXPECTED_SPACE;
			return OP_HALT;
		}
	} else {
		*err = PARSE_ERR_UNKNOWN_OP;
		return OP_HALT;
	}
}

static int read_param(const char** strp, ParseError* err) {
	assert(strp != NULL);
	assert(err != NULL);

	string_seek(strp);
		
	if (**strp == '\0') {
		*err = PARSE_ERR_UNEXPECTED_EOL;
		return 0;
	}
	
	char* end;

	long param = strtol(*strp, &end, 10);

	if (*strp == end) {
		*err = PARSE_ERR_INVALID_PARAM;
		return 0;
	}

	*strp = end;
	if (*end == '\n' || isspace(*end)) {
		*strp += 1;

		if (param < INT_MIN || param > INT_MAX) {
			*err = PARSE_ERR_INVALID_PARAM;
			return 0;
		} else {
			*err = PARSE_OK;
			return param;
		}
	} else {
		*err = PARSE_ERR_EXPECTED_SPACE;
		return param;
	}
}

Instruction parse_instruction(const char** strp, bool one_instr, ParseError* err) {
	assert(strp != NULL);
	assert(err != NULL);

	Instruction instr = {OP_HALT, {0}};

	Operation op = read_operation(strp, err);
	if (*err) return (Instruction){OP_HALT, {0}};
	instr.op = op;

	for (unsigned int param = 0; param < op_param_cnts[op]; param++) {
		int param_value = read_param(strp, err);
		if (*err) return (Instruction){OP_HALT, {0}};
		instr.params[param] = param_value;
	}

	string_seek(strp);

	if (one_instr) {
		if (**strp != '\0' && !isspace(**strp)) {
			*err = PARSE_ERR_EXTRA_SYMBOLS;
			return (Instruction){OP_HALT, {0}};
		}
	}

	*err = PARSE_OK;
	return instr;
}
