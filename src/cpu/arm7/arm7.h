/*****************************************************************************
 *
 *   arm7.h
 *   Portable ARM7TDMI CPU Emulator
 *
 *   Copyright Steve Ellenoff, all rights reserved.
 *   Thumb, DSP, and MMU support and many bugfixes by R. Belmont and Ryan Holtz.
 *   (see arm7core.c for the full notice)
 *
 *   mame2003-plus: the MAME 0.139 core with the cpu interface of this
 *   version (one ARM7 at a time, 32-bit little endian bus).
 *
 *****************************************************************************/

#ifndef ARM7_H
#define ARM7_H

#include "driver.h"

/* interrupt lines and exceptions */
#define ARM7_IRQ_LINE                   0
#define ARM7_FIRQ_LINE                  1
#define ARM7_ABORT_EXCEPTION            2
#define ARM7_ABORT_PREFETCH_EXCEPTION   3
#define ARM7_UNDEFINE_EXCEPTION         4


extern int arm7_ICount;

void arm7_get_info(UINT32 state, union cpuinfo *info);

/* ARM946E-S (ARMv5TE, CP15, tightly coupled memories): the same core */
void arm946es_get_info(UINT32 state, union cpuinfo *info);

#endif /* ARM7_H */
