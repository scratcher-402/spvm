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

static inline int code_write_param(CodeContainer* cc, Instruction ins, unsigned int index) {
	ParamType type = ins.param_types[index];

	// Write type
	int err = cc_prepare_space(cc, 1);
	if (err) return err;
	cc->code[cc->size] = type;
	cc->size += 1;

	// Write value
	switch (type) {
		case PARAM_TYPE_REGISTER:
			err = cc_prepare_space(cc, 1);
			if (err) return err;

			cc->code[cc->size] = ins.params[index];
			cc->size += 1;
			break;

		case PARAM_TYPE_CONST:
			err = cc_prepare_space(cc, sizeof(int32_t));
			if (err) return err;

			memcpy(&cc->code[cc->size], &ins.params[index], sizeof(int32_t));
			cc->size += sizeof(int32_t);
			break;

		case PARAM_TYPE_CONST_ADDR:
			err = cc_prepare_space(cc, sizeof(int32_t));
			if (err) return err;

			memcpy(&cc->code[cc->size], &ins.params[index], sizeof(int32_t));
			cc->size += sizeof(int32_t);
			break;

		case PARAM_TYPE_REGISTER_ADDR:
			err = cc_prepare_space(cc, 1);
			if (err) return err;

			cc->code[cc->size] = ins.params[index];
			cc->size += 1;
			break;

		default:
			$err("[code_write_param] Invalid param type");
			return -2;
	}

	return 0;
}

int code_push_instr(CodeContainer* cc, Instruction ins) {
	assert(cc != NULL);

	int error = cc_prepare_space(cc, 1);
	if (error) return error;
	
	// Write opcode
	cc->code[cc->size] = (uint8_t)ins.op;
	cc->size += 1;

	// Write params
	for (unsigned int param = 0; param < op_info[ins.op].param_cnt; param++) {
		error = code_write_param(cc, ins, param);
		if (error) return error;
	}

	return 0;
}

size_t get_instr_size(Instruction ins) {
	size_t size = 1;

	for (unsigned int param_idx = 0; param_idx < op_info[ins.op].param_cnt; param_idx++) {
		size += 1;

		switch (ins.param_types[param_idx]) {
			case PARAM_TYPE_REGISTER:
			case PARAM_TYPE_REGISTER_ADDR:
				size += 1;
				break;

			case PARAM_TYPE_CONST:
			case PARAM_TYPE_CONST_ADDR:
				size += sizeof(int32_t);
				break;

			default:
				$fatal("[get_instr_size] Unknown parameter type: %d", ins.param_types[param_idx]);
				abort();
		}
	}

	return size;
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

static inline ParamType fetch_param_type(uint8_t* code, size_t code_size, size_t* instr_ptr, FetchError* err) {
	if (*instr_ptr >= code_size) {
		$err("[fetch_param_type] Unexpected end of code");
		*err = FETCH_ERR_END_OF_CODE;
		return PARAM_TYPE_NONE;
	}

	uint8_t type = code[*instr_ptr];
	*instr_ptr += 1;
	*err = FETCH_OK;
	return type;
}

static inline Register fetch_register(uint8_t* code, size_t code_size, size_t* instr_ptr, FetchError* err) {
	if (*instr_ptr >= code_size) {
		$err("[fetch_register] Unexpected end of code");
		*err = FETCH_ERR_END_OF_CODE;
		return REG_RZV;
	}

	uint8_t reg = code[*instr_ptr];
	*instr_ptr += 1;

	if (reg >= REGISTERS_COUNT) {
		$err("[fetch_register] Invalid register number");
		*err = FETCH_ERR_INVALID_REGISTER;
		return REG_RZV;
	}

	*err = FETCH_OK;
	return reg;
}
static inline int32_t fetch_const(uint8_t* code, size_t code_size, size_t* instr_ptr, FetchError* err) {
	if (*instr_ptr >= code_size + sizeof(uint32_t) - 1) {
		$err("[fetch_const] Unexpected end of code");
		*err = FETCH_ERR_END_OF_CODE;
		return 0;
	}

	int32_t num = 0;
	memcpy(&num, &code[*instr_ptr], sizeof(int32_t));
	*instr_ptr += sizeof(int32_t);

	*err = FETCH_OK;
	return num;
}

// TODO: use switch case
static inline FetchError fetch_param(uint8_t* code, size_t code_size, size_t* instr_ptr, Instruction* ins, unsigned int param_index) {
	FetchError err = FETCH_OK;

	unsigned char param_flags = op_info[ins->op].param_flags[param_index];
	ParamType type = fetch_param_type(code, code_size, instr_ptr, &err);
	if (err) return err;

	if (type == PARAM_TYPE_REGISTER) {
		if ((param_flags & PARAM_REGISTER) == 0) {
			$err("[fetch_param] Found parameter type (register) not supported by this operation (%s)", op_info[ins->op].name);
			return FETCH_ERR_INVALID_PARAM_TYPE;
		}

		Register reg = fetch_register(code, code_size, instr_ptr, &err);
		if (err) return err;

		ins->param_types[param_index] = PARAM_TYPE_REGISTER;
		ins->params[param_index] = reg;
	} else if (type == PARAM_TYPE_CONST) {
		if ((param_flags & PARAM_CONST) == 0) {
			$err("[fetch_param] Found parameter type (const) not supported by this operation (%s)", op_info[ins->op].name);
			return FETCH_ERR_INVALID_PARAM_TYPE;
		}

		int32_t param = fetch_const(code, code_size, instr_ptr, &err);
		if (err) return err;

		ins->param_types[param_index] = PARAM_TYPE_CONST;
		ins->params[param_index] = param;
	} else if (type == PARAM_TYPE_CONST_ADDR) {
		if ((param_flags & PARAM_CONST_ADDR) == 0) {
			$err("[fetch_param] Found parameter type (const address) not supported by this operation (%s)", op_info[ins->op].name);
			return FETCH_ERR_INVALID_PARAM_TYPE;
		}

		int32_t param = fetch_const(code, code_size, instr_ptr, &err);
		if (err) return err;

		ins->param_types[param_index] = PARAM_TYPE_CONST_ADDR;
		ins->params[param_index] = param;
	} else if (type == PARAM_TYPE_REGISTER_ADDR) {
		if ((param_flags & PARAM_REGISTER_ADDR) == 0) {
			$err("[fetch_param] Found parameter type (address from register) not supported by this operation (%s)", op_info[ins->op].name);
			return FETCH_ERR_INVALID_PARAM_TYPE;
		}

		Register reg = fetch_register(code, code_size, instr_ptr, &err);
		if (err) return err;

		ins->param_types[param_index] = PARAM_TYPE_REGISTER_ADDR;
		ins->params[param_index] = reg;
	} else {
		$err("[fetch_param] Unknown parameter type");
		return FETCH_ERR_INVALID_PARAM_TYPE;
	}

	return FETCH_OK;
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
	
	for (unsigned int param = 0; param < op_info[op].param_cnt; param++) {
		*err = fetch_param(code, code_size, instr_ptr, &ins, param);
		if (*err) {
			$err("[code_fetch_instr] Error while fetching parameter");
			return ins;
		}
	}

	*err = FETCH_OK;

	return ins;
}
