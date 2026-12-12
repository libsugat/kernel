.section .text

// from idt.c
.extern master_fault_handler
.extern reserved_intr_handler
.extern higher_irq_handler

// to idt.c
.globl isr_stub_list

// Lets define some macors 
// this x86 interrupt are tedious
#define DEFINE_ISR_NO_ERR(num) \
    .globl isr_##num;  \
    isr_wraper_##num: \
        pushq $0; \
        pushq $num; \
        jmp master_fault_isr_stub

#define DEFINE_ISR_ERR(num) \
    .globl isr_##num;  \
    isr_wraper_##num: \
        pushq $num; \
        jmp master_fault_isr_stub

// Outlier
#define DEFINE_ISR_COM_OUTL(num, handler) \
    .globl isr_##num;  \
    isr_wraper_##num: \
        pushq $0; \
        pushq $num; \
        jmp handler

.macro DEFINE_ISR_COM_GAS num, handler
    .globl isr_wraper_\num
    isr_wraper_\num:
        pushq $0
        pushq $\num
        jmp \handler
.endm

// this expects that the every handler being used has pushed value zero 
// if the interrupt does not pust an error value
.macro SAVE_UNSAVED_REGS
    pushq %r15
    pushq %r14
    pushq %r13
    pushq %r12
    pushq %r11
    pushq %r10
    pushq %r9
    pushq %r8
    pushq %rbp
    pushq %rdi
    pushq %rsi
    pushq %rdx  
    pushq %rcx
    pushq %rbx
    pushq %rax

.endm

.macro RESTORE_AFTER_STD_INTR

    popq %rax
    popq %rbx
    popq %rcx
    popq %rdx
    popq %rsi
    popq %rdi
    popq %rbp
    popq %r8
    popq %r9
    popq %r10
    popq %r11
    popq %r12
    popq %r13
    popq %r14
    popq %r15

    addq $16, %rsp // pop vector number
    // pop error code
.endm

.macro GENERATE_STUB handler_func
    SAVE_UNSAVED_REGS

    movq %rsp, %rdi     // System V abi
    cld                 // clear the direction flag
    call \handler_func

    RESTORE_AFTER_STD_INTR
    // pop rip
    // pop cs
    // pop rflags
    // pop rsp
    // pop ss
    iretq
.endm

master_fault_isr_stub:
    GENERATE_STUB master_fault_handler


// Future Proofing
// Interrupt that are reserved for future use
reserved_intr_stub:
    GENERATE_STUB reserved_intr_handler

higher_irq_stub:
   GENERATE_STUB higher_irq_handler


// The tedious work
// TODO: Later replace those with dedicated 
//       Handler for each fault
DEFINE_ISR_NO_ERR(0)
DEFINE_ISR_NO_ERR(1)
DEFINE_ISR_NO_ERR(2)
DEFINE_ISR_NO_ERR(3)
DEFINE_ISR_NO_ERR(4)
DEFINE_ISR_NO_ERR(5)
DEFINE_ISR_NO_ERR(6)
DEFINE_ISR_NO_ERR(7)
DEFINE_ISR_ERR(8)
DEFINE_ISR_NO_ERR(9)
DEFINE_ISR_ERR(10)
DEFINE_ISR_ERR(11)
DEFINE_ISR_ERR(12)
DEFINE_ISR_ERR(13)
DEFINE_ISR_ERR(14)
DEFINE_ISR_COM_OUTL(15, reserved_intr_stub)
DEFINE_ISR_NO_ERR(16)
DEFINE_ISR_ERR(17)
DEFINE_ISR_NO_ERR(18)
DEFINE_ISR_NO_ERR(19)
DEFINE_ISR_NO_ERR(20)
DEFINE_ISR_ERR(21)
DEFINE_ISR_COM_OUTL(22, reserved_intr_stub)
DEFINE_ISR_COM_OUTL(23, reserved_intr_stub)
DEFINE_ISR_COM_OUTL(24, reserved_intr_stub)
DEFINE_ISR_COM_OUTL(25, reserved_intr_stub)
DEFINE_ISR_COM_OUTL(26, reserved_intr_stub)
DEFINE_ISR_COM_OUTL(27, reserved_intr_stub)
DEFINE_ISR_COM_OUTL(28, reserved_intr_stub)
DEFINE_ISR_COM_OUTL(29, reserved_intr_stub)
DEFINE_ISR_COM_OUTL(30, reserved_intr_stub)
DEFINE_ISR_COM_OUTL(31, reserved_intr_stub)

.altmacro
.macro gen_higher_irq num
    DEFINE_ISR_COM_GAS \num, higher_irq_stub
.endm

.set i, 32
.rept 224
    gen_higher_irq %i
    .set i, i + 1
.endr
.macro emit_isr_entry num
    .quad isr_wraper_\num
.endm

isr_stub_list:
.set i, 0
.rept 256
    emit_isr_entry %i
    .set i, i + 1
.endr
.noaltmacro
