#pragma once
#include <stdint.h>
#include <stddef.h>
#include "common.h"

#define USER_BASE 0x1000000

#define PANIC(fmt, ...)                                                         \
    do{                                                                         \
        printf("PANIC: %s:%d: " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__);   \
        for(;;) {                                                               \
            __asm__ __volatile__("wfi\n");                                      \
        }                                                                       \
    }while(0)

#define SCAUSE_ECALL 8

/*
    SYSCALL NUMBERS
*/

#define SYS_PUTCHAR 1
#define SYS_GETCHAR 2
#define SYS_EXIT    3

typedef struct sbiret {
    long error;
    long value;
} sbiret_t;

sbiret_t sbi_call(long arg0, long arg1, long arg2,long arg3, long arg4, long arg5, long fid, long eid);

struct trap_frame {
    uint32_t ra;
    uint32_t gp;
    uint32_t tp;
    uint32_t t0;
    uint32_t t1;
    uint32_t t2;
    uint32_t t3;
    uint32_t t4;
    uint32_t t5;
    uint32_t t6;
    uint32_t a0;
    uint32_t a1;
    uint32_t a2;
    uint32_t a3;
    uint32_t a4;
    uint32_t a5;
    uint32_t a6;
    uint32_t a7;
    uint32_t s0;
    uint32_t s1;
    uint32_t s2;
    uint32_t s3;
    uint32_t s4;
    uint32_t s5;
    uint32_t s6;
    uint32_t s7;
    uint32_t s8;
    uint32_t s9;
    uint32_t s10;
    uint32_t s11;
    uint32_t sp;
} __attribute__((packed));

#define READ_CSR(reg)                                                          \
    ({                                                                         \
        unsigned long __tmp;                                                   \
        __asm__ __volatile__("csrr %0, " #reg : "=r"(__tmp));                  \
        __tmp;                                                                 \
    })

#define WRITE_CSR(reg, value)                                                  \
    do {                                                                       \
        uint32_t __tmp = (value);                                              \
        __asm__ __volatile__("csrw " #reg ", %0" ::"r"(__tmp));                \
    } while (0)

paddr_t alloc_pages(size_t n);

extern char __bss[], __bss_end[], __stack_top[];
extern char __free_ram[], __free_ram_end[];