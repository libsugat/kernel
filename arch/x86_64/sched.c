#include <kdef.h>

#include <kernel/sched.h>
#include <kernel/mm.h>
#include <kernel/mem_symbols.h>
#include <kernel/interrupt.h>

void arch_init_sched(struct task_struct * idle) {
    uintptr_t stack = (uintptr_t)kstack_bottom;
    idle->kstack = (uint8_t *)stack;
}

// void task_trampoline(void (*entry)(void)) {
NORETURN void task_trampoline() {
    void (*entry)(void); 
    __asm__ __volatile__("movq %%r12, %0"
            : "=r"(entry));

    arch_enable_interrupts();

    if (entry) entry();

    for (;;) {
        arch_wait_for_interrupt();
    }
}

void _create_new_task(struct task_struct * new_task, void (*entry)(void), uint8_t *stack) {
    new_task->kstack = stack;
    reg_t * sp = (reg_t *)((uintptr_t)stack + PAGE_SIZE);

    *(--sp) = 0; // redundant safety
    *(--sp) = 0; // redundant safety
                 
    *(--sp) = (uintptr_t)task_trampoline;
    *(--sp) = 0x00000202; // flags
    *(--sp) = 0; // rbp
    *(--sp) = 0; // rbx
    *(--sp) = (uintptr_t) entry; // r12
    *(--sp) = 0; // r13
    *(--sp) = 0; // r14
    *(--sp) = 0; // r15
    new_task->rsp = (reg_t)sp;
}
