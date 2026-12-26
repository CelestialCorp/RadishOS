#include "context.h"
extern void x86_context_switch(uintptr_t **old_rsp,uintptr_t *new_rsp);
void context_switch(uintptr_t **old_stack,uintptr_t *new_stack)
{
    if(old_stack!=0 && new_stack!=0) x86_context_switch(old_stack,new_stack);
}
