#include <asm/msr.h>
#include <asm/msr-index.h>

#include <arch/idt.h>
#include <arch/apic.h>

#include <kernel/interrupt.h>
#include <kernel/bits.h>
#include <kernel/sched.h>
#include <lib/kprint.h>

#include <arch/apic.h>

idt_t idt_table;      // to entry.S
struct idtr idt_desc = {
    .size = sizeof(idt_t) - 1,
    .offset = (uintptr_t)&idt_table,
}; // to entry.S

// extern struct local_irqc_ops lapic_ops; // apic.c

// isr_stub.s
extern void (*isr_stub_list[256])(void); // Do not touch

void initialize_interrupts(void) {
    int i = 0;
    for (; i < 32; i++) {
        set_trap_gate(&idt_table, i, isr_stub_list[i]);
    }
    set_int_gate(&idt_table, 2, isr_stub_list[2]); // NMI external interrupt
    set_int_gate(&idt_table, 8, isr_stub_list[8]); // Double fault : Later solve it with TSS
    for (; i < 256; i++) {
        set_int_gate(&idt_table, i, isr_stub_list[i]);
    }
    // Load the idtr
    __asm__ __volatile__("lidt %0\n"::"m"(idt_desc));


    reg_t rax=0, rbx=0, rcx=0, rdx = 0;
    __asm__ __volatile__(
        "cpuid\n\t"
        : "=a"(rax), "=b"(rbx), "=c"(rcx), "=d"(rdx)
        : "a"(1), "c"(0)
    );
    kprintf("CPUID leaf 1: %x %x %x %x\n", rax, rbx, rcx, rdx);

    if (!FIELD_GET(rdx, BIT(9))) {
        kputs("APIC NOT AVAILABLE..\n");
        arch_disable_interrupts();
        arch_wait_for_interrupt();
    }
    if (FIELD_GET(rcx, BIT(21))) {
        kputs("x2APIC supported\n");
    }

    /*

    if (!lapic_ops.init) {
        arch_disable_interrupts();
        arch_wait_for_interrupt();
    }
    lapic_ops.init();

    // This is for timer
    volatile struct lapic_mmio* lapic_mmio_ptr = get_lapic_mmio_ptr();
    lapic_mmio_ptr->timer_div_config.val = 0x3;       // 1. Set the Divide Configuration Register (e.g., divide by 16)

    // 2. Set the LVT Timer Register: Periodic Mode (bit 17) + Vector 32
    uint32_t timer_lvt = lapic_mmio_ptr->lvt_timer.val;
    FIELD_ASSIGN(timer_lvt, APIC_LVT_VECTOR_MASK,       0x20);                     // Set vector to 32 
    FIELD_ASSIGN(timer_lvt, APIC_LVT_TIMER_MODE_MASK,   APIC_TIMER_MODE_PERIODIC); // timer mode periodic
    FIELD_ASSIGN(timer_lvt, APIC_LVT_MASKED_MASK,       APIC_MASKING_UNMASKED);    // unmask the interrupt
    lapic_mmio_ptr->lvt_timer.val = timer_lvt;
    lapic_mmio_ptr->timer_init_count.val = 10000000;  // 3. Set initial count to start the ticks

    // Hardcoded I/O APIC Registers for QEMU
    // Glue for keyboard
    struct io_apic apic = {
        .phy_base = 0xFEC00000,
        .id = 0,
        .gsi_base = 0
    };
    write_io_apic(&apic, 0x13, 0x00); // Destination: CPU LAPIC ID 0
    write_io_apic(&apic, 0x12, 0x21); // Vector 0x21, Unmasked, Physical, Fixed
     */
}


void higher_irq_handler(struct interrupt_frame * intr_frame) {
    if (intr_frame->vector_no == 0xFF) {
        kputs("Spurious Interrupt...\n");
        return; // Return immediately WITHOUT sending EOI
    }

    /*
    lapic_ops.eoi(intr_frame->vector_no);
    // Glue code, i dont want vga to clutter now
    // Hence do not show timer
    if (intr_frame->vector_no == 32) {
        sched();
    }
    else {
        kprintf("hardware irq: %u\n", intr_frame->vector_no);
    }
    */
}


void master_fault_handler(struct interrupt_frame * intr_frame) {
    kprintf("Interrupt: %x; Error Code: %x; Flags: %x\n", 
            intr_frame->vector_no,
            intr_frame->error_code,
            intr_frame->rflags
           );

    switch (intr_frame->vector_no) {
        case 0x0E:
            kputs("==========================\n");
            kputs(" Page fault\n");
            kputs("==========================\n");
            uintptr_t addr;
            __asm__ __volatile__("movq %%cr2, %0"
                    :"=r"(addr)
                    :: "memory");
            kprintf("Address : %x\n", addr);
            arch_wait_for_interrupt();
            break;
        case 0x0D:
            kputs("==========================\n");
            kputs(" General Protection Fault\n");
            kputs("==========================\n");
            arch_wait_for_interrupt();
            break;
        default: ;
    };


}
void reserved_intr_handler(struct interrupt_frame* intr_frame) {
    kprintf("Panic : Reserved Interrupt Occurred!..\n");
    kprintf("\n--- INTERRUPT FRAME DUMP ---\n");

    // Segment Registers
    // kprintf("fs:  0x%x  gs: 0x%x\n", intr_frame->fs, intr_frame->gs);
    // kprintf("----------------------------\n");

    // General Purpose Registers
    kprintf("rax: 0x%x  rbx: 0x%x\n", intr_frame->rax, intr_frame->rbx);
    kprintf("rcx: 0x%x  rdx: 0x%x\n", intr_frame->rcx, intr_frame->rdx);
    kprintf("rsi: 0x%x  rdi: 0x%x\n", intr_frame->rsi, intr_frame->rdi);
    kprintf("rbp: 0x%x  r8 : 0x%x\n", intr_frame->rbp, intr_frame->r8);
    kprintf("r9 : 0x%x  r10: 0x%x\n", intr_frame->r9, intr_frame->r10);
    kprintf("r11: 0x%x  r12: 0x%x\n", intr_frame->r11, intr_frame->r12);
    kprintf("r13: 0x%x  r14: 0x%x\n", intr_frame->r13, intr_frame->r14);
    kprintf("r15: 0x%x\n", intr_frame->r15);
    kprintf("----------------------------\n");

    // Interrupt Info
    kprintf("vec: 0x%x\n", intr_frame->vector_no);
    kprintf("err: 0x%x\n", intr_frame->error_code);
    kprintf("----------------------------\n");

    // Hardware State
    kprintf("rfl: 0x%x\n", intr_frame->rflags);
    kprintf("rip: 0x%x\n", intr_frame->rip);
    kprintf("cs:  0x%x\n", intr_frame->cs);
    kprintf("----------------------------\n");
    kprintf("rsp: 0x%x\n", intr_frame->rsp);
    kprintf("ss:  0x%x\n", intr_frame->ss);
    kprintf("----------------------------\n\n");

    arch_wait_for_interrupt();
}

