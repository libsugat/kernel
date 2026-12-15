#ifndef _KERNEL_LIST_H
#define _KERNEL_LIST_H

#ifndef __ASSEMBLER__

#include <lib/kprint.h>

#include <kernel/types.h>

static ALWAYS_INLINE void dlist_init_head(struct dlist_head *head) {
    struct dlist_node* node = &head->node;
    node->next = node;
    node->prev = node;
}

static ALWAYS_INLINE bool dlist_is_empty(struct dlist_head *head) {
    return head->node.next == &head->node;
}

static inline void dlist_unlink(struct dlist_node *node) {
    if (UNLIKELY(!node)) {
        kprintf("Error dlist_unlink\n");
        return;
    }

    node->next->prev = node->prev;
    node->prev->next = node->next;

    node->next = NULL;
    node->prev = NULL;
}

static inline void dlist_insert_next(struct dlist_node *head, 
        struct dlist_node *node) {
    if (UNLIKELY(!head || !node)) {
        kprintf("Error dlist_insert_next\n");
        return;
    }

    node->next = head->next;
    node->prev = head;

    node->next->prev = node;
    head->next = node;
}

static inline void dlist_add(struct dlist_head *head,
        struct dlist_node *node) {
    if (UNLIKELY(!head)) {
        kprintf("Error dlist_add\n");
        return;
    }
    dlist_insert_next(&head->node, node);
}

// Assumption dlist is not empty
static inline struct dlist_node * dlist_get(struct dlist_head *head) {
    return head->node.next;
}

#endif // __ASSEMBLER__
#endif // _KERNEL_LIST_H
