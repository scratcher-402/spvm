#include <assert.h>
#include <string.h>
#include "../lib/spdebug.h"
#include "../include/bin_format.h"

const uint8_t signature[8] = {'5', 'p', 'V', 'm', 0x06, 0x07, 0x0E, 0xDA};

BinaryFormatHeader bf_make_header(uint32_t code_size) {
	BinaryFormatHeader bfh = {.version = BF_VERSION,
							  .instruction_set = BF_INSTR_SET,
							  .code_size = code_size};
	memcpy(bfh.signature, signature, sizeof(signature));
	return bfh;
}

int bf_check_header(BinaryFormatHeader* header) {
	assert(header != NULL);

	if (memcmp(&signature, &header->signature, 8) != 0) {
		$err("[bf_check_header] Wrong binary exec file signature");
		return 1;
	}

	if (header->version != BF_VERSION) {
		$err("Unsupported format version: %d", header->version);
		return 2;
	}

	if (header->instruction_set != BF_INSTR_SET) {
		$err("Unsupported instruction set: %d", header->instruction_set);
		return 3;
	}

	return 0;
}
