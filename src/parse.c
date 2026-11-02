#include <assert.h>
#include <stddef.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>

#include "../include/cmd.h"
#include "../include/parse.h"
#include "../include/code.h"
#include "../lib/spdebug.h"

const char* parse_error_messages[] = {
	"Parsed successfully",
	"String is empty",
	"Expected space or end of line",
	"Unknown operation",
	"Invalid parameter",
	"Parameter out of 32-bit signed integer range",
	"Unexpected end of line",
	"Unexpected extra symbols found",
	"Invalid token",
	"Parameter is not a number",
	"Parameter is not an instruction",
	"Error in code or label container",
	"Invalid label",
	"Label not found",
	"Not a constant address",
	"Not an address from register",
	"Not a data line",
	"invalid syntax",
};

#define not_line_end(c) ((c) != '\0' && (c) != '#')

static inline void string_seek(const char** strp) {
	while (not_line_end(**strp) && isspace(**strp)) (*strp)++;
}

static Operation get_operation(const char** strp, ParseError* err) {
	assert(strp != NULL);
	assert(err != NULL);
	
	if (!not_line_end(**strp)) {
		*err = PARSE_ERR_EMPTY_STR;
		return OP_HALT;
	}

	const char* str = *strp;

	Operation opr;
	bool found = false;

	// Find first space after operation name (that's where it ends)
	const char* op_end = str;
	while (!isspace(*op_end) && not_line_end(*op_end)) op_end++;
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

		*err = PARSE_OK;
		return opr;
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
	while (!isspace(*reg_end) && not_line_end(*reg_end) && (*reg_end != ']')) reg_end++;
	size_t reg_length = reg_end - reg_begin;

	for (int reg = 0; reg < REGISTERS_COUNT; reg++) {
		if (strncmp(reg_begin, register_names[reg], reg_length) == 0) {
			*strp += reg_length;
			return reg;
		}
	}

	return -1;
}

static int32_t get_const(const char** strp, ParseError* err) {
	assert(strp != NULL);
	assert(err != NULL);

	char* end;

	long param = strtol(*strp, &end, 10);

	if (*strp == end) {
		*err = PARSE_ERR_NOT_NUMERIC;
		return 0;
	}

	const char* backup = *strp;
	*strp = end;

	if (isspace(*end) || *end == '\0' || *end == ']' || *end == '}') {
		if (param < INT32_MIN || param > INT32_MAX) {
			*err = PARSE_ERR_INVALID_PARAM;
			return 0;
		} else {
			*err = PARSE_OK;
			return param;
		}
	} else {
		*strp = backup;
		*err = PARSE_ERR_NOT_NUMERIC;
		return 0;
	}
}

static int32_t get_const_addr(const char** strp, ParseError* err) {
	assert(strp != NULL);
	assert(err != NULL);
	const char* backup_str = *strp;

	if (**strp != '[') {
		*err = PARSE_ERR_NOT_CONST_ADDR;
		return 0;
	}
	*strp += 1;

	int32_t addr = get_const(strp, err);
	if (*err == PARSE_ERR_NOT_NUMERIC) {
		*err = PARSE_ERR_NOT_CONST_ADDR;
		*strp = backup_str;
		return 0;
	}
	if (*err) return 0;

	if (**strp != ']') {
		*err = PARSE_ERR_NOT_CONST_ADDR;
		*strp = backup_str;
		return 0;
	}
	*strp += 1;

	*err = PARSE_OK;
	return addr;
}

static int get_register_addr(const char** strp, ParseError* err) {
	assert(strp != NULL);
	assert(err != NULL);
	const char* backup_str = *strp;

	if (**strp != '[') {
		*err = PARSE_ERR_NOT_REGISTER_ADDR;
		return 0;
	}
	*strp += 1;

	int reg = get_register(strp);
	if (reg < 0) {
		*err = PARSE_ERR_NOT_REGISTER_ADDR;
		*strp = backup_str;
		return 0;
	}

	if (**strp != ']') {
		*err = PARSE_ERR_NOT_REGISTER_ADDR;
		*strp = backup_str;
		return 0;
	}
	*strp += 1;

	*err = PARSE_OK;
	return reg;
}

