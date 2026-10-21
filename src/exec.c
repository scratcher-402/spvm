#include <assert.h>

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
	"Access to invalid memory address"
};

static inline Instruction get_vm_instr(VirtualMachine* vm) {
	return vm->curr_instr;
}

static RuntimeError op_push_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;
	Instruction ins = get_vm_instr(vm);

	int error = stack_push(stk, ins.params[0]);
	if (error) {
		return RUNTIME_ERR_STACK_OVERFLOW;
	}

	return RUNTIME_OK;
}

static RuntimeError op_pop_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;

	int elem = 0;
	int error = stack_pop(stk, &elem);
	if (error) {
		return RUNTIME_ERR_STACK_EMPTY;
	}

	return RUNTIME_OK;
}

static RuntimeError op_add_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;

	int a = 0, b = 0;
	int error = 0;

	error = stack_pop(stk, &a);
	if (error) return RUNTIME_ERR_STACK_EMPTY;
	error = stack_pop(stk, &b);
	if (error) return RUNTIME_ERR_STACK_EMPTY;

	error = stack_push(stk, a + b);
	if (error) return RUNTIME_ERR_STACK_OVERFLOW;

	return RUNTIME_OK;
}

static RuntimeError op_sub_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;

	int a = 0, b = 0;
	int error = 0;

	error = stack_pop(stk, &a);
	if (error) return RUNTIME_ERR_STACK_EMPTY;
	error = stack_pop(stk, &b);
	if (error) return RUNTIME_ERR_STACK_EMPTY;

	error = stack_push(stk, b - a);
	if (error) return RUNTIME_ERR_STACK_OVERFLOW;

	return RUNTIME_OK;
}

static RuntimeError op_mul_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;

	int a = 0, b = 0;
	int error = 0;

	error = stack_pop(stk, &a);
	if (error) return RUNTIME_ERR_STACK_EMPTY;
	error = stack_pop(stk, &b);
	if (error) return RUNTIME_ERR_STACK_EMPTY;

	error = stack_push(stk, a * b);
	if (error) return RUNTIME_ERR_STACK_OVERFLOW;

	return RUNTIME_OK;
}

static RuntimeError op_div_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;

	int a = 0, b = 0;
	int error = 0;

	error = stack_pop(stk, &a);
	if (error) return RUNTIME_ERR_STACK_EMPTY;
	error = stack_pop(stk, &b);
	if (error) return RUNTIME_ERR_STACK_EMPTY;

	if (a == 0) return RUNTIME_ERR_ZERO_DIV;

	error = stack_push(stk, b / a);
	if (error) return RUNTIME_ERR_STACK_OVERFLOW;

	return RUNTIME_OK;
}

static RuntimeError op_and_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;

	int a = 0, b = 0;
	int error = 0;

	error = stack_pop(stk, &a);
	if (error) return RUNTIME_ERR_STACK_EMPTY;
	error = stack_pop(stk, &b);
	if (error) return RUNTIME_ERR_STACK_EMPTY;

	error = stack_push(stk, a & b);
	if (error) return RUNTIME_ERR_STACK_OVERFLOW;

	return RUNTIME_OK;
}

static RuntimeError op_or_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;

	int a = 0, b = 0;
	int error = 0;

	error = stack_pop(stk, &a);
	if (error) return RUNTIME_ERR_STACK_EMPTY;
	error = stack_pop(stk, &b);
	if (error) return RUNTIME_ERR_STACK_EMPTY;

	error = stack_push(stk, a | b);
	if (error) return RUNTIME_ERR_STACK_OVERFLOW;

	return RUNTIME_OK;
}

static RuntimeError op_rev_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;

	int a = 0;
	int error = 0;

	error = stack_pop(stk, &a);
	if (error) return RUNTIME_ERR_STACK_EMPTY;

	error = stack_push(stk, ~a);
	if (error) return RUNTIME_ERR_STACK_OVERFLOW;

	return RUNTIME_OK;
}

static RuntimeError op_xor_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;

	int a = 0, b = 0;
	int error = 0;

	error = stack_pop(stk, &a);
	if (error) return RUNTIME_ERR_STACK_EMPTY;
	error = stack_pop(stk, &b);
	if (error) return RUNTIME_ERR_STACK_EMPTY;

	error = stack_push(stk, a ^ b);
	if (error) return RUNTIME_ERR_STACK_OVERFLOW;

	return RUNTIME_OK;
}

static RuntimeError op_out_handler(VirtualMachine* vm) {
	Stack* stk = vm->stk;

	int value = 0;
	int error = 0;

	error = stack_pop(stk, &value);
	if (error) return RUNTIME_ERR_STACK_EMPTY;

	printf("%d\n", value);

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

	op_and_handler,
	op_or_handler,
	op_rev_handler,
	op_xor_handler,

	op_out_handler,

	op_halt_handler,
};

static RuntimeError exec_instruction(VirtualMachine* vm) {
	assert(vm != NULL);
	assert(vm->is_running);

	if (vm->instr_ptr >= vm->code_size) {
		$xdi(*vm);
		vm_halt(vm);
		$err("[exec_instruction] Instruction pointer is outside the VM memory");
		return RUNTIME_ERR_MEMORY_ACCESS;
	}

	FetchError ferr = FETCH_OK;
	Instruction instr = code_fetch_instr(vm->code, vm->code_size, &vm->instr_ptr, &ferr);
	if (ferr == FETCH_ERR_OPCODE) {
		vm_halt(vm);
		$err("[exec_instruction] Unknown opcode");
		return RUNTIME_ERR_UNKNOWN_OPCODE;
	}
	assert(!ferr);
	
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

void vm_new(VirtualMachine** vmptr) {
	// Create stack
	Stack* stk = NULL;
	stack_new(&stk, 256);

	// Create VM
	VirtualMachine* vm = calloc(1, sizeof(VirtualMachine));

	vm->stk = stk;
	vm->is_running = false;

	*vmptr = vm;
}

void vm_load_code(VirtualMachine* vm, uint8_t* code, size_t code_size) {
	assert(vm != NULL);
	assert(!vm->is_running);

	vm->code = code;
	vm->code_size = code_size;
}

RuntimeError vm_run(VirtualMachine* vm) {
	assert(vm != NULL);

	if (vm->code_size == 0) return RUNTIME_OK;

	vm->is_running = true;
	vm->instr_ptr = 0;

	RuntimeError err;

	while (vm->is_running) {
		// stack_print_info(vm->stk);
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

	free(vm);

	*vmptr = NULL;
}
