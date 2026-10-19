#include "../include/code.h"
#include "../lib/spdebug.h"

CodeContainer code_container_new(size_t capacity) {
	if (capacity < 32) capacity = 32;

	uint8_t* code = calloc(capacity, sizeof(uint8_t));

	return (CodeContainer){code, 0, capacity};
}

static int cc_prepare_space(CodeContainer* cc, size_t size) {
	assert(cc != NULL);

	if (cc->capacity < cc->size + size) {
		cc->capacity *= 2;
		cc->code = reallocarray(cc->code, cc->capacity, sizeof(uint8_t));
		$errno;
		if (!cc->code) {
			$err("[code_push_instr] Could not reallocate code container");
			return 1;
		}
	}

	return 0;
}

int code_push_instr(CodeContainer* cc, Instruction ins) {
	assert(cc != NULL);

	cc_prepare_space(cc, 1 + 4 * op_param_cnts[ins.op]);
	
	// Write opcode
	cc->code[cc->size] = (uint8_t)ins.op;
	cc->size += 1;

	// Write params
	for (unsigned int param = 0; param < op_param_cnts[ins.op]; param++) {
		*(int*)(&cc->code[cc->size]) = ins.params[param];
		cc->size += sizeof(int);
	}
}

void code_container_free(CodeContainer cc) {
	free(cc.code);
}

Instruction code_fetch_instr(uint8_t* code, size_t code_size, size_t* instr_ptr) {
	assert(*instr_ptr < code_size);

	Operation op = code[*instr_ptr];
	assert(op <= OPERATIONS_COUNT);
	*instr_ptr += 1;

	Instruction ins;
	ins.op = op;
	
	for (unsigned int param = 0; param < op_param_cnts[op]; param++) {
		assert(*instr_ptr + 4 < code_size);
		ins.params[param] = *(int*)(&code[*instr_ptr]);
		*instr_ptr += sizeof(int);
	}

	return ins;
}
