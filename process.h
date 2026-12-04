#pragma once

#include <stdint.h>
#include <stddef.h>
#include "common.h"
#include "paging.h"
#include "disk.h"

#define PROCESS_MAX 256

#define PROCESS_UNUSED  0
#define PROCESS_USABLE  1
#define PROCESS_EXITED  2

#define PROCESS_STACK_SIZE 8192

#define SSTATUS_SPIE (1 << 5)

extern char __kernel_base[];

typedef struct process_control_block {
    int pid;
    int state;
    vaddr_t sp;
    uint32_t *page_table;
    uint8_t stack[PROCESS_STACK_SIZE];
} pcb_t;

extern pcb_t *idle_process;
extern pcb_t *current_process;

void switch_context(uint32_t *prev_sp, uint32_t *next_sp);
pcb_t *create_process(const void *image, size_t image_size);
void yeild();