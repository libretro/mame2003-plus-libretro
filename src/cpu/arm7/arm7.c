/*****************************************************************************
 *
 *   arm7.c
 *   Portable CPU Emulator for 32-bit ARM v3/4/5/6
 *
 *   Copyright Steve Ellenoff, all rights reserved.
 *   Thumb, DSP, and MMU support and many bugfixes by R. Belmont and Ryan Holtz.
 *
 *   - This source code is released as freeware for non-commercial purposes.
 *   - You are free to use and redistribute this code in modified or
 *     unmodified form, provided you list me in the credits.
 *   - If you modify this source code, you must add a notice to each modified
 *     source file that it has been changed.  If you're a nice person, you
 *     will clearly mark each change too.  :)
 *   - If you wish to use this for commercial purposes, please contact me at
 *     sellenoff@hotmail.com
 *   - The author of this copywritten work reserves the right to change the
 *     terms of its usage and license at any time, including retroactively
 *   - This entire notice must remain in the source code.
 *
 *  This work is based on:
 *  #1) 'Atmel Corporation ARM7TDMI (Thumb) Datasheet - January 1999'
 *  #2) Arm 2/3/6 emulator By Bryan McPhail (bmcphail@tendril.co.uk) and Phil Stroffolino (MAME CORE 0.76)
 *
 *****************************************************************************

 mame2003-plus: modified. The core files (arm7core.c/h, arm7exec.c) are
 those of MAME 0.139, with the memory accesses going through this
 version's 32-bit little endian memory system (program_read_byte_32le...) and
 the state in one static structure; this file is the cpu interface of
 this version. ARMv4T (ARM7TDMI): no MMU, no coprocessors.

 ARM946E-S (ARMv5TE, as the IGS036 of the PGM2): the same core with the
 v5 instructions (BLX, interworking loads of the PC; CLZ and the DSP
 multiplies and saturated additions were already in the core), the system
 control coprocessor (CP15) and the two tightly coupled memories, as in
 current MAME (arm946es_cpu_device).

 ******************************************************************************/

#include "driver.h"
#include "state.h"
#include "arm7.h"
#include "arm7core.h"

#define LOG(x)				logerror x
#define fatalerror			logerror
#define ENDIANNESS_BIG		1

/* the memory handlers of the core (arm7core.c) */
#define READ8(addr)         arm7_cpu_read8(cpustate, addr)
#define WRITE8(addr,data)   arm7_cpu_write8(cpustate, addr,data)
#define READ16(addr)        arm7_cpu_read16(cpustate, addr)
#define WRITE16(addr,data)  arm7_cpu_write16(cpustate, addr,data)
#define READ32(addr)        arm7_cpu_read32(cpustate, addr)
#define WRITE32(addr,data)  arm7_cpu_write32(cpustate, addr,data)
#define PTR_READ32          &arm7_cpu_read32
#define PTR_WRITE32         &arm7_cpu_write32

#define ARM7REG(reg)        cpustate->sArmRegister[reg]
#define ARM7_ICOUNT         arm7_ICount

static arm_state arm7_state;
int arm7_ICount;

/* ARMv5 helpers the core refers to (CLZ, QADD...): not reached on the ARMv4T */
INLINE UINT32 count_leading_zeros(UINT32 val)
{
	UINT32 count = 0;
	if (val == 0)
		return 32;
	while (!(val & 0x80000000))
	{
		count++;
		val <<= 1;
	}
	return count;
}

INLINE INT64 saturate_qbit_overflow(arm_state *cpustate, INT64 res)
{
	if (res > 2147483647)	/* INT32_MAX */
	{
		res = 2147483647;
		SET_CPSR(GET_CPSR | Q_MASK);
	}
	else if (res < (-2147483647-1))	/* INT32_MIN */
	{
		res = (-2147483647-1);
		SET_CPSR(GET_CPSR | Q_MASK);
	}
	return res;
}

