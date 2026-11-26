#include <fxos/mm.h>
#include <fxos/kernel.h>

static struct frame *freelist[BUDDY_MAX_ORDER + 1];

static int max_order(pfn_t pfn, size_t count)
{
    int order;

    for (order = BUDDY_MAX_ORDER; order > 0; order--) {
        if (pfn & ((1ULL << order) - 1))
            continue;
        else if ((1ULL << order) > count)
            continue;
        else
            break;
    }

    return order;
}

static pfn_t calc_buddy(pfn_t pfn, int order)
{
    return pfn ^ (1ULL << order);
}

static struct frame *get_buddy(struct frame *frame)
{
    return pfn_to_frame(calc_buddy(frame_to_pfn(frame), frame->buddy.order));
}

/*
 * Adds specified frames to buddy free list.
 */
int init_buddy(pfn_t pfn, size_t count)
{
    while (count > 0) {
        struct frame *frame = pfn_to_frame(pfn);
        int order = max_order(pfn, count);

        frame->buddy.order = order;
        frame->buddy.next = freelist[order];
        frame->flags |= FRAME_BUDDY_HEAD;
        freelist[order] = frame;

        pfn += 1ULL << order;
        count -= 1ULL << order;
    }

    return 0;
}

static void insert(struct frame *frame)
{
    frame->buddy.next = freelist[frame->buddy.order];
    freelist[frame->buddy.order] = frame;
}

static void remove(struct frame *frame)
{
    struct frame *cur = freelist[frame->buddy.order];
    struct frame *prev = NULL;

    while (cur != NULL && cur != frame) {
        prev = cur;
        cur = cur->buddy.next;
    }

    if (cur == NULL)
        panic("buddy allocator corrupted");

    if (prev != NULL)
        prev->buddy.next = cur->buddy.next;
    else
        freelist[cur->buddy.order] = cur->buddy.next;

    cur->buddy.next = NULL;
}

/*
 * Merges the buddy frames and returns the buddy block's head frame.
 */
static struct frame *merge(struct frame *frame)
{
    /*
     * Get the buddy frames
     */

    struct frame *buddy = get_buddy(frame);

    if (frame > buddy) {
        struct frame *tmp = frame;
        frame = buddy;
        buddy = tmp;
    }

    /*
     * Check if the frames are able to be merged
     */

    if (!(frame->flags & FRAME_BUDDY_HEAD && buddy->flags & FRAME_BUDDY_HEAD) || /* Each frames are block heads */
        frame->buddy.refcount != 0 || buddy->buddy.refcount != 0 || /* Each frames are free */
        frame->buddy.order != buddy->buddy.order || /* Each frames' orders are same */
        frame->buddy.order >= BUDDY_MAX_ORDER) /* The frame's order is lesser then MAX_ORDER */
        return NULL;

    /*
     * Remove the frames the free list
     */

    remove(frame);
    remove(buddy);

    /*
     * Invalidate the trailing frame's buddy data
     */

    buddy->buddy.order = -1;
    buddy->flags &= ~FRAME_BUDDY_HEAD;

    /*
     * Increase the head frame's order and insert it to the free list
     */

    frame->buddy.order++;
    insert(frame);

    return frame;
}

/*
 * Divides the buddy frame and inserts them to the free list.
 */
static int divide(struct frame *frame)
{
    /*
     * Check if the frame is able to be divided.
     */

    if (!(frame->flags & FRAME_BUDDY_HEAD) || frame->buddy.order <= 0)
        return -1;

    /*
     * Remove the frame from the free list.
     */

    remove(frame);

    /*
     * Decrease its order.
     */

    frame->buddy.order--;

    /*
     * Make the trailing frame a head frame of the new block.
     */

    struct frame *buddy = get_buddy(frame);

    buddy->flags |= FRAME_BUDDY_HEAD;
    buddy->buddy.order = frame->buddy.order;

    /*
     * Insert them.
     */

    insert(frame);
    insert(buddy);

    return 0;
}

struct frame *alloc_frames(int order)
{
    /*
     * Look for an available block int the free list
     */

    struct frame *frame = NULL;

    for (int i = order; i <= BUDDY_MAX_ORDER; i++) {
        if (freelist[i]) {
            frame = freelist[i];
            break;
        }
    }

    if (!frame)
        return NULL;

    while (frame->buddy.order > order)
        divide(frame);

    remove(frame);
    frame->buddy.refcount++;

    return frame;
}

void free_frame(struct frame *frame)
{
    if (!frame)
        return;

    if (frame->buddy.refcount == 0)
        panic("free_frame fatal: frame double-free");

    frame->buddy.refcount--;

    if (frame->buddy.refcount == 0) {
        insert(frame);
        struct frame *m = frame;
        while ((m = merge(m)) != NULL);
    }
}
