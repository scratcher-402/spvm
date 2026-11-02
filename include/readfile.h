#pragma once

#include <stddef.h>

#define MAX_LINES 8192000000
#define MAX_BYTES 256000000000

typedef struct {
	size_t data_size;
	size_t data_bytes_read;
	char* data;
	size_t lines_count;
	char** lines;
} FileLines;

int file_lines_read(const char* path, FileLines* lines_struct);

void file_lines_free(FileLines* lines_struct);