/* ARM946E-S tightly coupled memories: 32KB for the instructions, 16KB for
   the data, both kept in little endian byte order */
static UINT8 arm946es_itcm[0x8000];
static UINT8 arm946es_dtcm[0x4000];

/* the TCM byte at this address, or NULL when the address is outside of them
   (only called when one of the two memories is enabled) */
INLINE UINT8 *arm946es_tcm(arm_state *cpustate, UINT32 addr)
{
	if (addr >= cpustate->cp15_itcm_base && addr <= cpustate->cp15_itcm_end)
		return &arm946es_itcm[addr & 0x7fff];
	if (addr >= cpustate->cp15_dtcm_base && addr <= cpustate->cp15_dtcm_end)
		return &arm946es_dtcm[addr & 0x3fff];
	return NULL;
}

/* ARM946E-S opcode fetch: the instructions are read straight from the
   memory of the 4KB page of the PC when it is plain memory (ROM, RAM, a
   bank), without going through the memory system. As in current MAME the
   fetch does not see the tightly coupled memories. */
static UINT32 arm946es_fetch_page = 1;	/* not a page address: nothing cached */
static const UINT8 *arm946es_fetch_base;

INLINE const UINT32 *arm946es_fetch(UINT32 addr)
{
	if ((addr & ~0xfff) != arm946es_fetch_page)
	{
		arm946es_fetch_page = addr & ~0xfff;
		arm946es_fetch_base = memory_get_read_ptr(cpu_getactivecpu(), ADDRESS_SPACE_PROGRAM, arm946es_fetch_page);
	}
	if (!arm946es_fetch_base)
		return NULL;
	return (const UINT32 *)(arm946es_fetch_base + (addr & 0xffc));
}

/* no MMU on the ARM7TDMI: the core only calls this when one is enabled */
INLINE UINT32 arm7_tlb_translate(arm_state *cpustate, UINT32 vaddr)
{
	return vaddr;
}

#include "arm7core.c"

static void arm7_init(void)
{
	arm_state *cpustate = &arm7_state;

	arm7_coproc_rt_r_callback = NULL;
	arm7_coproc_rt_w_callback = NULL;

	memset(cpustate, 0, sizeof(*cpustate));
	cpustate->archRev = 4;
	cpustate->archFlags = eARM_ARCHFLAGS_T;
	arm7_core_init(cpustate, "arm7", cpu_getactivecpu());
}

static void arm7_reset(void *param)
{
	arm7_core_reset(&arm7_state);
}

/***************************************************************************
 * ARM946E-S
 ***************************************************************************/

static void arm946es_refresh_tcm(arm_state *cpustate)
{
	/* data TCM: enabled by bit 16 of the control register */
	if (cpustate->cp15_control & (1 << 16))
	{
		cpustate->cp15_dtcm_base = cpustate->cp15_dtcm_reg & ~0xfff;
		cpustate->cp15_dtcm_end = cpustate->cp15_dtcm_base + (512 << ((cpustate->cp15_dtcm_reg & 0x3f) >> 1));
	}
	else
	{
		cpustate->cp15_dtcm_base = 0xffffffff;
		cpustate->cp15_dtcm_end = 0;
	}

	/* instruction TCM: enabled by bit 18, always at address 0 */
	if (cpustate->cp15_control & (1 << 18))
	{
		cpustate->cp15_itcm_base = 0;
		cpustate->cp15_itcm_end = 512 << ((cpustate->cp15_itcm_reg & 0x3f) >> 1);
	}
	else
	{
		cpustate->cp15_itcm_base = 0xffffffff;
		cpustate->cp15_itcm_end = 0;
	}

	cpustate->tcmOn = (cpustate->cp15_control & ((1 << 16) | (1 << 18))) ? 1 : 0;
}

