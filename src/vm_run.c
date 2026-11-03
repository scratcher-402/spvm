#include <assert.h>
#include <stdio.h>
#include "../lib/spdebug.h"
#include "../include/exec.h"
#include "../include/code.h"
#include "../include/bin_format.h"

static int parse_number(const char* nstr, long long* n) {
	char* nstr_end = NULL;

	*n = strtoll(nstr, &nstr_end, 10);

	if (nstr_end == nstr || *nstr_end != '\0') {
		$err("[parse_number] Invalid number: \"%s\"", nstr);
		return 1;
	}

	return 0;
}

static int parse_args(int argc, const char** argv, VMConfig* config, const char** file_path_ptr) {
	assert(argc >= 0);
	assert(argv != NULL);
	assert(config != NULL);
	assert(file_path_ptr != NULL);

	for (int i = 1; i < argc; i++) {
		const char* arg = argv[i];
		assert(arg != NULL);

		if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
			printf("spvm virtual machine\n"
				   "Usage: %s <-m MEMORY_SIZE> <-x X_RES> <-y Y_RES> FILENAME\n"
				   "If FILENAME is not set, then program code is read from stdin.\n",
			(argc > 0) ? argv[0] : "vm_run");
			exit(0);
		} else if (strcmp(arg, "-m") == 0) {
			if (i == argc - 1) {
				$fatal("Missing argument for -m (memory size)");
				return 1;
			}
			long long memory_size = 0;

			if (parse_number(argv[i+1], &memory_size) != 0) {
				$fatal("Error parsing memory size");
				return 1;
			}

			config->memory_size = memory_size;
			i += 1;
		} else if (strcmp(arg, "-x") == 0) {
			if (i == argc - 1) {
				$fatal("Missing argument for -x (x-resolution)");
				return 1;
			}
			long long x_res = 0;

			if (parse_number(argv[i+1], &x_res) != 0) {
				$fatal("Error parsing x-resolution");
				return 1;
			}

			config->x_res = x_res;
			i += 1;
		} else if (strcmp(arg, "-y") == 0) {
			if (i == argc - 1) {
				$fatal("Missing argument for -y (y-resolution)");
				return 1;
			}
			long long y_res = 0;

			if (parse_number(argv[i+1], &y_res) != 0) {
				$fatal("Error parsing y-resolution");
				return 1;
			}

			config->y_res = y_res;
			i += 1;
		} else {
			if (i == argc - 1) {
				*file_path_ptr = arg;
			} else {
				$fatal("Unknown argument: \"%s\"", arg);
				return 1;
			}
		}
	}

	return 0;
}

int main(int argc, const char** argv) {
	const char* file_path = NULL;
	VMConfig config = {};
	int ret = 0;

	int err = parse_args(argc, argv, &config, &file_path);
	if (err) return err;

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
		ret = debug_saved_errno;
		goto exit;
	}

	int error = bf_check_header(&header);
	if (error) {
		$fatal("Bad executable file header");
		ret = error;
		goto exit;
	}
	
	CodeContainer cc = code_container_new();

	code_read_from_file(&cc, file);

	// Check code size
	if (cc.size != header.code_size) {
		$fatal("Incorrect code size. Code size in header: %zu, code size in file: %u.", cc.size, header.code_size);
		ret = -1;
		goto exit;
	}

	// Run the code
	VirtualMachine* vm = NULL;
	err = vm_new(&vm, &config);
	if (err) {
		ret = err;
		goto exit;
	}

	err = vm_load_code(vm, cc.code, cc.size);
	if (err) {
		ret = err;
		goto exit;
	}

	RuntimeError rerr = vm_run(vm);
	if (rerr) $err("Error while running VM: %s", runtime_error_messages[rerr]);

exit:

	vm_free(&vm);
	code_container_free(cc);
	if (file_path) fclose(file);

	return ret;
}
