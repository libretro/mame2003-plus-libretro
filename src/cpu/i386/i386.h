/***************************************************************************

  Intel 386 emulator (Ville Linde), from MAME 0.139

***************************************************************************/

#ifndef I386INTF_H
#define I386INTF_H

#include "cpuintrf.h"

/* the A20 gate, as an input line */
#define I386_INPUT_LINE_A20		1

extern int i386_ICount;

/* the fast memory: a range of plain RAM or ROM at base, which the CPU */
/* fetches, reads or writes directly (flags), without the memory handlers; */
/* set from DRIVER_INIT, emptied at the CPU init. Little endian hosts only */
#define I386_FASTMEM_MAX		8
#define I386_FASTMEM_FETCH		1
#define I386_FASTMEM_READ		2
#define I386_FASTMEM_WRITE		4
void i386_set_fastmem(UINT32 start, UINT32 end, UINT8 *base, int flags);

void i386_get_info(UINT32 state, union cpuinfo *info);

#endif
