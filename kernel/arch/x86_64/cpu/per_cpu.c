#include "per_cpu.h"
static x86_per_cpu_t bootstrap_cpu;
bool x86_per_cpu_init(void)
{
    bootstrap_cpu=(x86_per_cpu_t){0};
    bootstrap_cpu.cpu_id=0;
    bootstrap_cpu.initialized=true;
    return true;
}
x86_per_cpu_t *x86_per_cpu_current(void)
{
    return bootstrap_cpu.initialized?&bootstrap_cpu:0;
}
void x86_per_cpu_set_current(struct thread *thread)
{
    if(bootstrap_cpu.initialized) bootstrap_cpu.current_thread=thread;
}
