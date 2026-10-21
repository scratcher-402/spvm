#include "../include/cmd.h"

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

const Instruction DEFAULT_INSTRUCTION = {.op = OP_HALT,
										 .params = {0}};
