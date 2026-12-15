#ifndef _KERNEL_TYPES_H
#define _KERNEL_TYPES_H

#ifndef __ASSEMBLER__

#include <stdint.h>
#include <stdbool.h>
#include <kdef.h>
#include <arch/types.h>

typedef uint8_t   u8;
typedef uint16_t  u16;
typedef uint32_t  u32;
typedef uint64_t  u64;

typedef int8_t    s8;
typedef int16_t   s16;
typedef int32_t   s32;
typedef int64_t   s64;

typedef reg_t     virt_addr_t;
typedef reg_t     phys_addr_t;

/* --- domain specific types --- */
typedef u32             pid_t;       /* process id stays 32-bit everywhere */
typedef u64             offset_t;    /* file system offset stays 64-bit */

STATIC_ASSERT(sizeof(virt_addr_t) == sizeof(void *), "vaddr_t size mismatch with pointer width!");
STATIC_ASSERT(sizeof(u64) == 8, "u64 must be exactly 8 bytes!");

struct dlist_node {
    struct dlist_node *prev, *next;
};

struct dlist_head {
    struct dlist_node node;
};

#endif // __ASSEMBLER__
#endif 
