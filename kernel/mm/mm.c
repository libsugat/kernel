#include <kernel/types.h>
#include <kdef.h>
#include <kernel/list.h>
#include <kernel/mm.h>
#include <kernel/interrupt.h>

#include <lib/kprint.h>

static struct mem_map mmap;

static UNUSED void dump_alloc_map() {
    kprintf("====== Max order: %d \n", MAX_ORDER);
    kprintf("====== Freelist ======\n");
    for (int i = 0; i < MAX_ORDER_ALLOC; i++) {
        struct dlist_node * curr = mmap.freelist[i].node.next;
        kprintf("Order %d freelist: ", i);
        while (curr != &mmap.freelist[i].node) {
            struct page_meta * c_page = CONTAINER_OF_CONST(curr, struct page_meta, freelist_node);
            size_t pfn = c_page - mmap.page_meta_arr;
            kprintf("%u ", pfn);
            curr = curr->next;
        }
        kputc('\n');
    }
}

void init_mm(struct boot_info_struct * boot_info) {
    arch_preprocess_memory_map(boot_info);
    arch_init_mem_map(boot_info, &mmap);
}

void* page_meta_to_start_addr(const struct page_meta * page) {
    if (!page) return NULL;
    uintptr_t pfn = page - mmap.page_meta_arr;
    return (void *)(pfn * PAGE_SIZE);
}


#define BUDDY_PFN(pfn, order)       (pfn) ^ ((size_t)1 << (order))
#define BUDDY_PAIR_BASE(pfn, order) (pfn) & ~((size_t)1 << (order))

struct page_meta* alloc_page_frame(uint8_t order) {
    if (order > MAX_ORDER) {
        kprintf("[alloc_page_frame] order > MAX_ORDER\n");
        return NULL;
    }

    uint8_t free_order = order;
    struct dlist_head * freepage_head = NULL;

    for (;free_order <= MAX_ORDER; free_order++) {
        freepage_head = &mmap.freelist[free_order];
        if (!dlist_is_empty(freepage_head)) {
            goto found_page_frame;
        }
    }

    kprintf("[alloc_page_frame] free_order >= MAX_ORDER, or no page of order %d available\n", order);
    return NULL; // Out of memory

found_page_frame:
    struct dlist_node *list_element = dlist_get(freepage_head);
    struct page_meta * freepage = CONTAINER_OF_CONST(list_element, struct page_meta, freelist_node);
    dlist_unlink(list_element);

    size_t pfn = freepage - mmap.page_meta_arr;

    // split till target order
    while (free_order > order) {
        free_order--;
        size_t buddy_pfn = BUDDY_PFN(pfn, free_order);
        
        if (buddy_pfn >= mmap.n_pages) break; // The buddy might be outside of the total available memory
        
        mmap.page_meta_arr[buddy_pfn].order = free_order;
        mmap.page_meta_arr[buddy_pfn].status = PAGE_STATUS_FREE;
        dlist_add(&mmap.freelist[free_order], &mmap.page_meta_arr[buddy_pfn].freelist_node);
    }

    // mark the final as used
    mmap.page_meta_arr[pfn].order = order;
    mmap.page_meta_arr[pfn].status = PAGE_STATUS_USED;
    mmap.page_meta_arr[pfn].ref_cnt = 1;

    return &mmap.page_meta_arr[pfn];
}

void free_page_frame(struct page_meta* page) {
    if (!page) return;

    size_t pfn = page - mmap.page_meta_arr;

    if (pfn >= mmap.n_pages) {
        kprintf("[page_free] pfn(%u) > total pages(%u)\n", pfn, mmap.n_pages);
        return;
    }
    if (mmap.page_meta_arr[pfn].status == PAGE_STATUS_FREE) {
        kprintf("[page_free] pfn(%u) already free; Potential Double free\n", pfn);
        return;
    }

    mmap.page_meta_arr[pfn].status = PAGE_STATUS_FREE;
    struct page_meta * curr_page = &mmap.page_meta_arr[pfn];

    uint8_t current_order = curr_page->order;

    while (current_order < MAX_ORDER) {
        size_t buddy_pfn = BUDDY_PFN(pfn, current_order);

        if (buddy_pfn >= mmap.n_pages) break; // Out of bound check

        struct page_meta * buddy = &mmap.page_meta_arr[buddy_pfn];
        if (buddy->status != PAGE_STATUS_FREE || buddy->order != current_order) {
            break;
        }

        // free buddy form freelist
        dlist_unlink(&buddy->freelist_node);
        buddy->order = 0;
        buddy->status = PAGE_STATUS_TRAILING;
        curr_page->order = 0;
        curr_page->status = PAGE_STATUS_TRAILING;
        
        pfn = BUDDY_PAIR_BASE(buddy_pfn, current_order);
        curr_page = &mmap.page_meta_arr[pfn];
        curr_page->order = ++current_order;
    }
    
    // put the current page to free list
    dlist_add(&mmap.freelist[current_order], &curr_page->freelist_node);
}
