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
			print_parse_error(err, line, line_copy);
			return;
		}

		print_parsed_line(code_size, instr);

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

int main(int argc, const char** argv) {
	FILE* file;
	
	if (argc <= 1) {
		file = stdin;
	} else if (argc == 2) {
		file = fopen(argv[1], "r");
		$errno;
		
		if (!file) {
			$err("Failed to open source file %s.", argv[1]);
			return debug_saved_errno;
		}
	} else {
		$err("Unrecognized arguments.\nUsage: %s <source_file>", argv[0]);
		return -1;
	}

	Instruction* code = NULL;
	size_t code_size = 0;

	read_code_from_file(file, &code, &code_size);

	VirtualMachine* vm = NULL;
	vm_new(&vm);
	vm_load_code(vm, code, code_size);

	RuntimeError err = vm_run(vm);
	$info("Program finished, code %d", err);

	vm_free(&vm);
	free(code);
	fclose(file);

	return 0;
}
