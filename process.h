#pragma once

#include <stdint.h>
#include <stddef.h>
#include "common.h"

#define PROCESS_MAX 32

#define PROCESS_UNUSED  0
#define PROCESS_USABLE  1

typedef struct process_control_block {
    int pid;
    int state;
    vaddr_t sp;
    uint8_t stack[8192];
} pcb_t;

extern pcb_t *idle_process;
extern pcb_t *current_process;

void switch_context(uint32_t *prev_sp, uint32_t *next_sp);
pcb_t *create_process(uintptr_t program_counter);
void yeild();