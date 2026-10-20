#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "../include/cmd.h"
#include "../include/parse.h"
#include "../include/exec.h"
#include "../include/code.h"

void read_code_from_file(FILE* file, CodeContainer* cc) {
	assert(cc != NULL);
	// TODO: error handling
	char* line = NULL;
	size_t line_length = 0;
	size_t line_number = 0;
	ParseError err = PARSE_OK;

	while (getline(&line, &line_length, file) != -1) {
		const char* line_copy = line;
		Instruction instr = parse_instruction(&line_copy, true, &err);

		if (err == PARSE_ERR_EMPTY_STR) continue;

		if (err) {
			print_parse_error(err, line, line_copy);
			return;
		}

		print_parsed_line(line_number, instr);

		code_push_instr(cc, instr);
		line_number++;
	}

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

	CodeContainer cc = code_container_new(32);

	read_code_from_file(file, &cc);

	VirtualMachine* vm = NULL;
	vm_new(&vm);
	vm_load_code(vm, cc.code, cc.size);

	RuntimeError err = vm_run(vm);
	$info("Program finished, code %d", err);

	vm_free(&vm);
	code_container_free(cc);
	fclose(file);

	return 0;
}