ParseError get_label_definition(const char** strp, const char** label_begin, size_t* label_size) {
	assert(strp != NULL);
	assert(label_begin != NULL);
	assert(label_size != NULL);
	assert(*strp != NULL);

	string_seek(strp);

	const char* label_end = *strp;
	while (not_line_end(*label_end) && !isspace(*label_end) && (*label_end != ':')) label_end++;

	if (isspace(*label_end)) {
		// Label cannot contain spaces
		return PARSE_ERR_INVALID_LABEL;
	}

	if (*label_end != ':') {
		// Not a label
		return PARSE_ERR_INVALID_LABEL;
	}

	*label_size = label_end - *strp;
	*label_begin = *strp;

	// $debug("found label %.*s, size %zu", *label_size, *label_begin, *label_size);

	*strp += (*label_size + 1);
	string_seek(strp);
	if (not_line_end(**strp)) {
		// Extra symbols after label definition
		return PARSE_ERR_EXTRA_SYMBOLS;
	}

	return PARSE_OK;
}

static ParseError get_label(const char** strp, LabelContainer* lc, bool labels_resolved, int32_t* addr) {
	const char* label_end = *strp;
	while (not_line_end(*label_end) && !isspace(*label_end)) label_end++;

	size_t label_size = label_end - *strp;

	// $debug("[get_label] Checking label %.*s", label_size, *strp);

	if (!labels_resolved) {
		*strp += label_size;
		*addr = 0;
		return 0;
	}

	LabelContainerError err = label_container_get(lc, *strp, label_size, addr);
	if (err == LABEL_ERR_NOT_FOUND) return PARSE_ERR_LABEL_NOT_FOUND;
	if (err) {
		$err("[get_label] Internal error in label container, code %d", err);
	}

	// $debug("label %.*s -> %d", label_size, *strp, *addr);
	*strp += label_size;

	return PARSE_OK;
}

ParseError resolve_label(char* line, LabelContainer* lc, size_t instr_ptr) {
	assert(line != NULL);
	assert(lc != NULL);

	ParseError err = PARSE_OK;
	char* label;
	size_t label_size;

	const char* line_copy = line;

	err = get_label_definition(&line_copy, (const char**)&label, &label_size);
	if (err == PARSE_ERR_INVALID_LABEL) return PARSE_OK; // Not a label definition
	if (err) return err;

	LabelContainerError lerr = label_container_add(lc, label, label_size, instr_ptr);
	if (lerr) {
		$err("[resolve_label] Error in label container, code %d", lerr);
		return PARSE_ERR_CONTAINER;
	}

	$debug("[resolve_label] Resolved label %.*s -> %zu", label_size, label, instr_ptr);

	// Remove label definition from program text
	line[0] = '\0';

	return PARSE_OK;
}

static ParseError get_token(const char** strp, LabelContainer* lc, bool labels_resolved, TokenType* type, int32_t* mark) {
	assert(strp != NULL);
	assert(lc != NULL);
	assert(type != NULL);
	assert(mark != NULL);

	ParseError err;

	string_seek(strp);
	if (**strp == '\0') return PARSE_ERR_UNEXPECTED_EOL;

	// Try register
	int reg = get_register(strp);
	if (reg >= 0) {
		*type = TOKEN_TYPE_REGISTER;
		*mark = reg;
		return PARSE_OK;
	}

	// Try operation
	Operation op = get_operation(strp, &err);
	if (err == PARSE_OK) {
		*type = TOKEN_TYPE_OPERATION;
		*mark = op;
		return PARSE_OK;
	} else if (err != PARSE_ERR_UNKNOWN_OP) {
		return err;
	}

	// Try const
	int32_t value = get_const(strp, &err);
	if (err == PARSE_OK) {
		*type = TOKEN_TYPE_CONST;
		*mark = value;
		return PARSE_OK;
	} else if (err != PARSE_ERR_NOT_NUMERIC) {
		return err;
	}

	// Try const addr
	int32_t addr = get_const_addr(strp, &err);
	if (err == PARSE_OK) {
		*type = TOKEN_TYPE_CONST_ADDR;
		*mark = addr;
		return PARSE_OK;
	} else if (err != PARSE_ERR_NOT_CONST_ADDR) {
		return err;
	}

	// Try register addr
	reg = get_register_addr(strp, &err);
	if (err == PARSE_OK) {
		*type = TOKEN_TYPE_REGISTER_ADDR;
		*mark = reg;
		return PARSE_OK;
	} else if (err != PARSE_ERR_NOT_REGISTER_ADDR) {
		return err;
	}

	// Try label
	addr = 0;
	err = get_label(strp, lc, labels_resolved, &addr);
	if (err == PARSE_OK) {
		*type = TOKEN_TYPE_CONST;
		*mark = addr;
		return PARSE_OK;
	} else if (err != PARSE_ERR_LABEL_NOT_FOUND) {
		return err;
	}

	return PARSE_ERR_INVALID_TOKEN;
}

