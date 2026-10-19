#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "../lib/spdebug.h"
#include "../include/cmd.h"
#include "../include/exec.h"
#include "../include/code.h"
#include "../include/bin_format.h"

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

	$debug("Successfully read code from file.");

	// Run the code
	VirtualMachine* vm = NULL;
	vm_new(&vm);
	vm_load_code(vm, cc.code, cc.size);

	RuntimeError err = vm_run(vm);
	$info("Program finished, code %d", err);

	vm_free(&vm);
	code_container_free(cc);

	return 0;
}
