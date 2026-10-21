#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../lib/spdebug.h"
#include "../include/cmd.h"
#include "../include/parse.h"
#include "../include/code.h"
#include "../include/bin_format.h"

typedef struct {
	const char* input_path;
	const char* output_path;
} CompileConfig;

static int read_and_compile_code(const char* file_path, CodeContainer* cc) {
	assert(cc != NULL);
	
	char* line = NULL;
	size_t line_length = 0;
	size_t line_number = 0;
	ParseError err = PARSE_OK;

	FILE* file;
	if (file_path) {
		file = fopen(file_path, "r");
		$errno;
		if (!file) {
			$fatal("Failed to open input file.");
			return debug_saved_errno;
		}
	} else {
		file = stdin;
	}

	// NOTE: getline ?
	while (getline(&line, &line_length, file) != -1) {
		const char* line_copy = line;
		Instruction instr = parse_instruction(&line_copy, true, &err);

		if (err == PARSE_ERR_EMPTY_STR) continue;

		if (err) {
			print_parse_error(err, line, line_copy);
			return -1;
		}

		print_parsed_line(line_number, instr);

		code_push_instr(cc, instr);
		line_number++;
	}

	if ($errno) {
		$fatal("Error while reading from input file.");
		return debug_saved_errno;
	}

	if (file_path) {
		fclose(file);
	}

	free(line);
	return 0;
}

static int write_bin_code_to_file(const char* out_path, CodeContainer* cc) {
	assert(cc != NULL);

	FILE* file;
	if (out_path) {
		file = fopen(out_path, "w");
		if (!file) {
			$errno;
			$fatal("Error opening output file.");
			return debug_saved_errno;
		}
	} else {
		file = stdout;
	}

	// Write header
	BinaryFormatHeader header = bf_make_header(cc->size);
	size_t elements_written = fwrite(&header, sizeof(header), 1, file);
	if (elements_written != 1) {
		$errno;
		$fatal("Error while writing header to output file");
		return debug_saved_errno;
	}

	// Write code
	elements_written = fwrite(cc->code, 1, cc->size, file);
	if (elements_written != cc->size) {
		$errno;
		$fatal("Error while writing program code to output file");
		return debug_saved_errno;
	}

	if (out_path) {
		fclose(file);
	}

	return 0;
}

static int parse_args(int argc, const char** argv, CompileConfig* config) {
	assert(config != NULL);
	assert(argv != NULL);
	assert(argc >= 0);

	for (int i = 1; i < argc; i++) {
		const char* arg = argv[i];
		assert(arg != NULL);

		if (strcmp(arg, "-i") == 0) {
			// Input file path
			if (i == argc - 1) {
				$fatal("Input file path not provided for the argument -i.");
				return 1;
			}

			i += 1;
			config->input_path = argv[i];
			$debug("Input file path set to %s", config->input_path);
		} else if (strcmp(arg, "-o") == 0) {
			// Output file path
			if (i == argc - 1) {
				$fatal("Output file path not provided for the argument -o.");
				return 1;
			}

			i += 1;
			config->output_path = argv[i];
			$debug("Output file path set to %s.", config->output_path);
		} else if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
			fprintf(stderr, "spvm assembler\n"
			"Usage: %s <-i input_file> <-o output_file>\n"
			"If input or output file path is not set, then stdin or stdout are used.\n", argv[0]);
			exit(0);
		} else {
			$fatal("Invalid argument: \"%s\"", arg);
			return 1;
		}
	}

	return 0;
}

int main(int argc, const char** argv) {
	CompileConfig config = {NULL, NULL};

	int err = parse_args(argc, argv, &config);
	if (err) return err;

	CodeContainer cc = code_container_new();

	err = read_and_compile_code(config.input_path, &cc);
	if (err) return err;

	$debug("code compiled, writing");

	err = write_bin_code_to_file(config.output_path, &cc);
	if (err) return err;

	code_container_free(cc);

	return 0;
}
