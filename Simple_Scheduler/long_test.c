#include <stdio.h>
#include "dummy_main.h"

int main(int argc, char **argv) {
    // Using 'volatile' tells the compiler not to optimize away this variable,
    // ensuring the loop's computation is actually performed.
    volatile unsigned long long sum = 0;

    printf("Job with PID %d has started its long computation.\n", getpid());

    
    for (unsigned long long i = 0; i < 2000000000ULL; i++) {
        sum += i;
    }
    for (unsigned long long i = 0; i < 2000000000ULL; i++) {
        sum += i;
    }
    for (unsigned long long i = 0; i < 2000000000ULL; i++) {
        sum += i;
    }
    for (unsigned long long i = 0; i < 2000000000ULL; i++) {
        sum += i;
    }
    for (unsigned long long i = 0; i < 2000000000ULL; i++) {
        sum += i;
    }

    // This part of the code will likely not be reached during a short test,
    // as the job will be terminated by the shell's exit signal first.
    printf("Job with PID %d finished its computation (unlikely to be seen).\n", getpid());
    
    return 0;
}