#include <arch/init.h>

#include <kernel/boot_info.h>
#include <kernel/interrupt.h>
#include <kernel/tty.h>
#include <kernel/mm.h>
#include <kernel/sched.h>

#include <lib/kprint.h>

void task_A(void);
void task_B(void);
extern void *page_meta_to_start_addr(struct page_meta *);

__attribute__((__noreturn__)) 
void kernel_start(
    reg_t UNUSED bootloader_signature,
    struct boot_info_struct *boot_info_ptr
) 
{
    cpu_init_early();
    tty_init();

    kprintf("Hello here I am kernel, Thanks Bootloader...\n\n");
    kputs("Initializing OS...\n");

    // arch_disable_interrupts();
    // arch_wait_for_interrupt();
    kprintf("E820 ptr: %x\n", boot_info_ptr->e820_table);
    kprintf("E820 cnt: %x\n", boot_info_ptr->e820_entries);
    kprintf("rsdp ptr: %x\n", boot_info_ptr->rsdp_ptr_struct);

    arch_hardware_init(boot_info_ptr);
    initialize_interrupts();
    init_mm(boot_info_ptr); // Not ready yet
    init_sched();
    kputs("OS Initialization Successful...\n\n");

    // remove this asap
    struct page_meta * task_a_stack = alloc_page_frame(0);
    struct page_meta * task_b_stack = alloc_page_frame(0);
    uintptr_t addr_a = (uintptr_t) page_meta_to_start_addr(task_a_stack);
    uintptr_t addr_b = (uintptr_t) page_meta_to_start_addr(task_b_stack);
    kprintf("addr_a: %x b: %x\n", addr_a, addr_b);
    create_new_task(&task_A, page_meta_to_start_addr(task_a_stack));
    create_new_task(&task_B, page_meta_to_start_addr(task_b_stack));

    kputs("Good Night...\n");
    arch_enable_interrupts();
    sched(); // Not ready yet
    for (;;) {
        kprintf("IDLE TASK\n");
        arch_wait_for_interrupt();
    }
}

void task_A(void) {
    for (;;) {
        kprintf("SUGAT\n");
    }
}

void task_B(void) {
    for (;;) {
        kprintf("BAGDE\n");
    }
}
