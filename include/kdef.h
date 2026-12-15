#ifndef KDEF_H
#define KDEF_H

#ifndef __ASSEMBLER__

#include <stddef.h>

// Static compiler checks
#define STATIC_ASSERT(cond, msg) _Static_assert((cond), msg)

#define PACKED          __attribute__((__packed__))
#define UNUSED          __attribute__((__unused__))
#define ALIGNED(x)      __attribute__((aligned(x)))
#define NORETURN        __attribute__((__noreturn__))
#define ALWAYS_INLINE   inline __attribute__((__always_inline__))

#define SECTION(sec)    __attribute__((section(sec)))

#define OFFSET_OF(type, member) offsetof(type, member)

#ifndef typeof
#define typeof __typeof__
#endif

#define __same_type(a, b) __builtin_types_compatible_p(typeof(a), typeof(b))
#define typeof_member(T, m) typeof(((T *)0)->m)

#if defined(__GNUC__) || defined(__clang__)
#   define LIKELY(x)   __builtin_expect(!!(x), 1)
#   define UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#   define LIKELY(x)   (x)
#   define UNLIKELY(x) (x)
#endif

#define CONTAINER_OF(ptr, container_type, member) ({ \
        STATIC_ASSERT(__same_type(*ptr, typeof_member(container_type, member)) || \
            __same_type(*(ptr), void), "pointer type mismatch in CONTAINER_OF"); \
            ((container_type *)(  (char *)(ptr) - OFFSET_OF(container_type, member)  )); \
        })

#define CONTAINER_OF_CONST(ptr, type, member)                               \
    _Generic(ptr,                                                           \
        const typeof(*(ptr)) *: ((const type *)CONTAINER_OF(ptr, type, member)), \
        default:                ((type *)CONTAINER_OF(ptr, type, member))   \
    )

// Critical memory access barrier
#define BARRIER()       __asm__ __volatile__("" ::: "memory")

#if defined(__has_builtin) && __has_builtin(__builtin_align_up)
#   define ALIGN_UP(value, align)   __builtin_align_up(value, align)
#   define ALIGN_DOWN(value, align) __builtin_align_down(value, align)
#   define IS_ALIGNED(value, align) __builtin_is_aligned(value, align)
#else
    /* Fallback for GCC, MSVC, etc. (align must be a power of two) */
#   define ALIGN_DOWN(val, align) \
        ((__typeof__(val))((uintptr_t)(val) & ~((uintptr_t)(align) - 1)))

#   define ALIGN_UP(val, align) \
        ((__typeof__(val))(((uintptr_t)(val) + ((uintptr_t)(align) - 1)) & ~((uintptr_t)(align) - 1)))

#   define IS_ALIGNED(val, align) \
        (((uintptr_t)(val) & ((uintptr_t)(align) - 1)) == 0)
#endif

#endif // __ASSEMBLER__
#endif // KDEF_H
