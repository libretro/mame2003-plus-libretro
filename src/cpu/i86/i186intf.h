/* ASG 971222 -- rewrote this interface */
#ifndef __I186INTR_H_
#define __I186INTR_H_

#include "memory.h"
#include "osd_cpu.h"

#include "i86intf.h"

/* Public variables */
#define i186_ICount i86_ICount

/* Public functions */
void i186_get_info(UINT32 state, union cpuinfo *info);

#ifdef MAME_DEBUG
extern unsigned DasmI186(char* buffer, unsigned pc);
#endif

#endif
