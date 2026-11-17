#ifndef ARCH_IA32_IDT_H
#define ARCH_IA32_IDT_H

#include <kernel/types.h>
#include <kdef.h>

// Defining type attribute values
#define IDT_ATTR_PRESENT      0x80 // 1000 0000

#define IDT_ATTR_RING0        0x00 // 0000 0000
#define IDT_ATTR_RING3        0x60 // 0110 0000

#define IDT_ATTR_INT_GATE     0x0E // 0000 1110
#define IDT_ATTR_TRAP_GATE    0x0F // 0000 1111

// TODO: UPDATE to x86_64
struct idt_gate {
    uint16_t offset_0_15;
    uint16_t segment_selector;
    uint8_t  ist_res;
    uint8_t  type_attributes;   
    uint16_t offset_16_31;
    uint32_t offset_32_63;
    uint32_t zero; // Reserved
} PACKED;

typedef struct {
    struct idt_gate entries[256];
} idt_t;

union idt_gate_union {
    struct idt_gate idt_entry;
    uint64_t raw_qwords[2];
};

struct idtr {
    uint16_t size;
    uintptr_t offset;
} PACKED;

STATIC_ASSERT(sizeof(struct idt_gate) == 64/4, "idt_gate struct has incorrect size (must be 8 bytes)!");
STATIC_ASSERT(sizeof(struct idtr) == 10, "idtr struct has incorrect size (must be 6 bytes)!");
STATIC_ASSERT(sizeof(idt_t) == sizeof(struct idt_gate) * 256, "idt_tr should have 256 entries!");

static ALWAYS_INLINE void set_gate(
    idt_t * idt, 
    uint8_t n, 
    const uint8_t gate_type_attr, 
    const uint8_t dpl_attr, 
    void (*handler) (void)
)
{
    union idt_gate_union * gate_union = (union idt_gate_union *) &idt->entries[n];
    union idt_gate_union new_gate;
    new_gate.idt_entry.ist_res = 0;
    new_gate.idt_entry.offset_0_15  = (uint16_t) ((uintptr_t)handler & 0xFFFF);
    new_gate.idt_entry.offset_16_31 = (uint16_t) (((uintptr_t)handler >> 16) & 0xFFFF);
    new_gate.idt_entry.offset_32_63 = (uint32_t) (((uintptr_t)handler >> 32) & 0xFFFFFFFF);
    new_gate.idt_entry.segment_selector = 0x08;
    new_gate.idt_entry.type_attributes = gate_type_attr | dpl_attr | IDT_ATTR_PRESENT;

    // Not interested in atomics right now
    // Lets do it as fast as possible so that interrupt doesnt fire up
    __asm__ __volatile__(
            "movq %2, %0\n\t" 
            "movq %3, %1"
            :"=m" (gate_union->raw_qwords[0]),
             "=m" (gate_union->raw_qwords[1])
            :"r" (new_gate.raw_qwords[0]),
             "r" (new_gate.raw_qwords[1])
            :"memory"
        );
}

#define set_int_gate(idt, n, handler) \
    set_gate(idt, n, IDT_ATTR_INT_GATE, IDT_ATTR_RING0, handler)

#define set_trap_gate(idt, n, handler) \
    set_gate(idt, n, IDT_ATTR_TRAP_GATE, IDT_ATTR_RING0, handler)

#define set_system_gate(idt, n, handler) \
    set_gate(idt, n, IDT_ATTR_TRAP_GATE, IDT_ATTR_RING3, handler)

#endif // ARC_IA32_IDT_H