/* MRC: the opcode is in offset */
static UINT32 arm946es_rt_r_callback(void *unused, UINT32 offset, UINT32 mem_mask)
{
	arm_state *cpustate = &arm7_state;
	UINT8 cReg = (offset & INSN_COPRO_CREG) >> INSN_COPRO_CREG_SHIFT;
	UINT8 op2 = (offset & INSN_COPRO_OP2) >> INSN_COPRO_OP2_SHIFT;
	UINT8 op3 = offset & INSN_COPRO_OP3;
	UINT8 cpnum = (offset & INSN_COPRO_CPNUM) >> INSN_COPRO_CPNUM_SHIFT;

	if (cpnum == 15)
	{
		switch (cReg)
		{
			case 0:
				switch (op2)
				{
					case 0:	return 0x41059461;	/* chip ID */
					case 1:	return 0x0f0d2112;	/* cache ID */
					case 2:	return (6 << 6) | (5 << 18);	/* TCM size */
				}
				break;

			case 1:
				return cpustate->cp15_control;

			case 9:
				if (op3 == 1)
					return (op2 == 0) ? cpustate->cp15_dtcm_reg : cpustate->cp15_itcm_reg;
				break;
		}
	}
	return 0;
}

/* MCR */
static void arm946es_rt_w_callback(void *unused, UINT32 offset, UINT32 data, UINT32 mem_mask)
{
	arm_state *cpustate = &arm7_state;
	UINT8 cReg = (offset & INSN_COPRO_CREG) >> INSN_COPRO_CREG_SHIFT;
	UINT8 op2 = (offset & INSN_COPRO_OP2) >> INSN_COPRO_OP2_SHIFT;
	UINT8 op3 = offset & INSN_COPRO_OP3;
	UINT8 cpnum = (offset & INSN_COPRO_CPNUM) >> INSN_COPRO_CPNUM_SHIFT;

	if (cpnum == 15)
	{
		switch (cReg)
		{
			case 1:	/* control */
				cpustate->cp15_control = data;
				arm946es_refresh_tcm(cpustate);
				break;

			/* 2, 3, 5, 6: protection unit, 7: cache commands: nothing to do */

			case 9:	/* cache lockdown and TCM controls */
				if (op3 == 1)
				{
					if (op2 == 0)
					{
						cpustate->cp15_dtcm_reg = data;
						arm946es_refresh_tcm(cpustate);
					}
					else if (op2 == 1)
					{
						cpustate->cp15_itcm_reg = data;
						arm946es_refresh_tcm(cpustate);
					}
				}
				break;
		}
	}
}

static void arm946es_postload(void)
{
	arm946es_fetch_page = 1;
	arm946es_refresh_tcm(&arm7_state);
}

static void arm946es_init(void)
{
	arm_state *cpustate = &arm7_state;
	int cpunum = cpu_getactivecpu();

	memset(cpustate, 0, sizeof(*cpustate));
	cpustate->archRev = 5;
	cpustate->archFlags = eARM_ARCHFLAGS_T | eARM_ARCHFLAGS_E;
	arm7_core_init(cpustate, "arm946es", cpunum);

	memset(arm946es_itcm, 0, sizeof(arm946es_itcm));
	memset(arm946es_dtcm, 0, sizeof(arm946es_dtcm));
	arm7_coproc_rt_r_callback = arm946es_rt_r_callback;
	arm7_coproc_rt_w_callback = arm946es_rt_w_callback;

	state_save_register_UINT32("arm946es", cpunum, "cp15_control", &cpustate->cp15_control, 1);
	state_save_register_UINT32("arm946es", cpunum, "cp15_itcm_reg", &cpustate->cp15_itcm_reg, 1);
	state_save_register_UINT32("arm946es", cpunum, "cp15_dtcm_reg", &cpustate->cp15_dtcm_reg, 1);
	state_save_register_UINT8("arm946es", cpunum, "ITCM", arm946es_itcm, sizeof(arm946es_itcm));
	state_save_register_UINT8("arm946es", cpunum, "DTCM", arm946es_dtcm, sizeof(arm946es_dtcm));
	state_save_register_func_postload(arm946es_postload);
}

