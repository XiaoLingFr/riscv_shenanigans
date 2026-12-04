#include "process.h"
#include "kernel_utils.h"
#include "common.h"
#include <stdint.h>
#include <stddef.h>

//lowkey I do not understand RISC-V Assembly enough for this even though I've written assembly in it.
//Lowkey I just hate RISC based assembly

pcb_t processes[PROCESS_MAX];

__attribute__((naked)) void user_entry(void) {
    __asm__ __volatile__(
        "csrw sepc, %[sepc]        \n"
        "csrw sstatus, %[sstatus]  \n"
        "sret                      \n"
        :
        : [sepc] "r" (USER_BASE),
          [sstatus] "r" (SSTATUS_SPIE)
    );
}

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

pcb_t *create_process(const void *image, size_t image_size){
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

    uint32_t *stack_pointer = (uint32_t *)(proc->stack + PROCESS_STACK_SIZE);
    stack_pointer = stack_pointer - 13;
    for(int i = 1; i<=12; i++){
        stack_pointer[i] = 0x57A12700;
    }
    stack_pointer[0] = (uint32_t) user_entry;

    //create a page table
    uint32_t *page_table = (uint32_t *) alloc_pages(1);
    
    //Map kernel pages
    for (paddr_t paddr = (paddr_t) __kernel_base; paddr < (paddr_t) __free_ram_end; paddr += PAGE_SIZE){
        map_page(page_table, paddr, paddr, PAGE_R | PAGE_W | PAGE_X);
    }

    //map disk input and output files
    map_page(page_table, VIRTIO_BLK_PADDR, VIRTIO_BLK_PADDR, PAGE_R | PAGE_W);
    
    //map userland pages
    for (uint32_t off = 0; off < image_size; off += PAGE_SIZE) {
        paddr_t page = alloc_pages(1);

        // Handle the case where the data to be copied is smaller than the
        // page size.
        size_t remaining = image_size - off;
        size_t copy_size = PAGE_SIZE <= remaining ? PAGE_SIZE : remaining;

        // Fill and map the page.
        memcpy((void *) page, image + off, copy_size);
        map_page(page_table, USER_BASE + off, page, PAGE_U | PAGE_R | PAGE_W | PAGE_X);
    }

    proc->pid = i + 1;
    proc->state = PROCESS_USABLE;
    proc->sp = (uint32_t) stack_pointer;
    proc->page_table = page_table;
    
    return proc;
}

void yeild(){
    pcb_t *next_process = idle_process;
    for(int i = 0; i<PROCESS_MAX; i++){
        pcb_t *check= &processes[(current_process->pid + i) % PROCESS_MAX];
        if(check->state == PROCESS_USABLE && check->pid > 0){
            next_process = check;
            break;
        }
    }

    if(next_process == current_process){
        return;
    }

    __asm__ __volatile__(
        "sfence.vma\n"
        "csrw satp, %[satp]\n"
        "sfence.vma\n"
        "csrw sscratch, %[sscratch]\n"
        :
        : [satp] "r" (SATP_SV32 | ((uint32_t) next_process->page_table >> OFFSET_BITS)),
          [sscratch] "r" ((uint32_t) &next_process->stack[sizeof(next_process->stack)])
    );

    //dispatch process
    pcb_t *previous_process = current_process;
    current_process = next_process;
    switch_context(&previous_process->sp, &next_process->sp);
}