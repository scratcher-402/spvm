#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "../include/cmd.h"
#include "../include/parse.h"
#include "../include/exec.h"

// TODO: logging

void read_code_from_file(FILE* file, Instruction** code_ptr, size_t* code_size_ptr) {
	// TODO: error handling
	char* line = NULL;
	size_t line_length = 0;
	ParseError err = PARSE_OK;

	size_t code_size = 0;
	size_t code_capacity = 32;
	Instruction* code = calloc(code_capacity, sizeof(Instruction));

	while (getline(&line, &line_length, file) != -1) {
		const char* line_copy = line;
		Instruction instr = parse_instruction(&line_copy, true, &err);

		if (err) {
			printf("Error while parsing: code %d, string pos %zu, line: \"%s\"\n", err, line_copy - line, line);
			return;
		}

		printf("Got instruction: %d (%s)\n", instr.op, op_names[instr.op]);

		for (unsigned int param = 0; param < op_param_cnts[instr.op]; param++) {
			printf("    Param #%d: %d\n", param, instr.params[param]);
		}

		if (code_size == code_capacity) {
			code_capacity *= 2;
			code = realloc(code, code_capacity * sizeof(Instruction));
		}

		code[code_size] = instr;
		code_size++;
	}

	*code_ptr = code;
	*code_size_ptr = code_size;

	free(line);
	return;
}

int main() {
	const char* file_name = "/dev/stdin";

	FILE* file = fopen(file_name, "r");
	if (!file) {
		puts("Failed to open file");
		return errno;
	}

	Instruction* code = NULL;
	size_t code_size = 0;

	read_code_from_file(file, &code, &code_size);

	VirtualMachine* vm = NULL;
	vm_new(&vm);
	vm_load_code(vm, code, code_size);

	RuntimeError err = vm_run(vm);
	printf("Program finished, code %d\n", err);

	vm_free(&vm);
	free(code);
	fclose(file);

	return 0;
}
