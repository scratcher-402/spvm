#include "../include/cmd.h"

const OperationInfo op_info[OPERATIONS_COUNT] = {
	{"push", 1, {PARAM_CONST | PARAM_REGISTER}},
	{"pop",  1, {PARAM_REGISTER}},

	{"add",  2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"sub",  2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"mul",  2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"div",  2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},

	{"and",  2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"or",   2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"rev",  1, {PARAM_REGISTER}},
	{"xor",  2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},

	{"mov",  2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"movs", 2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},
	{"movc", 2, {PARAM_REGISTER, PARAM_REGISTER | PARAM_CONST}},

	{"inp",  1, {PARAM_REGISTER}},
	{"out",  1, {PARAM_REGISTER | PARAM_CONST}},

	{"halt", 0, {}},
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
};
