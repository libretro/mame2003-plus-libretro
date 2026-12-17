#ifndef __I188INTR_H_
#define __I188INTR_H_

#include "memory.h"
#include "osd_cpu.h"

#include "i186intf.h"

/* Public variables */
#define i188_ICount i86_ICount

/* Public functions */
void i188_get_info(UINT32 state, union cpuinfo *info);

#endif
