#include "process.h"
#include "kernel_utils.h"
#include <stdint.h>
#include <stddef.h>

//lowkey I do not understand RISC-V Assembly enough for this even though I've written assembly in it.
//Lowkey I just hate RISC based assembly

pcb_t processes[PROCESS_MAX];

__attribute__((naked)) void switch_context(uint32_t *prev_sp, uint32_t *next_sp) {
    __asm__ __volatile__(
        // Save callee-saved registers onto the current process's stack.
        "addi sp, sp, -13 * 4\n" // Allocate stack space for 13 4-byte registers
        "sw ra,  0  * 4(sp)\n"   // Save callee-saved registers only
        "sw s0,  1  * 4(sp)\n"
        "sw s1,  2  * 4(sp)\n"
        "sw s2,  3  * 4(sp)\n"
        "sw s3,  4  * 4(sp)\n"
        "sw s4,  5  * 4(sp)\n"
        "sw s5,  6  * 4(sp)\n"
        "sw s6,  7  * 4(sp)\n"
        "sw s7,  8  * 4(sp)\n"
        "sw s8,  9  * 4(sp)\n"
        "sw s9,  10 * 4(sp)\n"
        "sw s10, 11 * 4(sp)\n"
        "sw s11, 12 * 4(sp)\n"

        // Switch the stack pointer.
        "sw sp, (a0)\n"         // *prev_sp = sp;
        "lw sp, (a1)\n"         // Switch stack pointer (sp) here

        // Restore callee-saved registers from the next process's stack.
        "lw ra,  0  * 4(sp)\n"  // Restore callee-saved registers only
        "lw s0,  1  * 4(sp)\n"
        "lw s1,  2  * 4(sp)\n"
        "lw s2,  3  * 4(sp)\n"
        "lw s3,  4  * 4(sp)\n"
        "lw s4,  5  * 4(sp)\n"
        "lw s5,  6  * 4(sp)\n"
        "lw s6,  7  * 4(sp)\n"
        "lw s7,  8  * 4(sp)\n"
        "lw s8,  9  * 4(sp)\n"
        "lw s9,  10 * 4(sp)\n"
        "lw s10, 11 * 4(sp)\n"
        "lw s11, 12 * 4(sp)\n"
        "addi sp, sp, 13 * 4\n"  // We've popped 13 4-byte registers from the stack
        "ret\n"
    );
}

pcb_t *create_process(uintptr_t program_counter){
    pcb_t *proc = NULL;
    int i = 0;
    for(; i < PROCESS_MAX; i++){
        if(processes[i].state == PROCESS_UNUSED){
            proc = &processes[i];
            break;
        }
    }

    if(proc == NULL){
        PANIC("Not enough space for process count");
    }

    uint32_t *stack_pointer = (uint32_t *) &proc->stack[sizeof(proc->stack)];
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;
    *--stack_pointer = 0x57A12700;

    *--stack_pointer = (uint32_t) program_counter;
    proc->pid = i + 1;
    proc->state = PROCESS_USABLE;
    proc->sp = (uint32_t) stack_pointer;
    return proc;
}

void yeild(){
    pcb_t *next_process = idle_process;
    for(int i = 0; i<PROCESS_MAX; i++){
        pcb_t *check= &processes[(current_process->pid + i) % PROCESS_MAX];
        if(check->state == PROCESS_USABLE && check->pid > 0){
            next_process = check;
        }
    }

    if(next_process == current_process){
        return;
    }

    //dispatch process
    pcb_t *previous_process = current_process;
    current_process = next_process;
    switch_context(&previous_process->sp, &next_process->sp);
}