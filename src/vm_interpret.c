#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/cmd.h"
#include "../include/parse.h"

void exec_file(const char* file_name) {
	FILE* file = fopen(file_name, "r");
	if (!file) {
		puts("Error opening file");
		return;
	}
	char* line = NULL;
	size_t line_length = 0;
	ParseError err = PARSE_OK;

	while (getline(&line, &line_length, file) != -1) {
		const char* line_copy = line;
		Instruction instr = parse_instruction(&line_copy, &err);

		if (err) {
			printf("Error while parsing: code %d, string pos %zu, line: \"%s\"\n", err, line_copy - line, line);
			return;
		}

		printf("Got instruction: %d (%s)\n", instr.op, op_names[instr.op]);
	}

	free(line);
	fclose(file);
	return;
}

int main() {
	exec_file("/dev/stdin");

	return 0;
}
