#pragma once

#include <stdint.h>

typedef struct {
	uint8_t signature[8];
	uint32_t version;
	uint32_t instruction_set;
	uint32_t code_size;
} BinaryFormatHeader;

#define BF_VERSION 1
#define BF_INSTR_SET 1

extern const uint8_t signature[8];

BinaryFormatHeader bf_make_header(uint32_t code_size);

int bf_check_header(BinaryFormatHeader* header);
