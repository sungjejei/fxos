#include <fxos/mm.h>
#include <fxos/bootmm.h>
#include <fxos/kernel.h>

static paddr_t begin;
static paddr_t tail;
static paddr_t limit;

paddr_t bootmm_get_base(void)
{
    return begin;
}

paddr_t bootmm_get_tail(void)
{
    return tail;
}

paddr_t bootmm_get_limit(void)
{
    return limit;
}

int bootmm_init(paddr_t base, size_t _limit)
{
    begin = base;
    tail = base;
    limit = _limit;
    return 0;
}

void *bootmm_alloc(size_t len, size_t align)
{
    paddr_t addr = ALIGN_UP(tail, align);

    if (addr + len >= limit)
        panic("Boot memory allocation failed!");

    tail = addr + len;
    return (void*)(addr + KERNEL_DIRECT_MAP_BASE());
}
