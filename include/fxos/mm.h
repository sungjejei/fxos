#ifndef FXOS_MM_H
#define FXOS_MM_H

#include <fxos/types.h>

extern uint8_t _KERNEL_DIRECT_BASE, _KERNEL_IMAGE_BASE, _KERNEL_IMAGE_PHYS_START, _KERNEL_IMAGE_PHYS_END;

static inline uintptr_t __forceinline KERNEL_DIRECT_MAP_BASE(void)
{
    uintptr_t addr;
    __asm__ volatile ("movabs %1, %0":"=r"(addr):"i"(&_KERNEL_DIRECT_BASE));
    return addr;
}

static inline uintptr_t __forceinline KERNEL_IMAGE_MAP_BASE(void)
{
    uintptr_t addr;
    __asm__ volatile ("movabs %1, %0":"=r"(addr):"i"(&_KERNEL_DIRECT_BASE));
    return addr;
}

static inline uintptr_t __forceinline KERNEL_IMAGE_PHYS_START(void)
{
    uintptr_t addr;
    __asm__ volatile ("movabs %1, %0":"=r"(addr):"i"(&_KERNEL_IMAGE_PHYS_START));
    return addr;
}

static inline uintptr_t __forceinline KERNEL_IMAGE_PHYS_END(void)
{
    uintptr_t addr;
    __asm__ volatile ("movabs %1, %0":"=r"(addr):"i"(&_KERNEL_IMAGE_PHYS_END));
    return addr;
}

#define PAGE_SIZE (0x1000)
#define PAGE_SHIFT (12)
#define PAGE_MASK (~(PAGE_SIZE - 1))

#define INVALID_ADDRESS (uintptr_t)(-1)

typedef uintptr_t paddr_t, vaddr_t;
typedef uintptr_t pfn_t;

#define FRAME_RESERVED 0x0001
#define FRAME_BAD 0x0002
#define FRAME_BUDDY_HEAD 0x0004 /* A frame managed by buddy allocator */
#define FRAME_SLAB 0x0008 /* A frame managed by slab allocator */
#define BUDDY_MAX_ORDER 11

struct slab {
    struct frame *next;
    uint64_t bitmap;
    unsigned int len;
    unsigned int count;
};

struct buddy_head {
    struct frame *next;
    int order;
    int refcount;
};

struct frame {
    struct buddy_head buddy; // This field is only vaild on a buddy header frame.
    struct slab slab;
    unsigned short flags;
};

struct multiboot2_mmap;
int mm_init(struct multiboot2_mmap *mmap);

int init_frames(size_t count);
struct frame *pfn_to_frame(pfn_t pfn);
size_t get_frames_count(void);
paddr_t frame_to_addr(struct frame *frame);
struct frame *addr_to_frame(paddr_t addr);
pfn_t frame_to_pfn(struct frame *frame);
int init_buddy(pfn_t pfn, size_t count);
struct frame *alloc_frames(int order);
void free_frame(struct frame *frame);
void *kmalloc(size_t);
void kfree(void *);

static inline struct frame *alloc_frame(void) {
    return alloc_frames(0);
}

#endif
