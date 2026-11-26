#ifndef FXOS_BOOTMM_H
#define FXOS_BOOTMM_H

#include <fxos/mm.h>

paddr_t bootmm_get_base(void);
paddr_t bootmm_get_tail(void);
paddr_t bootmm_get_limit(void);

int bootmm_init(paddr_t base, size_t limit);
void *bootmm_alloc(size_t len, size_t align);

#endif
