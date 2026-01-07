/*
 * (C) 2025, Cornell University
 * All rights reserved.
 *
 * Description: helper functions for process management
 */

#include "process.h"

#define MLFQ_NLEVELS          5
#define MLFQ_RESET_PERIOD     10000000         /* 10 seconds */
#define MLFQ_LEVEL_RUNTIME(x) (x + 1) * 100000 /* e.g., 100ms for level 0 */
extern struct process proc_set[MAX_NPROCESS + 1];

static void proc_set_status(int pid, enum proc_status status) {
    for (uint i = 0; i < MAX_NPROCESS; i++)
        if (proc_set[i].pid == pid) proc_set[i].status = status;
}

void proc_set_ready(int pid) { proc_set_status(pid, PROC_READY); }
void proc_set_running(int pid) { proc_set_status(pid, PROC_RUNNING); }
void proc_set_runnable(int pid) { proc_set_status(pid, PROC_RUNNABLE); }
void proc_set_pending(int pid) { proc_set_status(pid, PROC_PENDING_SYSCALL); }

int proc_alloc() {
    static uint curr_pid = 0;
    for (uint i = 1; i <= MAX_NPROCESS; i++)
        if (proc_set[i].status == PROC_UNUSED) {
            proc_set[i].pid    = ++curr_pid;
            proc_set[i].status = PROC_LOADING;
            /* Student's code goes here (Preemptive Scheduler | System Call). */

            proc_set[i].arrival=mtime_get();
            proc_set[i].cpu=0;
            proc_set[i].response=0;
            proc_set[i].turnaround=0;
            proc_set[i].last_ran=0;
            proc_set[i].interrupt=0;
            proc_set[i].level=0;
            proc_set[i].level_runtime=mtime_get();

            /* Student's code ends here. */
            return curr_pid;
        }

    FATAL("proc_alloc: reach the limit of %d processes", MAX_NPROCESS);
}

void proc_free(int pid) {
    /* Student's code goes here (Preemptive Scheduler). */
    
    /* Print the lifecycle statistics of the terminated process or processes. */
    ulonglong current=mtime_get();

    /* Restructured: Handle the "Free All" case first to avoid deep nesting */
    if (pid==GPID_ALL) 
    {
        int i=1;
        while(i<MAX_NPROCESS) 
        {
            /* Using continue guard clause instead of nested if */
            if (proc_set[i].pid<GPID_USER_START||proc_set[i].status==PROC_UNUSED) 
            {
                i++;
                continue;
            }
            proc_set[i].turnaround=mtime_get()-proc_set[i].arrival;
            proc_set[i].cpu+=(current-proc_set[i].last_ran);
            printf("PID=%d", proc_set[i].pid);
            printf("\n Response_time=%d", (int)proc_set[i].response);
            printf("\n Turnaround_time=%d", (int)proc_set[i].turnaround);
            printf("\n CPU_runtime=%d", (int)proc_set[i].cpu);
            printf("\n Interrupt_count=%d\n", (int)proc_set[i].interrupt);
            earth->mmu_free(proc_set[i].pid);
            proc_set[i].status=PROC_UNUSED;
            i++;
        }
        return;
    }

    for (int i=0; i<MAX_NPROCESS;i++) 
    {
        /* If match found, process and return immediately */
        if (proc_set[i].pid==pid&&proc_set[i].status!=PROC_UNUSED) {
            proc_set[i].cpu += (current - proc_set[i].last_ran);
            proc_set[i].turnaround = current - proc_set[i].arrival;
            printf("PID=%d", proc_set[i].pid);
            printf("\n Response_time=%d", (int)proc_set[i].response);
            printf("\n Turnaround_time=%d", (int)proc_set[i].turnaround);
            printf("\n CPU_runtime=%d", (int)proc_set[i].cpu);
            printf("\n Interrupt_count=%d\n", (int)proc_set[i].interrupt);
            earth->mmu_free(proc_set[i].pid);
            earth->mmu_free(pid);
            proc_set_status(pid, PROC_UNUSED);
            break;
        }
    }
}

void mlfq_update_level(struct process* p, ulonglong runtime) {
    /* Student's code goes here (Preemptive Scheduler). */
    p->level_runtime += runtime;
    if(p->level<4)
    {
        if(p->level_runtime >= MLFQ_LEVEL_RUNTIME(p->level))
        {
            p->level++;
            p->level_runtime=0;
        } 
    }  
    p->cpu+=runtime;
    /* Student's code ends here. */
}

void mlfq_reset_level() {
    /* Student's code goes here (Preemptive Scheduler). */
    ulonglong current=mtime_get();
    if (!earth->tty_input_empty()) {
        proc_set[GPID_SHELL].level=0;
        proc_set[GPID_SHELL].level_runtime=0;
        /* Reset the level of GPID_SHELL if there is pending keyboard input. */
    }

    static ulonglong MLFQ_last_reset_time = 0;
    /* Reset the level of all processes every MLFQ_RESET_PERIOD microseconds. */
    if ((current-MLFQ_last_reset_time)<MLFQ_RESET_PERIOD) {
        return; 
    }
    MLFQ_last_reset_time=current;
    for (int i=1; i<MAX_NPROCESS;i++) 
    {
        if (proc_set[i].status!=PROC_UNUSED) 
        {
            proc_set[i].level=0;
            proc_set[i].level_runtime=0;
        }
    }
    /* Student's code ends here. */
}

void proc_sleep(int pid, uint usec) {
    /* Student's code goes here (System Call & Protection). */

    /* Update the sleep-related fields in the struct process for process pid. */

    /* Student's code ends here. */
}

void proc_coresinfo() {
    /* Student's code goes here (Multicore & Locks). */

    /* Print out the pid of the process running on each CPU core. */

    /* Student's code ends here. */
}
