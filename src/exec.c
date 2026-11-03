#include <assert.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

#include "../include/cmd.h"
#include "../include/exec.h"
#include "../include/code.h"

#define SP_STACK_IMPLEMENTATION
#include "../lib/stack.h"

const char* runtime_error_messages[] = {
	"Program executed successfully.",
	"Stack overflow",
	"No elements on stack",
	"Can't divide by zero",
	"Unknown opcode",
	"Access to invalid memory address",
	"Access to invalid register",
	"Invalid parameter type",
	"System error",
	"Can't read or write to a specifieds register",
	"Error in video output",
	"Invalid instruction",
};

static inline Instruction get_vm_instr(VirtualMachine* vm) {
	return vm->curr_instr;
}

static uint8_t* get_memory_by_addr(VirtualMachine* vm, int32_t addr, int32_t bytes_required) {
	if (addr < 0) {
		$err("[get_memory_by_addr] Can't access negative address: %d", addr);
		return NULL;
	}
	if (addr >= VIDEO_MEMORY_OFFSET) {
		if (addr + bytes_required > VIDEO_MEMORY_OFFSET + vm->video->video_memory_size) {
			$err("[get_memory_by_addr] Can't access address outside RAM/VRAM: %d", addr);
			return NULL;
		}
		return &vm->video->video_memory[addr - VIDEO_MEMORY_OFFSET];
	} else {
		if (addr + bytes_required > vm->memory_size) {
			$err("[get_memory_by_addr] Can't access address outside RAM/VRAM: %d", addr);
			return NULL;
		}
		return &vm->memory[addr];
	}
}

static RuntimeError vm_get_param_value(VirtualMachine* vm, ParamType type, int32_t mark, int32_t* value) {
	switch (type) {
		case PARAM_TYPE_REGISTER:
			uint8_t reg = mark;
			if (reg < 0 || reg >= REGISTERS_COUNT) {
				$err("[vm_set_value_by_param] Invalid register ID: %" PRId8);
				return RUNTIME_ERR_INVALID_REGISTER;
			}

			// Handle stack size register
			if (reg == REG_RSS) {
				*value = vm->stk->size;
			} else {
				*value = vm->registers[reg];
			}

			break;

		case PARAM_TYPE_CONST:
			*value = mark;
			break;

		case PARAM_TYPE_CONST_ADDR:
			uint8_t* mem = get_memory_by_addr(vm, mark, sizeof(int32_t));
			if (mem == NULL) {
				$err("[vm_get_param_value] Invalid address");
				return RUNTIME_ERR_MEMORY_ACCESS;
			}

			memcpy(value, mem, sizeof(int32_t));
			break;

		case PARAM_TYPE_REGISTER_ADDR:
			int32_t addr = 0;
			RuntimeError err = RUNTIME_OK;

			err = vm_get_param_value(vm, PARAM_TYPE_REGISTER, mark, &addr);
			if (err) return err;

			return vm_get_param_value(vm, PARAM_TYPE_CONST_ADDR, addr, value);

		default:
			$err("[vm_get_param_value] Can't read parameter of this type");
			return RUNTIME_ERR_INVALID_PARAM_TYPE;
	}

	return RUNTIME_OK;
}

static RuntimeError vm_set_value_by_param(VirtualMachine* vm, ParamType type, int32_t mark, int32_t value) {
	switch (type) {
		case PARAM_TYPE_REGISTER:
			uint8_t reg = mark;
			if (reg < 0 || reg >= REGISTERS_COUNT) {
				$err("[vm_set_value_by_param] Invalid register ID: %" PRId8);
				return RUNTIME_ERR_INVALID_REGISTER;
			}

			// Handle stack size register
			if (reg == REG_RSS) {
				$err("[vm_set_value_by_param] Can't write to this register: rss");
				return RUNTIME_ERR_REGISTER_ACCESS;
			}

			vm->registers[reg] = value;
			break;

		case PARAM_TYPE_CONST_ADDR:
			uint8_t* mem = get_memory_by_addr(vm, mark, sizeof(int32_t));
			if (mem == NULL) {
				$err("[vm_set_value_by_param] Invalid address");
				return RUNTIME_ERR_MEMORY_ACCESS;
			}

			memcpy(mem, &value, sizeof(int32_t));
			break;

		case PARAM_TYPE_REGISTER_ADDR:
			int32_t addr = 0;
			RuntimeError err = RUNTIME_OK;

			err = vm_get_param_value(vm, PARAM_TYPE_REGISTER, mark, &addr);
			if (err) return err;

			return vm_set_value_by_param(vm, PARAM_TYPE_CONST_ADDR, addr, value);

		default:
			$err("[vm_set_value_by_param] Can't write to parameter of this type");
			return RUNTIME_ERR_INVALID_PARAM_TYPE;
	}

	return RUNTIME_OK;
}

