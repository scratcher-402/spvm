#pragma once

#include <stdbool.h>
#include "cmd.h"
#include "code.h"
#include "labels.h"

typedef enum {
	TOKEN_TYPE_REGISTER,
	TOKEN_TYPE_MARK,
	TOKEN_TYPE_CONST,
	TOKEN_TYPE_OPERATION,
	TOKEN_TYPE_CONST_ADDR,
	TOKEN_TYPE_REGISTER_ADDR,
} TokenType;

typedef enum {
	PARSE_OK = 0,
	PARSE_ERR_EMPTY_STR,
	PARSE_ERR_EXPECTED_SPACE,
	PARSE_ERR_UNKNOWN_OP,
	PARSE_ERR_INVALID_PARAM,
	PARSE_ERR_PARAM_OUT_OF_RANGE,
	PARSE_ERR_UNEXPECTED_EOL,
	PARSE_ERR_EXTRA_SYMBOLS,
	PARSE_ERR_INVALID_TOKEN,
	PARSE_ERR_NOT_NUMERIC,
	PARSE_ERR_NOT_AN_INSTRUCTION,
	PARSE_ERR_CONTAINER,
	PARSE_ERR_INVALID_LABEL,
	PARSE_ERR_LABEL_NOT_FOUND,
	PARSE_ERR_NOT_CONST_ADDR,
	PARSE_ERR_NOT_REGISTER_ADDR,
	PARSE_ERR_NOT_A_DATA_LINE,
	PARSE_ERR_INVALID_SYNTAX,
} ParseError;

typedef enum {
	DATA_TYPE_INT = 0,
} DataType;

Instruction parse_instruction(const char** strp, LabelContainer* lc, bool labels_resolved, bool one_instr, ParseError* err);
void print_parsed_line(unsigned int line, Instruction ins);
void print_parse_error(ParseError err, const char* str_begin, const char* str_pos);
ParseError compile_data(const char** strp, CodeContainer* cc, LabelContainer* lc, bool do_write, size_t* instr_ptr);
ParseError resolve_label(char* line, LabelContainer* lc, size_t instr_ptr);
ParseError compile_line(const char** linep, size_t line_number, CodeContainer* cc, LabelContainer* lc, bool labels_resolved);
