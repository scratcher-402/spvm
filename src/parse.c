#include <assert.h>
#include <stddef.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>

#include "../include/cmd.h"
#include "../include/parse.h"
#include "../lib/spdebug.h"

const char* parse_error_messages[] = {
	"Parsed successfully",
	"String is empty",
	"Expected space or end of line",
	"Unknown operation",
	"Invalid parameter",
	"Parameter out of 32-bit signed integer range",
	"Unexpected end of line",
	"Unexpected extra symbols found"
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

	// Find first space after operation name (that's where it ends)
	const char* op_end = str;
	while (!isspace(*op_end) && *op_end != '\0') op_end++;
	size_t op_length = op_end - str;

	// Find matching instruction
	for (unsigned int op = 0; op < OPERATIONS_COUNT; op++) {
		if (strlen(op_info[op].name) == op_length && strncmp(str, op_info[op].name, op_length) == 0) {
			found = true;
			opr = (Operation)op;
		}
	}

	if (found) {
		*strp += op_length;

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

static int get_register(const char** strp) {
	assert(strp != NULL);

	const char* reg_begin = *strp;
	assert(reg_begin != NULL);

	const char* reg_end = *strp;
	while (!isspace(*reg_end) && *reg_end != '\0') reg_end++;
	size_t reg_length = reg_end - reg_begin;

	for (int reg = 0; reg < REGISTERS_COUNT; reg++) {
		if (strncmp(reg_begin, register_names[reg], reg_length) == 0) {
			*strp += reg_length;
			return reg;
		}
	}

	return -1;
}

// TODO: add register suppport
static ParseError read_param(const char** strp, Instruction* ins, unsigned int param_idx) {
	assert(strp != NULL);
	assert(ins != NULL);

	string_seek(strp);
		
	if (**strp == '\0') return PARSE_ERR_UNEXPECTED_EOL;

	// Try to get a register
	int reg = get_register(strp);

	if (reg >= 0) {
		if ((op_info[ins->op].param_flags[param_idx] & PARAM_REGISTER) == 0) {
			$err("[read_param] Operation %s does not support header as param #%u", op_info[ins->op].name, param_idx);
			return PARSE_ERR_INVALID_PARAM;
		}

		ins->param_types[param_idx] = PARAM_TYPE_REGISTER;
		ins->params[param_idx] = reg;
		return PARSE_OK;
	}
	
	// Parameter is not a register, then it's a constant

	char* end;

	long param = strtol(*strp, &end, 10);

	if (*strp == end) return PARSE_ERR_INVALID_PARAM;

	*strp = end;
	if (isspace(*end)) {
		*strp += 1;

		if (param < INT32_MIN || param > INT32_MAX) {
			return PARSE_ERR_INVALID_PARAM;
		} else {
			ins->param_types[param_idx] = PARAM_TYPE_CONST;
			ins->params[param_idx] = param;
			return PARSE_OK;
		}
	} else {
		return PARSE_ERR_EXPECTED_SPACE;
	}
}

void print_parsed_line(unsigned int line, Instruction ins) {
	$raw;
	$debug("Parsed line %4d: " COLOR_INFO "%s" COLOR_RESET, line, op_info[ins.op].name);

	for (unsigned int param = 0; param < op_info[ins.op].param_cnt; param++) {
		$debug(COLOR_ERROR " %d" COLOR_RESET, ins.params[param]);
	}

	$endraw;
}

void print_parse_error(ParseError err, const char* str_begin, const char* str_pos) {
	assert(str_begin <= str_pos);

	const char* end_pos = str_pos;
	while (*end_pos != '\n' && *end_pos != '\0') end_pos++;
	
	$raw;
	$err("Parsing error: " COLOR_WARNING "%s" COLOR_RESET "\n", parse_error_messages[err]);
	$err("%.*s", str_pos - str_begin, str_begin);
	$err(COLOR_ERROR "%.*s" COLOR_RESET "\n", end_pos - str_pos, str_pos);
	$err("%.*s^", str_pos - str_begin, "-----------------------------------------------");
	$endraw;
}

Instruction parse_instruction(const char** strp, bool one_instr, ParseError* err) {
	assert(strp != NULL);
	assert(err != NULL);

	Instruction instr = DEFAULT_INSTRUCTION;

	Operation op = read_operation(strp, err);
	if (*err) return DEFAULT_INSTRUCTION;
	instr.op = op;
	assert(op >= 0 && op < OPERATIONS_COUNT);

	for (unsigned int param = 0; param < op_info[op].param_cnt; param++) {
		*err = read_param(strp, &instr, param);
		if (*err) return DEFAULT_INSTRUCTION;
	}

	string_seek(strp);

	if (one_instr) {
		if (**strp != '\0' && !isspace(**strp)) {
			*err = PARSE_ERR_EXTRA_SYMBOLS;
			return DEFAULT_INSTRUCTION;
		}
	}

	*err = PARSE_OK;
	return instr;
}
