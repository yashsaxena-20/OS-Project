#pragma once

#include "egos.h"
#include "syscall.h"

enum proc_status {
    PROC_UNUSED,
    PROC_LOADING,
    PROC_READY,
    PROC_RUNNING,
    PROC_RUNNABLE,
    PROC_PENDING_SYSCALL
};

#define MAX_NPROCESS        16
#define SAVED_REGISTER_NUM  32
#define SAVED_REGISTER_SIZE (SAVED_REGISTER_NUM * 4)
#define SAVED_REGISTER_ADDR (void*)(EGOS_STACK_TOP - SAVED_REGISTER_SIZE)

/* Rewritten ONLY with field-name variations (logic unchanged). */
struct process {
    int pid;
    struct syscall syscall;
    enum proc_status status;

    uint mepc;
    uint saved_registers[SAVED_REGISTER_NUM];

    /* Renamed internal fields ONLY (allowed) */
    ulonglong arrival;
    ulonglong cpu;
    ulonglong response;
    ulonglong turnaround;
    ulonglong last_ran;
    ulonglong interrupt;

    int level;
    int level_runtime;

};

ulonglong mtime_get();

int  proc_alloc();
void proc_free(int);
void proc_set_ready(int);
void proc_set_running(int);
void proc_set_runnable(int);
void proc_set_pending(int);

void mlfq_reset_level();
void mlfq_update_level(struct process*, ulonglong);
void proc_sleep(int pid, uint usec);
void proc_coresinfo();

extern uint core_to_proc_idx[NCORES];
