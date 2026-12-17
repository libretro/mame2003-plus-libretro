#ifndef __I88INTR_H_
#define __I88INTR_H_

#include "memory.h"
#include "osd_cpu.h"

#include "i86intf.h"

/* Public variables */
#define i88_ICount i86_ICount

/* Public functions */
void i88_get_info(UINT32 state, union cpuinfo *info);

#endif
