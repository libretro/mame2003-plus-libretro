/***************************************************************************

    Samsung KS0164 audio processor core

    Port of the MAME ks0164 CPU core (Olivier Galibert, David Carne) to the
    MAME 0.78 CPU interface. 16-bit big-endian, 16-bit address space.

    As in MAME, only memory accesses and interrupts consume cycles.

***************************************************************************/

#ifndef KS0164_H
#define KS0164_H

#include "cpuintrf.h"
#include "osd_cpu.h"
#include "memory.h"

enum
{
	KS0164_R0 = 1, KS0164_R1, KS0164_R2, KS0164_R3, KS0164_SP, KS0164_PSW, KS0164_PC
};

/* 16 input lines; line 0 is the reset vector */
#define KS0164_INPUT_LINES	16

extern int ks0164_ICount;

void ks0164_init(void);
void ks0164_reset(void *param);
void ks0164_exit(void);
int ks0164_execute(int cycles);
unsigned ks0164_get_context(void *dst);
void ks0164_set_context(void *src);
unsigned ks0164_get_reg(int regnum);
void ks0164_set_reg(int regnum, unsigned val);
void ks0164_set_irq_line(int irqline, int state);
void ks0164_set_irq_callback(int (*callback)(int irqline));

/* optional: read the words fetched through the PC in [start, end] (even
   addresses) with this function instead of the memory handlers */
void ks0164_set_fetch(UINT32 start, UINT32 end, UINT16 (*fetch)(UINT32 address));
const char *ks0164_info(void *context, int regnum);
unsigned ks0164_dasm(char *buffer, unsigned pc);

#endif