static ParseError read_param(const char** strp, LabelContainer* lc, bool lines_resolved, Instruction* ins, unsigned int param_idx) {
	assert(strp != NULL);
	assert(lc != NULL);
	assert(ins != NULL);

	TokenType type;
	int32_t param = 0;

	ParseError err = get_token(strp, lc, lines_resolved, &type, &param);
	if (err) return err;

	switch (type) {
		case TOKEN_TYPE_REGISTER:
			if ((op_info[ins->op].param_flags[param_idx] & PARAM_REGISTER) == 0) {
				$err("[read_param] Instruction %s can't take a register as parameter #%u", op_info[ins->op].name, param_idx);
				return PARSE_ERR_INVALID_PARAM;
			}

			ins->param_types[param_idx] = PARAM_TYPE_REGISTER;
			ins->params[param_idx] = param;
			break;

		case TOKEN_TYPE_CONST:
			if ((op_info[ins->op].param_flags[param_idx] & PARAM_CONST) == 0) {
				$err("[read_param] Instruction %s can't take a numeric constant as parameter #%u", op_info[ins->op].name, param_idx);
				return PARSE_ERR_INVALID_PARAM;
			}

			ins->param_types[param_idx] = PARAM_TYPE_CONST;
			ins->params[param_idx] = param;
			break;

		case TOKEN_TYPE_CONST_ADDR:
			if ((op_info[ins->op].param_flags[param_idx] & PARAM_CONST_ADDR) == 0) {
				$err("[read_param] Instruction %s can't take a constant address in memory as parameter #%u", op_info[ins->op].name, param_idx);
				return PARSE_ERR_INVALID_PARAM;
			}

			ins->param_types[param_idx] = PARAM_TYPE_CONST_ADDR;
			ins->params[param_idx] = param;
			break;

		case TOKEN_TYPE_REGISTER_ADDR:
			if ((op_info[ins->op].param_flags[param_idx] & PARAM_REGISTER_ADDR) == 0) {
				$err("[read_param] Instruction %s can't take anaddress in memory from register as parameter #%u", op_info[ins->op].name, param_idx);
				return PARSE_ERR_INVALID_PARAM;
			}

			ins->param_types[param_idx] = PARAM_TYPE_REGISTER_ADDR;
			ins->params[param_idx] = param;
			break;

		default:
			$err("[read_param] Expected a register or numeric constant");
			return PARSE_ERR_INVALID_PARAM;
	}

	return PARSE_OK;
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

Instruction parse_instruction(const char** strp, LabelContainer* lc, bool labels_resolved, bool one_instr, ParseError* err) {
	assert(strp != NULL);
	assert(lc != NULL);
	assert(err != NULL);

	Instruction instr = DEFAULT_INSTRUCTION;

	int32_t _op;
	TokenType type;
	*err = get_token(strp, lc, labels_resolved, &type, &_op);
	if (*err == PARSE_ERR_UNEXPECTED_EOL) {
		*err = PARSE_ERR_NOT_AN_INSTRUCTION;
		return instr;
	}

	if (*err) return instr;

	if (type != TOKEN_TYPE_OPERATION) {
		*err = PARSE_ERR_NOT_AN_INSTRUCTION;
		return instr;
	}

	Operation op = _op;

	if (*err) return DEFAULT_INSTRUCTION;
	instr.op = op;
	assert(op >= 0 && op < OPERATIONS_COUNT);

	for (unsigned int param = 0; param < op_info[op].param_cnt; param++) {
		*err = read_param(strp, lc, labels_resolved, &instr, param);
		if (*err) return DEFAULT_INSTRUCTION;
	}

	string_seek(strp);

	if (one_instr) {
		if (not_line_end(**strp) && !isspace(**strp)) {
			*err = PARSE_ERR_EXTRA_SYMBOLS;
			return DEFAULT_INSTRUCTION;
		}
	}

	*err = PARSE_OK;
	return instr;
}

static ParseError parse_data_label(const char** strp, LabelContainer* lc, bool labels_resolved, size_t* instr_ptr) {
	string_seek(strp);

	const char* label_end_pos = *strp;
	while (not_line_end(*label_end_pos) && (*label_end_pos != '=')) label_end_pos += 1;
	size_t label_size = label_end_pos - *strp;

	if (*label_end_pos != '=') {
		return PARSE_ERR_NOT_A_DATA_LINE;
	}

	if (!labels_resolved) {
		assert(instr_ptr != NULL);
		int label_err = label_container_add(lc, (char*)*strp, label_size, *instr_ptr);
		if (label_err) {
			$err("[parse_data_label] Error adding label to container, code %d", label_err);
			return PARSE_ERR_CONTAINER;
		}
		$debug("[parse_data_label] Resolved data label %.*s -> %zu", label_size, *strp, *instr_ptr);
	}

	*strp = label_end_pos + 1;
	string_seek(strp);
	if (!not_line_end(**strp)) {
		$err("[parse_data_label] Unexpected end of line data");
		return PARSE_ERR_UNEXPECTED_EOL;
	}

	return PARSE_OK;
}

static ParseError parse_data_array(const char** strp, CodeContainer* cc, bool labels_resolved, size_t arr_size) {
	ParseError err = PARSE_OK;

	if (**strp != '{') {
		$err("Expected { for array initialization");
		return PARSE_ERR_INVALID_SYNTAX;
	}

	*strp += 1;

	string_seek(strp);

	size_t elements_read = 0;

	while (**strp != '}') {
		if (elements_read >= arr_size) {
			$err("[compile_data] Found more array elements than expected");
			return PARSE_ERR_INVALID_SYNTAX;
		}

		int32_t value = get_const(strp, &err);
		if (err == PARSE_ERR_NOT_NUMERIC) {
			$err("[compile_data] Expected a number");
			return PARSE_ERR_INVALID_PARAM;
		} else if (err) {
			$err("[compile_data] Error while parsing array element");
			return err;
		}

		if (labels_resolved) {
			int code_err = code_push_data(cc, (uint8_t*)&value, sizeof(int32_t));
			if (code_err) {
				$err("[compile_data] Error while writing array element, code %d", code_err);
				return PARSE_ERR_CONTAINER;
			}
		}

		elements_read += 1;

		string_seek(strp);
	}

	int32_t zero = 0;

	if (labels_resolved) {
		for (size_t elem = elements_read; elem < arr_size; elem++) {
			int code_err = code_push_data(cc, (uint8_t*)&zero, sizeof(int32_t));
			if (code_err) {
				$err("[compile_data] Error while writing array element, code %d", code_err);
				return PARSE_ERR_CONTAINER;
			}
		}
	}

	if (**strp != '}') {
		$err("Expected } to close array");
		return PARSE_ERR_INVALID_SYNTAX;
	}

	*strp += 1;

	return PARSE_OK;
}

ParseError compile_data(const char** strp, CodeContainer* cc, LabelContainer* lc, bool labels_resolved, size_t* instr_ptr) {
	assert(strp != NULL);
	assert(*strp != NULL);
	assert(cc != NULL);

	ParseError err = PARSE_OK;

	err = parse_data_label(strp, lc, labels_resolved, instr_ptr);
	if (err) return err;

	const char* dtype_end_pos = *strp;
	while (not_line_end(*dtype_end_pos) && (*dtype_end_pos != '[') && !isspace(*dtype_end_pos)) dtype_end_pos++;
	size_t dtype_length = dtype_end_pos - *strp;

	// only one data type ("int") is supported at the moment
	if (strncmp(*strp, "int", dtype_length) != 0) {
		$err("[compile_data] Unknown data type: %.*s", *strp, dtype_length);
		return PARSE_ERR_INVALID_TOKEN;
	}
	*strp += dtype_length;

	if (!not_line_end(**strp)) {
		$err("[compile_data] Unexpected end of line after data type. Expected space or [size].");
		return PARSE_ERR_UNEXPECTED_EOL;
	}

	size_t arr_size = 1;
	bool is_array = false;

	if (**strp == '[') {
		*strp += 1;

		int32_t _arr_size = get_const(strp, &err);
		if (err == PARSE_ERR_NOT_NUMERIC) {
			$err("[compile_data] Expected numeric size");
			return PARSE_ERR_INVALID_PARAM;
		} else if (err) {
			$err("[compile_data] Error while parsing number");
			return err;
		}

		if (_arr_size <= 0) {
			$err("[compile_data] Invalid size: %" PRId32, _arr_size);
			return PARSE_ERR_INVALID_PARAM;
		}

		if (**strp != ']') {
			$err("[compile_data] [ was never closed");
			return PARSE_ERR_INVALID_SYNTAX;
		}

		*strp += 1;

		arr_size = _arr_size;
		is_array = true;
	}

	string_seek(strp);

	if (is_array) {
		err = parse_data_array(strp, cc, labels_resolved, arr_size);
		if (err) return err;
	} else {
		int32_t value = get_const(strp, &err);
		if (err == PARSE_ERR_NOT_NUMERIC) {
			$err("[compile_data] Expected a number");
			return PARSE_ERR_INVALID_PARAM;
		} else if (err) {
			$err("[compile_data] Error while parsing data value");
			return err;
		}

		if (labels_resolved) {
			int code_err = code_push_data(cc, (uint8_t*)&value, sizeof(int32_t));
			if (code_err) {
				$err("[compile_data] Error while writing data value, code %d", code_err);
				return PARSE_ERR_CONTAINER;
			}
		}
	}

	string_seek(strp);

	if (not_line_end(**strp)) {
		$err("[compile_data] Unexpected extra symbols found at the end of line");
		return PARSE_ERR_EXTRA_SYMBOLS;
	}

	if (instr_ptr) *instr_ptr += arr_size * sizeof(int32_t);

	return PARSE_OK;
}

ParseError compile_line(const char** linep, size_t line_number, CodeContainer* cc, LabelContainer* lc, bool labels_resolved) {
	ParseError err;

	err = compile_data(linep, cc, lc, true, NULL);
	if (err && err != PARSE_ERR_NOT_A_DATA_LINE) {
		$err("[compile_line] Error while parsing data at line #%zu: %s", line_number, parse_error_messages[err]);
		return err;
	}

	if (err) {
		Instruction ins = parse_instruction(linep, lc, labels_resolved, true, &err);
		if (err == PARSE_ERR_NOT_AN_INSTRUCTION) {
			string_seek(linep);
			if (not_line_end(**linep)) {
				$err("[compile_line] Unrecognised token found on line #%zu", line_number);
				return PARSE_ERR_INVALID_TOKEN;
			}

			// else - empty string
			return PARSE_OK;
		} else if (err) {
			$err("[compile_line] Error parsing instruction at line #%zu", line_number);
			return err;
		}

		int status = code_push_instr(cc, ins);
		if (status != 0) {
			$err("[compile_line] Error adding instruction to code container. Error code: %d", status);
			return PARSE_ERR_CONTAINER;
		}

		return PARSE_OK;
	}

	return PARSE_OK;
}
