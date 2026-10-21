#include "../include/code.h"
#include "../lib/spdebug.h"

CodeContainer code_container_new() {
	size_t capacity = 32;

	uint8_t* code = calloc(capacity, sizeof(uint8_t));

	return (CodeContainer){.code = code,
						   .size = 0,
						   .capacity = capacity};
}

static int cc_prepare_space(CodeContainer* cc, size_t size) {
	assert(cc != NULL);

	if (cc->capacity < cc->size + size) {
		cc->capacity *= 2;
		if (cc->capacity < cc->size + size) {
			cc->capacity = cc->size + size;
		}
		cc->code = reallocarray(cc->code, cc->capacity, sizeof(uint8_t));
		$errno;
		if (!cc->code) {
			$err("[code_push_instr] Could not reallocate code container");
			return -1;
		}
	}

	return 0;
}

int code_push_instr(CodeContainer* cc, Instruction ins) {
	assert(cc != NULL);

	int error = cc_prepare_space(cc, 1 + 4 * op_param_cnts[ins.op]);
	if (error) return error;
	
	// Write opcode
	cc->code[cc->size] = (uint8_t)ins.op;
	cc->size += 1;

	// Write params
	for (unsigned int param = 0; param < op_param_cnts[ins.op]; param++) {
		*(int*)(&cc->code[cc->size]) = ins.params[param];
		cc->size += sizeof(int);
	}
}

int code_push_data(CodeContainer* cc, uint8_t* data, size_t data_length) {
	assert(cc != NULL);

	int error = cc_prepare_space(cc, data_length);
	if (error) return error;

	memcpy(&cc->code[cc->size], data, data_length);
	cc->size += data_length;

	return 0;
}

#define BUFSIZE 4096

int code_read_from_file(CodeContainer* cc, FILE* file) {
	assert(cc != NULL);

	uint8_t buf[BUFSIZE];
	while (!feof(file)) {
		size_t chunk_size = fread(&buf, sizeof(uint8_t), BUFSIZE, file);
		if (ferror(file)) {
			$errno;
			$err("[code_read_from_file] Error while reading data from file");
			return debug_saved_errno;
		}

		int error = code_push_data(cc, (uint8_t*)&buf, chunk_size);
		if (error) return error;
	}

	return 0;
}

void code_container_free(CodeContainer cc) {
	free(cc.code);
}

Instruction code_fetch_instr(uint8_t* code, size_t code_size, size_t* instr_ptr, FetchError* err) {
	assert(*instr_ptr < code_size);

	Operation op = code[*instr_ptr];
	if (op < 0 || op >= OPERATIONS_COUNT) {
		*err = FETCH_ERR_OPCODE;
		return DEFAULT_INSTRUCTION;
	}
	*instr_ptr += 1;

	Instruction ins;
	ins.op = op;
	
	for (unsigned int param = 0; param < op_param_cnts[op]; param++) {
		if(*instr_ptr + 4 >= code_size) {
			$err("[code_fetch_instr] Unexpected end of code while fetching parameter #%u for instruction %s", param, op_names[op]);
			*err = FETCH_ERR_END_OF_CODE;
			return DEFAULT_INSTRUCTION;
		}
		ins.params[param] = *(int*)(&code[*instr_ptr]);
		*instr_ptr += sizeof(int);
	}

	*err = FETCH_OK;

	return ins;
}
