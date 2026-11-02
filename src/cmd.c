#include "../include/cmd.h"

const OperationInfo op_info[OPERATIONS_COUNT] = {
	{"push",  1, {PARAM_CONST | PARAM_REGISTER}},
	{"pop",   1, {PARAM_REGISTER}},

	{"add",   2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"sub",   2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"mul",   2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"div",   2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"cmp",   2, {PARAM_REGISTER | PARAM_CONST, PARAM_REGISTER | PARAM_CONST}},

	{"and",   2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"or",    2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"rev",   1, {PARAM_REGISTER}},
	{"xor",   2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"shl",   2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"shr",   2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},

	{"mov",   2, {PARAM_REGISTER | PARAM_CONST_ADDR | PARAM_REGISTER_ADDR, PARAM_REGISTER | PARAM_CONST | PARAM_CONST_ADDR | PARAM_REGISTER_ADDR}},
	{"movs",  2, {PARAM_REGISTER | PARAM_CONST_ADDR | PARAM_REGISTER_ADDR, PARAM_REGISTER | PARAM_CONST | PARAM_CONST_ADDR | PARAM_REGISTER_ADDR}},
	{"movc",  2, {PARAM_REGISTER | PARAM_CONST_ADDR | PARAM_REGISTER_ADDR, PARAM_REGISTER | PARAM_CONST | PARAM_CONST_ADDR | PARAM_REGISTER_ADDR}},

	{"jmp",   1, {PARAM_CONST | PARAM_REGISTER}},
	{"je",    1, {PARAM_CONST | PARAM_REGISTER}},
	{"jne",   1, {PARAM_CONST | PARAM_REGISTER}},
	{"jg",    1, {PARAM_CONST | PARAM_REGISTER}},
	{"jl",    1, {PARAM_CONST | PARAM_REGISTER}},
	{"jge",   1, {PARAM_CONST | PARAM_REGISTER}},
	{"jle",   1, {PARAM_CONST | PARAM_REGISTER}},

	{"inp",   1, {PARAM_REGISTER}},
	{"out",   1, {PARAM_REGISTER | PARAM_CONST}},

	{"call",  1, {PARAM_REGISTER | PARAM_CONST}},
	{"ret",   0, {}},

	{"clock", 1, {PARAM_REGISTER}},

	{"stagegetres",   2, {PARAM_REGISTER, PARAM_REGISTER}},
	{"stagegetfmt",   1, {PARAM_REGISTER}},
	{"stagesetfmt",   1, {PARAM_REGISTER | PARAM_CONST}},
	{"stageupd",      0, {}},

	{"halt",  0, {}},
};

const Instruction DEFAULT_INSTRUCTION = {.op = OP_HALT,
										 .params = {0},
										 .param_types = {0},
};

const char* register_names[REGISTERS_COUNT] = {
	"rg1",
	"rg2",
	"rg3",
	"rg4",
	"rg5",
	"rf1",
	"rf2",
	"rf3",
	"rf4",
	"rf5",
	"rfr",
	"rzv",
	"rjmp",
	"rss",
};