static void arm946es_reset(void *param)
{
	arm_state *cpustate = &arm7_state;

	arm7_core_reset(cpustate);
	arm946es_fetch_page = 1;
	cpustate->cp15_control = 0x78;
	cpustate->cp15_itcm_reg = cpustate->cp15_dtcm_reg = 0;
	arm946es_refresh_tcm(cpustate);
}

static void arm7_exit(void)
{
}

static int arm7_execute(int cycles)
{
	arm7_ICount = cycles;
#include "arm7exec.c"
	return cycles - arm7_ICount;
}

static void arm7_get_context(void *dst)
{
	if (dst)
		memcpy(dst, &arm7_state, sizeof(arm7_state));
}

static void arm7_set_context(void *src)
{
	if (src)
		memcpy(&arm7_state, src, sizeof(arm7_state));
}

static void arm7_set_irq_line(int irqline, int state)
{
	arm7_core_set_irq_line(&arm7_state, irqline, state);
}

static offs_t arm7_dasm(char *buffer, offs_t pc)
{
	if (T_IS_SET(arm7_state.sArmRegister[eCPSR]))
	{
		sprintf(buffer, "$%04x", program_read_word_32le(pc & ~1));
		return 2;
	}
	sprintf(buffer, "$%08x", program_read_dword_32le(pc & ~3));
	return 4;
}

#if (HAS_ARM7)
/**************************************************************************
 * Generic set_info
 **************************************************************************/

static void arm7_set_info(UINT32 state, union cpuinfo *info)
{
	arm_state *cpustate = &arm7_state;

	if (state >= CPUINFO_INT_INPUT_STATE && state <= CPUINFO_INT_INPUT_STATE_LAST)
	{
		arm7_set_irq_line(state - CPUINFO_INT_INPUT_STATE, info->i);
		return;
	}
	switch (state)
	{
		/* --- the following bits of info are set as 64-bit signed integers --- */
		case CPUINFO_INT_PC:
		case CPUINFO_INT_REGISTER + ARM7_PC:			R15 = info->i; return;
		case CPUINFO_INT_SP:			SetRegister(cpustate, 13, info->i); return;
		case CPUINFO_INT_REGISTER + ARM7_CPSR:			SET_CPSR(info->i); return;
	

		/* --- the following bits of info are set as pointers to data or functions --- */
		case CPUINFO_PTR_IRQ_CALLBACK:					arm7_state.irq_callback = info->irqcallback;	break;
	}
}



/**************************************************************************
 * Generic get_info
 **************************************************************************/

