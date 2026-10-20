#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../lib/spdebug.h"
#include "../include/cmd.h"
#include "../include/parse.h"
#include "../include/code.h"
#include "../include/bin_format.h"

#define DA_COLOR_IP "\e[32m"
#define DA_COLOR_OP "\e[1;33m"
#define DA_COLOR_PARAM "\e[1;31m"

static inline void print_instruction(Instruction ins, size_t instr_ptr, bool tty) {
	assert(ins.op >= 0 && ins.op < OPERATIONS_COUNT);
	
	if (tty) {
		printf(DA_COLOR_IP "%08zu:" COLOR_RESET " ", instr_ptr);
		printf(DA_COLOR_OP "%s" COLOR_RESET " ", op_names[ins.op]);
		for (unsigned int param = 0; param < op_param_cnts[ins.op]; param++) {
			printf(DA_COLOR_PARAM "%d" COLOR_RESET " ", ins.params[param]);
		}
		printf("\n");
	} else {
		printf("%08zu: ", instr_ptr);
		printf("%s ", op_names[ins.op]);
		for (unsigned int param = 0; param < op_param_cnts[ins.op]; param++) {
			printf("%d ", ins.params[param]);
		}
		printf("\n");
	}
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
	
	CodeContainer cc = code_container_new(32);

	code_read_from_file(&cc, file);

	if (file_path) fclose(file);

	error = disasm_code(&cc);

	code_container_free(cc);

	return error;
}
