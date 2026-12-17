/*###################################################################################################
**
**
**		mips3.h
**		Interface file for the portable MIPS III/IV emulator.
**		Written by Aaron Giles
**
**
**#################################################################################################*/

#ifndef _MIPS3_H
#define _MIPS3_H

#include "memory.h"
#include "osd_cpu.h"


/*###################################################################################################
**	REGISTER ENUMERATION
**#################################################################################################*/

enum
{
	MIPS3_PC=1,MIPS3_SR,
	MIPS3_R0HI,  MIPS3_R0LO,  MIPS3_R0,
	MIPS3_R1HI,  MIPS3_R1LO,  MIPS3_R1,
	MIPS3_R2HI,  MIPS3_R2LO,  MIPS3_R2,
	MIPS3_R3HI,  MIPS3_R3LO,  MIPS3_R3,
	MIPS3_R4HI,  MIPS3_R4LO,  MIPS3_R4,
	MIPS3_R5HI,  MIPS3_R5LO,  MIPS3_R5,
	MIPS3_R6HI,  MIPS3_R6LO,  MIPS3_R6,
	MIPS3_R7HI,  MIPS3_R7LO,  MIPS3_R7,
	MIPS3_R8HI,  MIPS3_R8LO,  MIPS3_R8,
	MIPS3_R9HI,  MIPS3_R9LO,  MIPS3_R9,
	MIPS3_R10HI, MIPS3_R10LO, MIPS3_R10,
	MIPS3_R11HI, MIPS3_R11LO, MIPS3_R11,
	MIPS3_R12HI, MIPS3_R12LO, MIPS3_R12,
	MIPS3_R13HI, MIPS3_R13LO, MIPS3_R13,
	MIPS3_R14HI, MIPS3_R14LO, MIPS3_R14,
	MIPS3_R15HI, MIPS3_R15LO, MIPS3_R15,
	MIPS3_R16HI, MIPS3_R16LO, MIPS3_R16,
	MIPS3_R17HI, MIPS3_R17LO, MIPS3_R17,
	MIPS3_R18HI, MIPS3_R18LO, MIPS3_R18,
	MIPS3_R19HI, MIPS3_R19LO, MIPS3_R19,
	MIPS3_R20HI, MIPS3_R20LO, MIPS3_R20,
	MIPS3_R21HI, MIPS3_R21LO, MIPS3_R21,
	MIPS3_R22HI, MIPS3_R22LO, MIPS3_R22,
	MIPS3_R23HI, MIPS3_R23LO, MIPS3_R23,
	MIPS3_R24HI, MIPS3_R24LO, MIPS3_R24,
	MIPS3_R25HI, MIPS3_R25LO, MIPS3_R25,
	MIPS3_R26HI, MIPS3_R26LO, MIPS3_R26,
	MIPS3_R27HI, MIPS3_R27LO, MIPS3_R27,
	MIPS3_R28HI, MIPS3_R28LO, MIPS3_R28,
	MIPS3_R29HI, MIPS3_R29LO, MIPS3_R29,
	MIPS3_R30HI, MIPS3_R30LO, MIPS3_R30,
	MIPS3_R31HI, MIPS3_R31LO, MIPS3_R31,
	MIPS3_HIHI,  MIPS3_HILO, MIPS3_HI,
	MIPS3_LOHI,  MIPS3_LOLO, MIPS3_LO,
	MIPS3_EPC,   MIPS3_CAUSE,
	MIPS3_COUNT, MIPS3_COMPARE
};


/*###################################################################################################
**	INTERRUPT CONSTANTS
**#################################################################################################*/

#define MIPS3_IRQ0		0		/* IRQ0 */
#define MIPS3_IRQ1		1		/* IRQ1 */
#define MIPS3_IRQ2		2		/* IRQ2 */
#define MIPS3_IRQ3		3		/* IRQ3 */
#define MIPS3_IRQ4		4		/* IRQ4 */
#define MIPS3_IRQ5		5		/* IRQ5 */


/*###################################################################################################
**	STRUCTURES
**#################################################################################################*/

struct mips3_config
{
	size_t		icache;							/* code cache size */
	size_t		dcache;							/* data cache size */
};


/*###################################################################################################
**	PUBLIC GLOBALS
**#################################################################################################*/

extern int mips3_icount;


/*###################################################################################################
**	PUBLIC FUNCTIONS
**#################################################################################################*/


#if HAS_R4600
void r4600be_get_info(UINT32 state, union cpuinfo *info);
void r4600le_get_info(UINT32 state, union cpuinfo *info);


#endif

#if HAS_R5000
void r5000be_get_info(UINT32 state, union cpuinfo *info);
void r5000le_get_info(UINT32 state, union cpuinfo *info);


#endif


/*###################################################################################################
**	COMPILER-SPECIFIC OPTIONS
**#################################################################################################*/

/* fix me -- how do we make this work?? */
#define MIPS3DRC_STRICT_VERIFY		0x0001			/* verify all instructions */
#define MIPS3DRC_STRICT_COP0		0x0002			/* validate all COP0 instructions */
#define MIPS3DRC_STRICT_COP1		0x0004			/* validate all COP1 instructions */
#define MIPS3DRC_STRICT_COP2		0x0008			/* validate all COP2 instructions */
#define MIPS3DRC_DIRECT_RAM			0x0010			/* allow direct RAM access (no bankswitching!) */

#define MIPS3DRC_COMPATIBLE_OPTIONS	(MIPS3DRC_STRICT_VERIFY | MIPS3DRC_STRICT_COP0 | MIPS3DRC_STRICT_COP1 | MIPS3DRC_STRICT_COP2)
#define MIPS3DRC_FASTEST_OPTIONS	(MIPS3DRC_DIRECT_RAM)

void mips3drc_set_options(UINT8 cpunum, UINT32 opts);

union cpuinfo;
void r4600be_get_info(UINT32 state, union cpuinfo *info);
void r4600le_get_info(UINT32 state, union cpuinfo *info);
void r5000be_get_info(UINT32 state, union cpuinfo *info);
void r5000le_get_info(UINT32 state, union cpuinfo *info);

/* optional speedups for a single MIPS3 CPU, off by default; set them up in DRIVER_INIT */
/* plain RAM accessed through a direct pointer (no handlers may sit in the range) */
void mips3_add_fastram(offs_t start, offs_t end, int readonly, void *base);
void mips3_add_fastram_wait(offs_t start, offs_t end, int readonly, void *base, int wait);
/* skip, exactly, the whole passes of loops waiting for an interrupt in Cause (see mips3.c) */
void mips3_set_cause_poll_skip(int enable);
/* loads from this range, into $zero, have no side effects (they may sit in such a loop) */
void mips3_add_poll_read(offs_t start, offs_t end);
/* recompile integer code in fast RAM with sljit, where supported (x86 and ARM, 32 and 64-bit) */
void mips3_set_jit(int enable);
void mips3_ram_written(offs_t address, UINT32 bytes);
/* nonzero when this build has the recompiler (x86/ARM hosts that allow run-time code) */
int mips3_jit_available(void);



#endif /* _MIPS3_H */
