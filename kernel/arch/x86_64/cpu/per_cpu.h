#ifndef RADISHOS_X86_64_PER_CPU_H
#define RADISHOS_X86_64_PER_CPU_H
#include <stdbool.h>
#include <stdint.h>
struct thread;
typedef struct {
    uint32_t cpu_id;
    uint32_t reserved;
    struct thread *current_thread;
    uint64_t scheduler_ticks;
    bool initialized;
} x86_per_cpu_t;
bool x86_per_cpu_init(void);
x86_per_cpu_t *x86_per_cpu_current(void);
void x86_per_cpu_set_current(struct thread *thread);
#endif