// FIXME: can't access last unaligned addresses'
static RuntimeError vm_move_data(VirtualMachine* vm, ParamType src_type, int32_t src, ParamType dest_type, int32_t dest, uint8_t size) {
	assert(size == 1 || size == 2 || size == 4);

	// $debug("move: (%d %d) <- (%d %d)", dest_type, dest, src_type, src);

	int32_t src_value = 0;
	RuntimeError err = vm_get_param_value(vm, src_type, src, &src_value);
	if (err) return err;

	int32_t dest_value = 0;
	err = vm_get_param_value(vm, dest_type, dest, &dest_value);
	if (err) return err;

	switch (size) {
		case 1:
			*(int8_t*)&dest_value = src_value & 0xff;
			break;

		case 2:
			*(int16_t*)&dest_value = src_value & 0xffff;
			break;

		case 4:
			dest_value = src_value;
			break;
	}

	err = vm_set_value_by_param(vm, dest_type, dest, dest_value);
	if (err) return err;

	return RUNTIME_OK;
}

static RuntimeError vm_jump(VirtualMachine* vm, ParamType addr_type, int32_t addr_mark) {
	int32_t addr;
	RuntimeError err = vm_get_param_value(vm, addr_type, addr_mark, &addr);
	if (err) return err;

	if (addr < 0) {
		$err("[vm_jump] Cannot jump to negative address");
		return RUNTIME_ERR_MEMORY_ACCESS;
	}
	if (addr >= vm->memory_size) {
		$err("[vm_jump] Cannot jump outside memory");
		return RUNTIME_ERR_MEMORY_ACCESS;
	}

	vm->instr_ptr = addr;
	return RUNTIME_OK;
}

#define PARAM_BY_INDEX(index) vm->curr_instr.param_types[index], vm->curr_instr.params[index]

// Macro for typical binary operations
#define DEFINE_BINARY_OP(name, op) \
	static RuntimeError op_##name##_handler(VirtualMachine* vm) { \
		RuntimeError err = RUNTIME_OK; \
		int32_t a = 0, b = 0; \
		\
		err = vm_get_param_value(vm, PARAM_BY_INDEX(0), &a); \
		if (err) return err; \
		\
		err = vm_get_param_value(vm, PARAM_BY_INDEX(1), &b); \
		if (err) return err; \
		\
		err = vm_set_value_by_param(vm, PARAM_BY_INDEX(0), a op b); \
		if (err) return err; \
		\
		return RUNTIME_OK; \
	}

DEFINE_BINARY_OP(add, +);
DEFINE_BINARY_OP(sub, -);
DEFINE_BINARY_OP(mul, *);

DEFINE_BINARY_OP(and, &);
DEFINE_BINARY_OP(or, |);
DEFINE_BINARY_OP(xor, ^);
DEFINE_BINARY_OP(shl, <<);
DEFINE_BINARY_OP(shr, >>);

static RuntimeError op_push_handler(VirtualMachine* vm) {
	RuntimeError err = RUNTIME_OK;
	int32_t val = 0;

	err = vm_get_param_value(vm, PARAM_BY_INDEX(0), &val);
	if (err) return err;

	int serr = stack_push(vm->stk, val);
	if (serr) return RUNTIME_ERR_STACK_OVERFLOW;

	return RUNTIME_OK;
}

static RuntimeError op_pop_handler(VirtualMachine* vm) {
	RuntimeError err = RUNTIME_OK;
	int32_t val = 0;

	int serr = stack_pop(vm->stk, &val);
	if (serr) return RUNTIME_ERR_STACK_EMPTY;

	err = vm_set_value_by_param(vm, PARAM_BY_INDEX(0), val);
	if (err) return err;

	return RUNTIME_OK;
}

