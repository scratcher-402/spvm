#include <string.h>
#include "../include/bin_format.h"

const uint8_t signature[8] = {'5', 'p', 'V', 'm', 0x06, 0x07, 0x0E, 0xDA};

BinaryFormatHeader bf_make_header(uint32_t code_size) {
	BinaryFormatHeader bfh = {.version = BF_VERSION,
							  .instruction_set = BF_INSTR_SET,
							  .code_size = code_size};
	memcpy(bfh.signature, signature, sizeof(signature));
	return bfh;
}
