#include <fxos/mm.h>
#include <fxos/bootmm.h>

/*
 * This is a frame manager.
 * Not an allocator!
 */

static struct frame *frames;
static size_t frames_count;

int init_frames(size_t count)
{
    frames = bootmm_alloc(count * sizeof(struct frame), 8);
    frames_count = count;
    return 0;
}

struct frame *pfn_to_frame(pfn_t pfn)
{
    return &frames[pfn];
}

pfn_t frame_to_pfn(struct frame *frame)
{
    return frame - frames;
}

size_t get_frames_count(void)
{
    return frames_count;
}

paddr_t frame_to_addr(struct frame *frame)
{
    return (frame - frames) << PAGE_SHIFT;
}

struct frame *addr_to_frame(paddr_t addr)
{
    return &frames[addr >> PAGE_SHIFT];
}
