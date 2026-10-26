#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <inttypes.h>
#include "../lib/spdebug.h"
#include "../include/cmd.h"
#include "../include/code.h"
#include "../include/bin_format.h"

#define DA_COLOR_IP "\e[32m"
#define DA_COLOR_OP "\e[1;33m"
#define DA_COLOR_REGISTER "\e[1;31m"
#define DA_COLOR_CONST "\e[1m"

static inline void print_param(Instruction ins, bool tty, unsigned int param_idx) {
	ParamType type = ins.param_types[param_idx];
	int32_t mark = ins.params[param_idx];

	switch (type) {
		case PARAM_TYPE_CONST:
			if (tty) printf(DA_COLOR_CONST);
			printf("%" PRId32, mark);
			break;

		case PARAM_TYPE_REGISTER:
			assert(mark >= 0 && mark < REGISTERS_COUNT);
			if (tty) printf(DA_COLOR_REGISTER);
			printf("%s", register_names[mark]);
			break;


		case PARAM_TYPE_CONST_ADDR:
			putchar('[');
			if (tty) printf(DA_COLOR_CONST);
			printf("%" PRId32, mark);
			if (tty) printf(COLOR_RESET);
			putchar(']');
			break;

		case PARAM_TYPE_REGISTER_ADDR:
			assert(mark >= 0 && mark < REGISTERS_COUNT);
			putchar('[');
			if (tty) printf(DA_COLOR_REGISTER);
			printf("%s", register_names[mark]);
			if (tty) printf(COLOR_RESET);
			putchar(']');
			break;

		default:
			$err("[print_param] Invalid param type");
			abort();
	}

	if (tty) printf(COLOR_RESET);

	printf(" ");
}

static inline void print_instruction(Instruction ins, size_t instr_ptr, bool tty) {
	assert(ins.op >= 0 && ins.op < OPERATIONS_COUNT);
	
	if (tty) {
		printf(DA_COLOR_IP "%08zu:" COLOR_RESET " ", instr_ptr);
		printf(DA_COLOR_OP "%s" COLOR_RESET " ", op_info[ins.op].name);
		for (unsigned int param = 0; param < op_info[ins.op].param_cnt; param++) {
			print_param(ins, tty, param);
		}
	} else {
		printf("%s ", op_info[ins.op].name);
		for (unsigned int param = 0; param < op_info[ins.op].param_cnt; param++) {
			print_param(ins, tty, param);
		}
	}

	printf("\n");
}

static int disasm_code(CodeContainer* cc) {
	bool tty = isatty(STDOUT_FILENO);
	size_t instr_ptr = 0;
	FetchError err = FETCH_OK;
	while (instr_ptr < cc->size) {
		size_t old_instr_ptr = instr_ptr;
		Instruction ins = code_fetch_instr(cc->code, cc->size, &instr_ptr, &err);
		if (err) {
			$fatal("Error while parsing binary file");
			return err;
		}

		print_instruction(ins, old_instr_ptr, tty);
	}

	return 0;
}

int main(int argc, const char** argv) {
	const char* file_path = NULL;
	if (argc == 2) {
		file_path = argv[1];	
	}
	if (argc > 2) {
		$fatal("Too many arguments");
		return -1;
	}

	FILE* file = stdin;
		if (file_path) {
		file = fopen(file_path, "r");
		$errno;
		if (!file) {
			$fatal("Error opening file");
			return debug_saved_errno;
		}
	}

	// Read and check the header
	BinaryFormatHeader header;
	fread(&header, sizeof(header), 1, file);
	if ($errno) {
		$fatal("Error while reading header from file.");
		return debug_saved_errno;
	}

	int error = bf_check_header(&header);
	if (error) {
		$fatal("Bad executable file header");
		return error;
	}
	
	CodeContainer cc = code_container_new();

	code_read_from_file(&cc, file);

	if (file_path) fclose(file);

	error = disasm_code(&cc);

	code_container_free(cc);

	return error;
}
