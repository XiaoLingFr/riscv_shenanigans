#include "kernel_utils.h"
#include "process.h"
#include <stddef.h>
#include <stdint.h>
#include "common.h"
#include "paging.h"
#include "disk.h"

extern char _binary_userland_shell_bin_start[], _binary_userland_shell_bin_size[];

pcb_t *idle_process;
pcb_t *current_process;

void handle_trap(struct trap_frame *f);
void kernel_entry(void);
paddr_t alloc_pages(size_t n);

paddr_t alloc_pages(size_t n){
    static paddr_t next_paddr = (paddr_t) __free_ram; //pointer persists
    if((size_t)((char *)__free_ram_end - (char *)next_paddr)/PAGE_SIZE < n){
        PANIC("Out of memory.");
    }
    paddr_t page_address = next_paddr;
    
    next_paddr = next_paddr + (n*PAGE_SIZE);

    memset((void *)page_address, 0, n * PAGE_SIZE);
    return page_address;
}

[[noreturn]]
void kernel_main(){
    //Kernel setup

    memset(__bss, '\0', (size_t)((uintptr_t)__bss_end - (uintptr_t)__bss));
    WRITE_CSR(stvec, (uint32_t) kernel_entry);
    virtio_blk_init();

    char buf[SECTOR_SIZE];
    read_write_disk(buf, 0, false /* read from the disk */);
    printf("first sector: %s\n", buf);

    strcpy(buf, "hello from kernel!!!\n");
    read_write_disk(buf, 0, true /* write to the disk */);

        //note: we should probably implement a dynamic reader instead of a fixed free ram size.
    
        //set something as idle process
    idle_process = create_process(NULL, 0);
    idle_process->pid = 0;
    current_process = idle_process;
    
    //start the shell
    create_process(_binary_userland_shell_bin_start, (size_t)_binary_userland_shell_bin_size); //note: userland is written here because objcpy uses the entire directory

    //kernel starts
    const char *s = "\n\nHello world!\n";
    puts(s);

    /* 
        paddr_t paddr0 = alloc_pages(2);
        paddr_t paddr1 = alloc_pages(1);
        printf("alloc_pages test: paddr0=%x\n", paddr0);
        printf("alloc_pages test: paddr1=%x\n", paddr1);
    */
    yeild();

    PANIC("No other processes???");
}

__attribute__((section(".text.boot")))
__attribute__((naked))
void boot(){
    __asm__ volatile (
        "mv sp, %[__stack_top]\n"
        "j kernel_main\n"
        :
        :   [__stack_top] "r" (__stack_top)
    );
}

void handle_syscall(struct trap_frame *f) {
    switch (f->a3) {
        case SYS_PUTCHAR:
            putchar(f->a0);
            break;
        case SYS_GETCHAR:
            while (1) {
                long ch = getchar();
                if (ch >= 0) {
                    f->a0 = ch;
                    break;
                }

                yield();
            }
            break;
        case SYS_EXIT:
            printf("Process %d exited with status: %x\n", current_process->pid, f->a1);
            current_process->state = PROCESS_EXITED;
            yeild();

            PANIC("Process cannot reach here.");
            break;
        default:
            PANIC("unexpected syscall a3=%x\n", f->a3);
    }
}

void handle_trap(struct trap_frame *f) {
    uint32_t scause = READ_CSR(scause);
    uint32_t stval = READ_CSR(stval);
    uint32_t user_pc = READ_CSR(sepc);

    switch(scause){
        case SCAUSE_ECALL:
            handle_syscall(f);
            user_pc += 4;
            break;
        default:
            printf("\n");
            printf("Return Address: %x\n", f->ra);
            printf("Global Pointer: %x\n", f->gp);
            printf("Thread Pointer: %x\n", f->tp);

            printf("Temporary Registers:\tT0: %x\tT1: %x\tT2: %x\tT3: %x\nTemporary Registers:\tT4: %x\tT5: %x\tT6: %x\t\n", f->t0, f->t1,f->t2,f->t3,f->t4,f->t5,f->t6);
            printf("Argument  Registers:\tA0: %x\tA1: %x\tA2: %x\tA3: %x\nArgument  Registers:\tA4: %x\tA5: %x\tA6: %x\tA7: %x\n", f->a0, f->a1,f->a2,f->a3,f->a4,f->a5,f->a6,f->a7);
            printf("Callee    Registers:\tS0: %x\tS1: %x\tS2: %x\tS3: %x\nCallee    Registers:\tS4: %x\tS5: %x\tS6: %x\tS7: %x\n", f->s0, f->s1,f->s2,f->s3,f->s4,f->s5,f->s6,f->s7);

            PANIC("unexpected trap scause=%x, stval=%x, program_counter=%x\n", scause, stval, user_pc);
            break;
    }
    WRITE_CSR(sepc, user_pc);
}