static RuntimeError op_rev_handler(VirtualMachine* vm) {
	RuntimeError err = RUNTIME_OK;
	int32_t val = 0;

	err = vm_get_param_value(vm, PARAM_BY_INDEX(0), &val);
	if (err) return err;

	err = vm_set_value_by_param(vm, PARAM_BY_INDEX(0), ~val);
	if (err) return err;

	return RUNTIME_OK;
}

static RuntimeError op_div_handler(VirtualMachine* vm) { \
	RuntimeError err = RUNTIME_OK;
	int32_t a = 0, b = 0;

	err = vm_get_param_value(vm, PARAM_BY_INDEX(0), &a);
	if (err) return err;

	err = vm_get_param_value(vm, PARAM_BY_INDEX(1), &b);
	if (err) return err;

	if (b == 0) return RUNTIME_ERR_ZERO_DIV;

	err = vm_set_value_by_param(vm, PARAM_BY_INDEX(0), a / b);
	if (err) return err;

	return RUNTIME_OK;
}

static RuntimeError op_cmp_handler(VirtualMachine* vm) { \
	RuntimeError err = RUNTIME_OK;
	int32_t a = 0, b = 0;

	err = vm_get_param_value(vm, PARAM_BY_INDEX(0), &a);
	if (err) return err;

	err = vm_get_param_value(vm, PARAM_BY_INDEX(1), &b);
	if (err) return err;

	err = vm_set_value_by_param(vm, PARAM_TYPE_REGISTER, REG_RJMP, a - b);
	if (err) return err;

	return RUNTIME_OK;
}

static RuntimeError op_mov_handler(VirtualMachine* vm) {
	return vm_move_data(vm, PARAM_BY_INDEX(1), PARAM_BY_INDEX(0), 4);
}

static RuntimeError op_movs_handler(VirtualMachine* vm) {
	return vm_move_data(vm, PARAM_BY_INDEX(1), PARAM_BY_INDEX(0), 2);
}

static RuntimeError op_movc_handler(VirtualMachine* vm) {
	return vm_move_data(vm, PARAM_BY_INDEX(1), PARAM_BY_INDEX(0), 1);
}

static RuntimeError op_jmp_handler(VirtualMachine* vm) { \
	RuntimeError err = vm_jump(vm, PARAM_BY_INDEX(0));
	if (err) return err;

	return RUNTIME_OK;
}

#define DEFINE_JMP_VARIATION(name, op) \
	static RuntimeError op_##name##_handler(VirtualMachine* vm) { \
		RuntimeError err = RUNTIME_OK; \
		\
		int32_t rjmp_value = 0; \
		err = vm_get_param_value(vm, PARAM_TYPE_REGISTER, REG_RJMP, &rjmp_value); \
		if (err) return err; \
		\
		if (rjmp_value op 0) { \
			vm_jump(vm, PARAM_BY_INDEX(0)); \
			if (err) return err; \
		} \
		\
		return RUNTIME_OK; \
	} \

DEFINE_JMP_VARIATION(je, ==);
DEFINE_JMP_VARIATION(jne, !=);
DEFINE_JMP_VARIATION(jg, >);
DEFINE_JMP_VARIATION(jl, <);
DEFINE_JMP_VARIATION(jge, >=);
DEFINE_JMP_VARIATION(jle, <=);

static RuntimeError op_inp_handler(VirtualMachine* vm) {
	RuntimeError err = RUNTIME_OK;
	int32_t num;

	int count = scanf("%" SCNd32, &num);
	$errno;
	if (count != 1) {
		$err("[op_inp_handler] Failed to input a number");
		return RUNTIME_ERR_SYSTEM;
	}

	err = vm_set_value_by_param(vm, PARAM_BY_INDEX(0), num);
	if (err) return err;

	return RUNTIME_OK;
}

static RuntimeError op_out_handler(VirtualMachine* vm) {
	RuntimeError err = RUNTIME_OK;
	int32_t num;

	err = vm_get_param_value(vm, PARAM_BY_INDEX(0), &num);
	if (err) return err;

	int status = printf("%" PRId32 "\n", num);
	$errno;
	if (status < 0) {
		$err("[op_inp_handler] Failed to print a number");
		return RUNTIME_ERR_SYSTEM;
	}

	return RUNTIME_OK;
}

