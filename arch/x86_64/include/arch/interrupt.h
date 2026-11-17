#ifndef ARCH_IA32_INTERRUPT_H
#define ARCH_IA32_INTERRUPT_H

#ifndef __ASSEMBLER__

#include <kernel/types.h>
#include <kdef.h>

struct interrupt_frame {
    // Segment register
    uint64_t fs, gs;

    // General purpose registers
    reg_t rax, rbx, rcx, rdx, rsi, rdi, rbp,
        r8, r9, r10, r11, r12, r13, r14, r15;

    // Interrupt Info
    uint64_t vector_no;
    uint64_t error_code;

    // Hardware State
    uintptr_t rip;
    uint64_t cs;
    uint64_t rflags;

    reg_t rsp;
    uint64_t ss;
} PACKED;

static ALWAYS_INLINE void arch_enable_interrupts(void) {
    __asm__ __volatile__ ("sti");
}

static ALWAYS_INLINE void arch_disable_interrupts(void) {
    __asm__ __volatile__ ("cli");
}

static ALWAYS_INLINE void arch_wait_for_interrupt(void) {
    __asm__ __volatile__ ("hlt":::"memory");
}

#endif // __ASSEMBLER__
#endif // ARCH_IA32_INTERRUPT_H
