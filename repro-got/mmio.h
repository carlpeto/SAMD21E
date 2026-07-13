#ifndef MMIO_H
#define MMIO_H
#include <stdint.h>

/* External C functions, imported into Swift via a bridging header —
   the same shape as the project's _volatileRegisterRead/WriteUInt32. */
uint32_t reg_read(uintptr_t address);
void     reg_write(uintptr_t address, uint32_t value);

#endif