static RuntimeError op_call_handler(VirtualMachine* vm) {
	RuntimeError err = RUNTIME_OK;

	int32_t retaddr = vm->instr_ptr;

	int stack_err = stack_push(vm->ret_stk, retaddr);
	if (stack_err) {
		if (stack_err != STACK_ERR_OVERFLOW) {
			$fatal("[op_call_handler] Unknown stack error, code %d", stack_err);
			abort();
		}

		$err("[op_call_handler] Return address stack overflow");
		return RUNTIME_ERR_STACK_OVERFLOW;
	}

	return vm_jump(vm, PARAM_BY_INDEX(0));
}

static RuntimeError op_ret_handler(VirtualMachine* vm) {
	RuntimeError err = RUNTIME_OK;

	int32_t retaddr = 0;
	int stack_err = stack_pop(vm->ret_stk, &retaddr);
	if (stack_err) {
		if (stack_err != STACK_ERR_EMPTY) {
			$fatal("[op_ret_handler] Unknown stack error, code %d", stack_err);
			abort();
		}

		$err("[op_ret_handler] Return address stack is empty");
		return RUNTIME_ERR_STACK_EMPTY;
	}

	return vm_jump(vm, PARAM_TYPE_CONST, retaddr);
}

static RuntimeError op_clock_handler(VirtualMachine* vm) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	int32_t time_ms = ts.tv_sec * 1000 + ts.tv_nsec / 1000000;

	return vm_set_value_by_param(vm, PARAM_BY_INDEX(0), time_ms);
}

static RuntimeError op_stagegetres_handler(VirtualMachine* vm) {
	RuntimeError err = RUNTIME_OK;

	err = vm_set_value_by_param(vm, PARAM_BY_INDEX(0), vm->video->x_res);
	if (err) return err;

	err = vm_set_value_by_param(vm, PARAM_BY_INDEX(1), vm->video->y_res);
	if (err) return err;

	return RUNTIME_OK;
}

static RuntimeError op_stagegetfmt_handler(VirtualMachine* vm) {
	return vm_set_value_by_param(vm, PARAM_BY_INDEX(0), vm->video->pix_fmt);
}

static RuntimeError op_stagesetfmt_handler(VirtualMachine* vm) {
	int32_t pix_fmt = PIXEL_FMT_RGB24;
	RuntimeError err = vm_get_param_value(vm, PARAM_BY_INDEX(0), &pix_fmt);
	if (err) return err;

	if (pix_fmt < 0 || pix_fmt >= VIDEO_PIXEL_FMT_COUNT) {
		$err("[op_stagefmt_handler] Bad pixel format ID: %d", pix_fmt);
		return RUNTIME_ERR_VIDEO;
	}

	vm->video->pix_fmt = pix_fmt;

	return RUNTIME_OK;
}

static RuntimeError op_stageupd_handler(VirtualMachine* vm) {
	VideoError err = video_update_stage(vm->video);
	if (err) {
		$err("[op_stageupd_handler] Error in video output, code %d", err);
		return RUNTIME_ERR_VIDEO;
	}

	return RUNTIME_OK;
}

static RuntimeError op_halt_handler(VirtualMachine* vm) {
	vm_halt(vm);
	return RUNTIME_OK;
}

static const OperationFunc_t operation_funcs[OPERATIONS_COUNT] = {
	op_push_handler,
	op_pop_handler,

	op_add_handler,
	op_sub_handler,
	op_mul_handler,
	op_div_handler,
	op_cmp_handler,

	op_and_handler,
	op_or_handler,
	op_rev_handler,
	op_xor_handler,
	op_shl_handler,
	op_shr_handler,

	op_mov_handler,
	op_movs_handler,
	op_movc_handler,

	op_jmp_handler,
	op_je_handler,
	op_jne_handler,
	op_jg_handler,
	op_jl_handler,
	op_jge_handler,
	op_jle_handler,

	op_inp_handler,
	op_out_handler,

	op_call_handler,
	op_ret_handler,

	op_clock_handler,

	op_stagegetres_handler,
	op_stagegetfmt_handler,
	op_stagesetfmt_handler,
	op_stageupd_handler,

	op_halt_handler,
};

