#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "../include/readfile.h"
#include "../lib/spdebug.h"

// Function prototypes
static size_t split_data_to_strings(char* data, size_t data_size, char** dest_strings, size_t max_strings_count);
static size_t get_lines_count(const char* data, size_t data_size);

int file_lines_read(const char* path, FileLines* lines_struct) {
	assert(lines_struct != NULL);

	struct stat st;
	int result = 0;

	// Get file size in bytes
	result = stat(path, &st);
	if (result) {
		result = $errno;
		$err("[file_lines_read] Could not stat file %s", path);
		return result;
	}

	size_t data_size = st.st_size;
	if (data_size > MAX_BYTES) {
		$err("[file_lines_read] File %s is too big. Its size is %zu, more than the limit %zu", path, data_size, MAX_BYTES);
		return -1;
	}

	// Allocate memory for file data
	char* data = calloc(data_size + 1, 1);
	if (!data) {
		result = $errno;
		$err("[file_lines_read] Failed to allocate %zu bytes for file data", data_size);
		return result;
	}

	// Open a file and read it
	FILE* file = fopen(path, "r");
	if (!file) {
		result = $errno;
		$err("[file_lines_read] Failed to open file %s", path);
		return result;
	}

	size_t bytes_read = fread(data, 1, data_size, file);

	fclose(file);

	// Calculate the count of lines
	size_t lines_cnt = get_lines_count(data, bytes_read);
	if (lines_cnt > MAX_LINES) {
		$err("[file_lines_read] File %s contains too much lines (%zu, more than the limit %zu)", path, lines_cnt, MAX_LINES);
		return -1;
	}

	// Allocate memory to store array of pointers
	char** lines = calloc(lines_cnt, sizeof(char*));
	if (!lines) {
		result = $errno;
		$err("[file_lines_read] Failed to allocate %zu bytes for string pointer array", lines_cnt * sizeof(char*));
		return result;
	}

	// Prepare the strings and fill the array
	lines_cnt = split_data_to_strings(data, bytes_read, lines, lines_cnt);

	// Write results to a struct
	lines_struct->data_size = data_size;
	lines_struct->data_bytes_read = bytes_read;
	lines_struct->data = data;
	lines_struct->lines_count = lines_cnt;
	lines_struct->lines = lines;

	$debug("[file_lines_read] Read %zu bytes, %zu lines from %s.", bytes_read, lines_cnt, path);

	return 0;
}

static size_t get_lines_count(const char* data, size_t data_size) {
	assert(data != NULL);
	
	size_t lines_count = 0;
	
	for (size_t i = 0; i < data_size; i++) {
		if (data[i] == '\n') lines_count++;
	}

	return lines_count;
}

static size_t split_data_to_strings(char* data, size_t data_size, char** dest_strings, size_t max_strings_count) {
	assert(data != NULL);
	assert(dest_strings != NULL);

	size_t strings_count = 0;
	size_t i = 0;
	while (i < data_size) {
		if (strings_count >= max_strings_count) break;
		
		dest_strings[strings_count] = &data[i];

		while (i < data_size && data[i] != '\n') i++;
		if (i >= data_size) break;
		data[i] = '\0';
		strings_count++;
		i++;
	}

	return strings_count;
}

void file_lines_free(FileLines* lines_struct) {
	assert(lines_struct != NULL);

	free(lines_struct->data);
	lines_struct->data = NULL;
	free(lines_struct->lines);
	lines_struct->lines = NULL;
}