__attribute__((naked))
__attribute__((aligned(4)))
void kernel_entry(void) {
    __asm__ __volatile__(
        "csrrw sp, sscratch, sp\n"

        "addi sp, sp, -4 * 31\n" // Allocate space for the trap_frame struct
        "sw ra,  4 * 0(sp)\n"
        "sw gp,  4 * 1(sp)\n"
        "sw tp,  4 * 2(sp)\n"
        "sw t0,  4 * 3(sp)\n"
        "sw t1,  4 * 4(sp)\n"
        "sw t2,  4 * 5(sp)\n"
        "sw t3,  4 * 6(sp)\n"
        "sw t4,  4 * 7(sp)\n"
        "sw t5,  4 * 8(sp)\n"
        "sw t6,  4 * 9(sp)\n"
        "sw a0,  4 * 10(sp)\n"
        "sw a1,  4 * 11(sp)\n"
        "sw a2,  4 * 12(sp)\n"
        "sw a3,  4 * 13(sp)\n"
        "sw a4,  4 * 14(sp)\n"
        "sw a5,  4 * 15(sp)\n"
        "sw a6,  4 * 16(sp)\n"
        "sw a7,  4 * 17(sp)\n"
        "sw s0,  4 * 18(sp)\n"
        "sw s1,  4 * 19(sp)\n"
        "sw s2,  4 * 20(sp)\n"
        "sw s3,  4 * 21(sp)\n"
        "sw s4,  4 * 22(sp)\n"
        "sw s5,  4 * 23(sp)\n"
        "sw s6,  4 * 24(sp)\n"
        "sw s7,  4 * 25(sp)\n"
        "sw s8,  4 * 26(sp)\n"
        "sw s9,  4 * 27(sp)\n"
        "sw s10, 4 * 28(sp)\n"
        "sw s11, 4 * 29(sp)\n"

        // Retrieve and save the sp at the time of exception.
        "csrr a0, sscratch\n"
        "sw a0,  4 * 30(sp)\n"

        // Reset the kernel stack.
        "addi a0, sp, 4 * 31\n"
        "csrw sscratch, a0\n"

        "mv a0, sp\n"
        "call handle_trap\n"

        "lw ra,  4 * 0(sp)\n"
        "lw gp,  4 * 1(sp)\n"
        "lw tp,  4 * 2(sp)\n"
        "lw t0,  4 * 3(sp)\n"
        "lw t1,  4 * 4(sp)\n"
        "lw t2,  4 * 5(sp)\n"
        "lw t3,  4 * 6(sp)\n"
        "lw t4,  4 * 7(sp)\n"
        "lw t5,  4 * 8(sp)\n"
        "lw t6,  4 * 9(sp)\n"
        "lw a0,  4 * 10(sp)\n"
        "lw a1,  4 * 11(sp)\n"
        "lw a2,  4 * 12(sp)\n"
        "lw a3,  4 * 13(sp)\n"
        "lw a4,  4 * 14(sp)\n"
        "lw a5,  4 * 15(sp)\n"
        "lw a6,  4 * 16(sp)\n"
        "lw a7,  4 * 17(sp)\n"
        "lw s0,  4 * 18(sp)\n"
        "lw s1,  4 * 19(sp)\n"
        "lw s2,  4 * 20(sp)\n"
        "lw s3,  4 * 21(sp)\n"
        "lw s4,  4 * 22(sp)\n"
        "lw s5,  4 * 23(sp)\n"
        "lw s6,  4 * 24(sp)\n"
        "lw s7,  4 * 25(sp)\n"
        "lw s8,  4 * 26(sp)\n"
        "lw s9,  4 * 27(sp)\n"
        "lw s10, 4 * 28(sp)\n"
        "lw s11, 4 * 29(sp)\n"
        "lw sp,  4 * 30(sp)\n"
        "sret\n"
    );
}