void arm7_get_info(UINT32 state, union cpuinfo *info)
{
	arm_state *cpustate = &arm7_state;

	switch (state)
	{
		/* --- the following bits of info are returned as 64-bit signed integers --- */
		case CPUINFO_INT_CONTEXT_SIZE:					info->i = sizeof(arm7_state);	break;
		case CPUINFO_INT_INPUT_LINES:					info->i = 5;	break;
		case CPUINFO_INT_DEFAULT_IRQ_VECTOR:			info->i = 0;	break;
		case CPUINFO_INT_ENDIANNESS:					info->i = CPU_IS_LE;	break;
		case CPUINFO_INT_CLOCK_DIVIDER:					info->i = 1;	break;
		case CPUINFO_INT_MIN_INSTRUCTION_BYTES:			info->i = 2;	break;
		case CPUINFO_INT_MAX_INSTRUCTION_BYTES:			info->i = 4;	break;
		case CPUINFO_INT_MIN_CYCLES:					info->i = 3;	break;
		case CPUINFO_INT_MAX_CYCLES:					info->i = 4;	break;

		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_PROGRAM:	info->i = 32;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_PROGRAM:	info->i = 32;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_PROGRAM:	info->i = 0;	break;
		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_IO:		info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_IO:		info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_IO:		info->i = 0;	break;

		case CPUINFO_INT_PC:
		case CPUINFO_INT_REGISTER + ARM7_PC:			info->i = R15; break;
		case CPUINFO_INT_SP:			info->i = GetRegister(cpustate, 13); break;
		case CPUINFO_INT_PREVIOUSPC:	info->i = 0; break;
		case CPUINFO_INT_REGISTER + ARM7_CPSR:			info->i = GET_CPSR; break;
	

		/* --- the following bits of info are returned as pointers to data or functions --- */
		case CPUINFO_PTR_SET_INFO:						info->setinfo = arm7_set_info;	break;
		case CPUINFO_PTR_GET_CONTEXT:					info->getcontext = arm7_get_context;	break;
		case CPUINFO_PTR_SET_CONTEXT:					info->setcontext = arm7_set_context;	break;
		case CPUINFO_PTR_INIT:							info->init = arm7_init;	break;
		case CPUINFO_PTR_RESET:							info->reset = arm7_reset;	break;
		case CPUINFO_PTR_EXIT:							info->exit = arm7_exit;	break;
		case CPUINFO_PTR_EXECUTE:						info->execute = arm7_execute;	break;
		case CPUINFO_PTR_BURN:							info->burn = NULL;	break;
		case CPUINFO_PTR_DISASSEMBLE:					info->disassemble = arm7_dasm;	break;
		case CPUINFO_PTR_IRQ_CALLBACK:					info->irqcallback = arm7_state.irq_callback;	break;
		case CPUINFO_PTR_INSTRUCTION_COUNTER:			info->icount = &arm7_ICount;	break;

		/* --- the following bits of info are returned as NULL-terminated strings --- */
		case CPUINFO_STR_REGISTER + ARM7_PC:	sprintf(info->s = cpuintrf_temp_str(), "PC  :%08x", R15); break;
		case CPUINFO_STR_REGISTER + ARM7_CPSR:	sprintf(info->s = cpuintrf_temp_str(), "CPSR:%08x", GET_CPSR); break;
		case CPUINFO_STR_FLAGS:
			sprintf(info->s = cpuintrf_temp_str(), "%c%c%c%c%c%c%c %s",
				(GET_CPSR & N_MASK) ? 'N' : '-',
				(GET_CPSR & Z_MASK) ? 'Z' : '-',
				(GET_CPSR & C_MASK) ? 'C' : '-',
				(GET_CPSR & V_MASK) ? 'V' : '-',
				(GET_CPSR & I_MASK) ? 'I' : '-',
				(GET_CPSR & F_MASK) ? 'F' : '-',
				(GET_CPSR & T_MASK) ? 'T' : '-',
				GetModeText(GET_CPSR));
			break;
		case CPUINFO_STR_NAME:		strcpy(info->s = cpuintrf_temp_str(), "ARM7"); break;
		case CPUINFO_STR_CORE_FAMILY:	strcpy(info->s = cpuintrf_temp_str(), "Acorn Risc Machine"); break;
		case CPUINFO_STR_CORE_VERSION:	strcpy(info->s = cpuintrf_temp_str(), "2.0 (MAME 0.139 core)"); break;
		case CPUINFO_STR_CORE_FILE:		strcpy(info->s = cpuintrf_temp_str(), __FILE__); break;
		case CPUINFO_STR_CORE_CREDITS:	strcpy(info->s = cpuintrf_temp_str(), "Copyright Steve Ellenoff, sellenoff@hotmail.com"); break;
	
	}
}
#endif

#if (HAS_ARM7)
/**************************************************************************
 * ARM946E-S get_info: the ARM7 one, with its own init, reset and name
 **************************************************************************/

void arm946es_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		case CPUINFO_PTR_INIT:			info->init = arm946es_init;	break;
		case CPUINFO_PTR_RESET:			info->reset = arm946es_reset;	break;
		case CPUINFO_STR_NAME:			strcpy(info->s = cpuintrf_temp_str(), "ARM946E-S"); break;
		default:						arm7_get_info(state, info);	break;
	}
}
#endif
