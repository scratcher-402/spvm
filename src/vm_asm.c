#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../lib/spdebug.h"
#include "../include/parse.h"
#include "../include/code.h"
#include "../include/bin_format.h"
#include "../include/readfile.h"

typedef struct {
	const char* input_path;
	const char* output_path;
} CompileConfig;

static int read_and_compile_code(const char* file_path, CodeContainer* cc, LabelContainer* lc) {
	assert(file_path != NULL);
	assert(cc != NULL);
	assert(lc != NULL);
	
	size_t line_length = 0;
	ParseError err = PARSE_OK;
	int ret = 0;

	FileLines file_lines;

	int ferr = file_lines_read(file_path, &file_lines);
	if (ferr) {
		ret = ferr;
		goto cleanup;
	}

	// Resolve labels
	size_t instr_ptr = 0;
	for (size_t line_number = 0; line_number < file_lines.lines_count; line_number++) {
		char* line = file_lines.lines[line_number];
		const char* line_copy = line;

		// FIXME: duplicate check + error check
		// TODO: improve logging
		err = resolve_label(line, lc, instr_ptr);
		if (err) {
			print_parse_error(err, line, line);
			ret = 1;
			goto cleanup;
		}

		Instruction ins = parse_instruction(&line_copy, lc, false, true, &err);
		if (err == PARSE_OK) {
			instr_ptr += get_instr_size(ins);
		} else if (err == PARSE_ERR_NOT_AN_INSTRUCTION) {
			line_copy = line;
			err = compile_data(&line_copy, cc, lc, false, &instr_ptr);
			if (err && err != PARSE_ERR_NOT_A_DATA_LINE) {
				print_parse_error(err, line, line_copy);
				ret = 1;
				goto cleanup;
			}
		} else {
			print_parse_error(err, line, line_copy);
			ret = 1;
			goto cleanup;
		}
	}

	// Compile code
	for (size_t line_number = 0; line_number < file_lines.lines_count; line_number++) {
		const char* line = file_lines.lines[line_number];
		const char* line_copy = line;

		err = compile_line(&line_copy, line_number, cc, lc, true);
		if (err) {
			print_parse_error(err, line, line_copy);
			ret = 1;
			goto cleanup;
		}
	}

	if ($errno) {
		$fatal("Error while reading from input file.");
		ret = debug_saved_errno;
		goto cleanup;
	}

cleanup:

	file_lines_free(&file_lines);

	return ret;
}

static int write_bin_code_to_file(const char* out_path, CodeContainer* cc) {
	assert(cc != NULL);
	int ret = 0;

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
		ret = debug_saved_errno;
		goto cleanup;
	}

	// Write code
	elements_written = fwrite(cc->code, 1, cc->size, file);
	if (elements_written != cc->size) {
		$errno;
		$fatal("Error while writing program code to output file");
		ret = debug_saved_errno;
		goto cleanup;
	}

cleanup:

	if (out_path) {
		fclose(file);
	}

	return ret;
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
			"Usage: %s [-i input_file] <-o output_file>\n"
			"If output file path is not set, then stdin or stdout are used.\n", argv[0]);
			exit(0);
		} else {
			$fatal("Invalid argument: \"%s\"", arg);
			return 1;
		}
	}

	if (config->input_path == NULL) {
		$fatal("Input file path not set");
		return 1;
	}

	return 0;
}

int main(int argc, const char** argv) {
	CompileConfig config = {};
	int ret = 0;

	int err = parse_args(argc, argv, &config);
	if (err) return err;

	CodeContainer cc = code_container_new();
	LabelContainer lc = label_container_new();

	err = read_and_compile_code(config.input_path, &cc, &lc);
	if (err) {
		ret = err;
		goto exit;
	}

	$debug("code compiled, writing");

	err = write_bin_code_to_file(config.output_path, &cc);
	if (err) {
		ret = err;
		goto exit;
	}


exit:
	code_container_free(cc);
	label_container_free(lc);

	return ret;
}