static RuntimeError exec_instruction(VirtualMachine* vm) {
	assert(vm != NULL);
	assert(vm->is_running);

	if (vm->instr_ptr + PROTECTED_MEMBLOCK_SIZE > vm->memory_size) {
		$xdi(*vm);
		vm_halt(vm);
		$err("[exec_instruction] Instruction pointer is outside the VM memory");
		return RUNTIME_ERR_MEMORY_ACCESS;
	}

	FetchError ferr = FETCH_OK;
	Instruction instr = code_fetch_instr(vm->memory, vm->memory_size, &vm->instr_ptr, &ferr);
	if (ferr == FETCH_ERR_OPCODE) {
		vm_halt(vm);
		$err("[exec_instruction] Unknown opcode");
		return RUNTIME_ERR_UNKNOWN_OPCODE;
	}
	if (ferr) {
		$err("[exec_instruction] Error while parsing instruction");
		return RUNTIME_ERROR_INVALID_INSTRUCTION;
	}
	
	vm->curr_instr = instr;
	Operation op = instr.op;

	assert(op >= 0 && op < OPERATIONS_COUNT);
	RuntimeError err = operation_funcs[op](vm);
	if (err) {
		vm_halt(vm);
		$err("[exec_instruction] Error in operation handler: %s", runtime_error_messages[err]);
		return err;
	}
	
	return RUNTIME_OK;
}

int vm_new(VirtualMachine** vmptr, const VMConfig* config) {
	assert(vmptr != NULL);
	assert(config != NULL);

	// Create stack
	Stack* stk = NULL;
	stack_new(&stk, MIN_STACK_SIZE, MAX_STACK_SIZE);

	// Create stack for return addresses
	Stack* ret_stk = NULL;
	stack_new(&ret_stk, MIN_STACK_SIZE, MAX_STACK_SIZE);

	// Create video output
	VideoOutput* video = NULL;
	video_init(&video, config->x_res, config->y_res);

	size_t memory_size = config->memory_size;
	if (memory_size == 0) memory_size = DEFAULT_MEMORY_SIZE;
	if (memory_size < DEFAULT_MEMORY_SIZE) {
		$warn("[vm_new] Provided memory size is less than minimum size. Default size (%d) will be used.", DEFAULT_MEMORY_SIZE);
		memory_size = DEFAULT_MEMORY_SIZE;
	}
	if (memory_size > VIDEO_MEMORY_OFFSET) {
		$err("[vm_new] Provided memory size is larger than maximum value (2 Gb).");
		return 1;
	}

	// Create virtual memory
	uint8_t* memory = calloc(memory_size, sizeof(uint8_t));
	if (!memory) {
		$err("[vm_new] Can't allocate virtual memory");
		return 2;
	}

	// Create VM
	VirtualMachine* vm = calloc(1, sizeof(VirtualMachine));
	if (!vm) {
		$err("[vm_new] Can't allocate memory for VM structure");
		return 2;
	}

	vm->stk = stk;
	vm->ret_stk = ret_stk;
	vm->video = video;
	vm->is_running = false;

	vm->memory = memory;
	vm->memory_size = memory_size;

	*vmptr = vm;

	return 0;
}

int vm_load_code(VirtualMachine* vm, uint8_t* code, size_t code_size) {
	assert(vm != NULL);
	assert(!vm->is_running);

	if (code_size > vm->memory_size) {
		$err("[vm_load_code] This virtual machine has not enough memory for this code.");
		return 1;
	}

	memcpy(vm->memory, code, code_size);

	return 0;
}

RuntimeError vm_run(VirtualMachine* vm) {
	assert(vm != NULL);

	if (vm->memory_size == 0) return RUNTIME_OK;

	// Reset state
	vm->is_running = true;
	vm->instr_ptr = 0;
	memset(&vm->registers, 0, sizeof(int32_t) * REGISTERS_COUNT);

	RuntimeError err;

	while (vm->is_running) {
		err = exec_instruction(vm);
		if (err) return err;
	}

	return RUNTIME_OK;
}

void vm_halt(VirtualMachine* vm) {
	assert(vm != NULL);

	vm->is_running = false;
}

void vm_free(VirtualMachine** vmptr) {
	assert(vmptr != NULL);
	
	VirtualMachine* vm = *vmptr;
	if (vm == NULL) return;
	
	stack_free(&vm->stk);
	stack_free(&vm->ret_stk);
	video_free(&vm->video);

	free(vm->memory);

	free(vm);

	*vmptr = NULL;
}
