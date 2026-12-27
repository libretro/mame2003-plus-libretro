/***************************************************************************

	cpuintrf.c

	Core CPU interface functions and definitions.

	Cleanup phase 1: split into two pieces
	Cleanup phase 2: simplify CPU core interfaces
	Cleanup phase 3: phase out old interrupt system

***************************************************************************/

#include "driver.h"
#include "state.h"
#include "mamedbg.h"



/*************************************
 *
 *	Include headers from all CPUs
 *
 *************************************/

#if (HAS_Z80)
#include "cpu/z80/z80.h"
#endif
#if (HAS_DRZ80)
#include "cpu/z80_drz80/drz80_z80.h"
#endif
#if (HAS_Z180)
#include "cpu/z180/z180.h"
#endif
#if (HAS_8080 || HAS_8085A)
#include "cpu/i8085/i8085.h"
#endif
#if (HAS_M6502 || HAS_M65C02 || HAS_M65SC02 || HAS_M6510 || HAS_M6510T || HAS_M7501 || HAS_M8502 || HAS_N2A03 || HAS_DECO16)
#include "cpu/m6502/m6502.h"
#endif
#if (HAS_M4510)
#include "cpu/m6502/m4510.h"
#endif
#if (HAS_M65CE02)
#include "cpu/m6502/m65ce02.h"
#endif
#if (HAS_M6509)
#include "cpu/m6502/m6509.h"
#endif
#if (HAS_H6280)
#include "cpu/h6280/h6280.h"
#endif
#if (HAS_I86)
#include "cpu/i86/i86intf.h"
#endif
#if (HAS_I88)
#include "cpu/i86/i88intf.h"
#endif
#if (HAS_I186)
#include "cpu/i86/i186intf.h"
#endif
#if (HAS_I188)
#include "cpu/i86/i188intf.h"
#endif
#if (HAS_I286)
#include "cpu/i86/i286intf.h"
#endif
#if (HAS_V20 || HAS_V30 || HAS_V33)
#include "cpu/nec/necintrf.h"
#endif
#if (HAS_V25)
#include "cpu/nec/v25.h"
#endif
#if (HAS_V60 || HAS_V70)
#include "cpu/v60/v60.h"
#endif
#if (HAS_I8035 || HAS_I8039 || HAS_I8048 || HAS_N7751)
#include "cpu/i8039/i8039.h"
#endif
#if (HAS_I8X41)
#include "cpu/i8x41/i8x41.h"
#endif
#if (HAS_I8051 || HAS_I8052)
#include "cpu/i8051/i8051.h"
#endif
#if (HAS_KS0164)
#include "cpu/ks0164/ks0164.h"
#endif
#if (HAS_M6800 || HAS_M6801 || HAS_M6802 || HAS_M6803 || HAS_M6808 || HAS_HD63701)
#include "cpu/m6800/m6800.h"
#endif
#if (HAS_M6805 || HAS_M68705 || HAS_HD63705)
#include "cpu/m6805/m6805.h"
#endif
#if (HAS_M6809)
#include "cpu/m6809/m6809.h"
#endif
#if (HAS_HD6309)
#include "cpu/hd6309/hd6309.h"
#endif
#if (HAS_KONAMI)
#include "cpu/konami/konami.h"
#endif
#if (HAS_M68000 || HAS_M68010 || HAS_M68020 || HAS_M68EC020)
#include "cpu/m68000/m68000.h"
#endif
#if (HAS_CYCLONE)
#include "cpu/m68000_cyclone/c68000.h"
#endif
#if (HAS_T11)
#include "cpu/t11/t11.h"
#endif
#if (HAS_S2650)
#include "cpu/s2650/s2650.h"
#endif
#if (HAS_TMS34010 || HAS_TMS34020)
#include "cpu/tms34010/tms34010.h"
#endif
#if (HAS_TMS9900 || HAS_TMS9940 || HAS_TMS9980 || HAS_TMS9985 || HAS_TMS9989 || HAS_TMS9995 || HAS_TMS99105A || HAS_TMS99110A)
#include "cpu/tms9900/tms9900.h"
#endif
#if (HAS_Z8000)
#include "cpu/z8000/z8000.h"
#endif
#if (HAS_TMS32010)
#include "cpu/tms32010/tms32010.h"
#endif
#if (HAS_TMS32025 || HAS_TMS32026)
#include "cpu/tms32025/tms32025.h"
#endif
#if (HAS_NAMCOC71)
#include "cpu/namcoc71/c71.h"
#endif
#if (HAS_I960)
#include "cpu/i960/i960.h"
#endif
#if (HAS_MB86233)
#include "cpu/mb86233/mb86233.h"
#endif
#if (HAS_MB86235)
#include "cpu/mb86235/mb86235.h"
#endif
#if (HAS_ADSP21062)
#include "cpu/sharc/sharc.h"
#endif
#if (HAS_TMS32031)
#include "cpu/tms32031/tms32031.h"
#endif
#if (HAS_CCPU)
#include "cpu/ccpu/ccpu.h"
#endif
#if (HAS_ADSP2100 || HAS_ADSP2101 || HAS_ADSP2104 || HAS_ADSP2105 || HAS_ADSP2115 || HAS_ADSP2181)
#include "cpu/adsp2100/adsp2100.h"
#endif
#if (HAS_PSXCPU)
#include "cpu/mips/psx.h"
#endif
#if (HAS_MN10200)
#include "cpu/mn10200/mn10200.h"
#endif
#if (HAS_H83002)
#include "cpu/h83002/h83002.h"
#endif
#if (HAS_I386)
#include "cpu/i386/i386.h"
#endif
#if (HAS_M37702M2 || HAS_M37702S1 || HAS_M37710S4 || HAS_M37720S1 || HAS_M37730S2 || HAS_M37732S4)
#include "cpu/m37710/m37710.h"
#endif
#if (HAS_ASAP)
#include "cpu/asap/asap.h"
#endif
#if (HAS_UPD7810 || HAS_UPD7807)
#include "cpu/upd7810/upd7810.h"
#endif
#if (HAS_JAGUAR)
#include "cpu/jaguar/jaguar.h"
#endif
#if (HAS_R3000)
#include "cpu/mips/r3000.h"
#endif
#if (HAS_R4600 || HAS_R5000)
#include "cpu/mips/mips3.h"
#endif
#if (HAS_ARM)
#include "cpu/arm/arm.h"
#endif
#if (HAS_ARM7)
#include "cpu/arm7/arm7.h"
#endif
#if (HAS_SH2)
#include "cpu/sh2/sh2.h"
#endif
#if (HAS_SH3)
#include "cpu/sh3/sh3.h"
#endif
#if (HAS_DSP32C)
#include "cpu/dsp32/dsp32.h"
#endif
#if (HAS_PIC16C54 || HAS_PIC16C55 || HAS_PIC16C56 || HAS_PIC16C57 || HAS_PIC16C58)
#include "cpu/pic16c5x/pic16c5x.h"
#endif
#if (HAS_G65816)
#include "cpu/g65816/g65816.h"
#endif
#if (HAS_SPC700)
#include "cpu/spc700/spc700.h"
#endif
#if (HAS_E132XS || HAS_E116T || HAS_GMS30C2116 || HAS_E132T || HAS_E132XN || HAS_E132N || HAS_E132XT || HAS_E116XT || HAS_GMS30C2132 || HAS_GMS30C2232)
#include "cpu/e132xs/e132xs.h"
#endif



/*************************************
 *
 *	Macros to help verify active CPU
 *
 *************************************/

#define VERIFY_ACTIVECPU(retval, name)						\
	if (activecpu < 0)										\
	{														\
		return retval;										\
	}

#define VERIFY_ACTIVECPU_VOID(name)							\
	if (activecpu < 0)										\
	{														\
		return;												\
	}



/*************************************
 *
 *	Macros to help verify CPU index
 *
 *************************************/

#define VERIFY_CPUNUM(retval, name)							\
	if (cpunum < 0 || cpunum >= totalcpu)					\
	{														\
		return retval;										\
	}

#define VERIFY_CPUNUM_VOID(name)							\
	if (cpunum < 0 || cpunum >= totalcpu)					\
	{														\
		return;												\
	}



/*************************************
 *
 *	Internal CPU info type
 *
 *************************************/

struct cpu_instance
{
	struct cpu_interface intf; 		/* copy of the interface data */
	int cputype; 					/* type index of this CPU */
	int family; 					/* family index of this CPU */
	void *context;					/* dynamically allocated context buffer */
};



/*************************************
 *
 *	Prototypes for dummy CPU
 *
 *************************************/

void dummy_get_info(UINT32 state, union cpuinfo *info);



struct cpu_interface cpuintrf[CPU_COUNT];



/*************************************
 *
 *	Default debugger window layout
 *
 *************************************/

UINT8 default_win_layout[] =
{
	 0, 0,80, 5,	/* register window (top rows) */
	 0, 5,24,17,	/* disassembler window (left, middle columns) */
	25, 5,55, 8,	/* memory #1 window (right, upper middle) */
	25,14,55, 8,	/* memory #2 window (right, lower middle) */
	 0,23,80, 1 	/* command line window (bottom row) */
};



static INT64 info_get_int(cpu_info_func get_info, UINT32 state)
{
	union cpuinfo info;
	info.i = 0;
	(*get_info)(state, &info);
	return info.i;
}

static void *info_get_ptr(cpu_info_func get_info, UINT32 state)
{
	union cpuinfo info;
	info.p = NULL;
	(*get_info)(state, &info);
	return info.p;
}

static genf *info_get_func(cpu_info_func get_info, UINT32 state)
{
	union cpuinfo info;
	info.f = NULL;
	(*get_info)(state, &info);
	return info.f;
}


static unsigned dasm_length(offs_t result)
{
	return (result & DASMFLAG_SUPPORTED) ? (result & DASMFLAG_LENGTHMASK) : result;
}

static unsigned intf_get_reg(const struct cpu_interface *intf, int regnum)
{
	return (unsigned)info_get_int(intf->get_info, CPUINFO_INT_REGISTER + regnum);
}

static void intf_set_reg(const struct cpu_interface *intf, int regnum, unsigned val)
{
	union cpuinfo info;

	if (!intf->set_info)
		return;
	info.i = val;
	(*intf->set_info)(CPUINFO_INT_REGISTER + regnum, &info);
}

static void intf_set_irq_line(const struct cpu_interface *intf, int irqline, int linestate)
{
	union cpuinfo info;

	if (irqline < 0 || irqline >= MAX_INPUT_LINES || !intf->set_info)
		return;
	info.i = linestate;
	(*intf->set_info)(CPUINFO_INT_INPUT_STATE + irqline, &info);
}

static void intf_set_irq_callback(const struct cpu_interface *intf, int (*callback)(int irqline))
{
	union cpuinfo info;

	if (!intf->set_info)
		return;
	info.irqcallback = callback;
	(*intf->set_info)(CPUINFO_PTR_IRQ_CALLBACK, &info);
}

static const char *intf_string(const struct cpu_interface *intf, UINT32 state)
{
	union cpuinfo info;
	info.s = NULL;
	(*intf->get_info)(state, &info);
	return info.s ? info.s : "";
}


static void cpuintrf_setup(int cputype, cpu_info_func get_info)
{
	struct cpu_interface *intf = &cpuintrf[cputype];
	int databus, addrbits, endian, space;

	databus  = (int)info_get_int(get_info, CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_PROGRAM);
	addrbits = (int)info_get_int(get_info, CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_PROGRAM);
	endian   = (int)info_get_int(get_info, CPUINFO_INT_ENDIANNESS);

	memset(intf, 0, sizeof(*intf));
	intf->cpu_num			= cputype;
	intf->get_info			= get_info;
	intf->set_info			= (cpu_info_func)info_get_func(get_info, CPUINFO_PTR_SET_INFO);
	intf->get_context		= (void (*)(void *))info_get_func(get_info, CPUINFO_PTR_GET_CONTEXT);
	intf->set_context		= (void (*)(void *))info_get_func(get_info, CPUINFO_PTR_SET_CONTEXT);
	intf->init				= (void (*)(void))info_get_func(get_info, CPUINFO_PTR_INIT);
	intf->reset				= (void (*)(void *))info_get_func(get_info, CPUINFO_PTR_RESET);
	intf->exit				= (void (*)(void))info_get_func(get_info, CPUINFO_PTR_EXIT);
	intf->execute			= (int (*)(int))info_get_func(get_info, CPUINFO_PTR_EXECUTE);
	intf->burn				= (void (*)(int))info_get_func(get_info, CPUINFO_PTR_BURN);
	intf->disassemble		= (offs_t (*)(char *, offs_t))info_get_func(get_info, CPUINFO_PTR_DISASSEMBLE);
	intf->context_size		= (size_t)info_get_int(get_info, CPUINFO_INT_CONTEXT_SIZE);
	intf->address_shift		= (int)info_get_int(get_info, CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_PROGRAM);
	intf->icount			= (int *)info_get_ptr(get_info, CPUINFO_PTR_INSTRUCTION_COUNTER);
	intf->num_irqs			= (unsigned)info_get_int(get_info, CPUINFO_INT_INPUT_LINES);
	intf->default_vector	= (int)info_get_int(get_info, CPUINFO_INT_DEFAULT_IRQ_VECTOR);
	intf->overclock			= 1.0;
	intf->databus_width		= databus;
	intf->address_bits		= addrbits;
	intf->endianess			= endian;
	intf->align_unit		= (unsigned)info_get_int(get_info, CPUINFO_INT_MIN_INSTRUCTION_BYTES);
	intf->max_inst_len		= (unsigned)info_get_int(get_info, CPUINFO_INT_MAX_INSTRUCTION_BYTES);

	for (space = 0; space < ADDRESS_SPACES; space++)
	{
		intf->space_dbits[space] = (int)info_get_int(get_info, CPUINFO_INT_DATABUS_WIDTH + space);
		intf->space_abits[space] = (int)info_get_int(get_info, CPUINFO_INT_ADDRBUS_WIDTH + space);
		intf->space_shift[space] = (int)info_get_int(get_info, CPUINFO_INT_ADDRBUS_SHIFT + space);
	}
}



#if (HAS_M68000)
void m68000_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M68010)
void m68010_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M68EC020)
void m68ec020_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M68020)
void m68020_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_PSXCPU)
void mips_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_Z80)
void z80_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_Z180)
void z180_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_SH2)
void sh2_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_SH3)
void sh3_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_ADSP2100)
void adsp2100_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_ADSP2101)
void adsp2101_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_ADSP2104)
void adsp2104_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_ADSP2105)
void adsp2105_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_ADSP2115)
void adsp2115_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_ADSP2181)
void adsp2181_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_R4600)
void r4600be_get_info(UINT32 state, union cpuinfo *info);
void r4600le_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_R5000)
void r5000be_get_info(UINT32 state, union cpuinfo *info);
void r5000le_get_info(UINT32 state, union cpuinfo *info);
#endif

#if (HAS_8080)
void i8080_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_8085A)
void i8085_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M6502)
void m6502_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M65C02)
void m65c02_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M65SC02)
void m65sc02_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M6510)
void m6510_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M6510T)
void m6510t_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M7501)
void m7501_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M8502)
void m8502_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_N2A03)
void n2a03_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_DECO16)
void deco16_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_H6280)
void h6280_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I86)
void i86_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I88)
void i88_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I186)
void i186_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I188)
void i188_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I286)
void i286_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_V20)
void v20_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_V30)
void v30_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_V25)
void v25_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_V33)
void v33_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_V60)
void v60_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_V70)
void v70_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I8035)
void i8035_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I8039)
void i8039_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I8048)
void i8048_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_N7751)
void n7751_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I8X41)
void i8x41_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I8051)
void i8051_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I8052)
void i8052_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M6800)
void m6800_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M6801)
void m6801_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M6802)
void m6802_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M6803)
void m6803_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M6808)
void m6808_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_HD63701)
void hd63701_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_NSC8105)
void nsc8105_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M6805)
void m6805_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M68705)
void m68705_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_HD6309)
void hd6309_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M6809)
void m6809_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_KONAMI)
void konami_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_T11)
void t11_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_S2650)
void s2650_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_Z8000)
void z8000_get_info(UINT32 state, union cpuinfo *info);
#endif

#if (HAS_HD63705)
void hd63705_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS34010)
void tms34010_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS34020)
void tms34020_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS9980)
void tms9980a_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS9995)
void tms9995_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS32010)
void tms32010_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS32025)
void tms32025_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS32026)
void tms32026_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_NAMCOC71)
void c71_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS32031)
void tms32031_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_CCPU)
void ccpu_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_H83002)
void h8_3002_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I386)
void i386_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_MN10200)
void mn10200_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M37702M2)
void m37702m2_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M37702S1)
void m37702s1_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M37710S4)
void m37710s4_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M37720S1)
void m37720s1_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M37730S2)
void m37730s2_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M37732S4)
void m37732s4_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_ASAP)
void asap_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_UPD7810)
void upd7810_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_UPD7807)
void upd7807_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_JAGUAR)
void jaguargpu_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_JAGUAR)
void jaguardsp_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_R3000)
void r3000be_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_R3000)
void r3000le_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_ARM)
void arm_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_ARM7)
void arm7_get_info(UINT32 state, union cpuinfo *info);
void arm946es_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_DSP32C)
void dsp32c_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_PIC16C55)
void pic16C55_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_PIC16C57)
void pic16C57_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_G65816)
void g65816_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_SPC700)
void spc700_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_E132XS)
void e132xs_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_E116T)
void e116t_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_E132N)
void e132n_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_E132XT)
void e132xt_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_GMS30C2116)
void gms30c2116_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_E132T)
void e132t_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_E132XN)
void e132xn_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_E116XT)
void e116xt_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_GMS30C2132)
void gms30c2132_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_GMS30C2232)
void gms30c2232_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_KS0164)
void ks0164_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_I960)
void i960_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_MB86233)
void mb86233_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_MB86235)
void mb86235_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_ADSP21062)
void sharc_get_info(UINT32 state, union cpuinfo *info);
#endif

#if (HAS_PIC16C54)
void pic16C54_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_PIC16C56)
void pic16C56_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_PIC16C58)
void pic16C58_get_info(UINT32 state, union cpuinfo *info);
#endif

#if (HAS_M6509)
void m6509_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M65CE02)
void m65ce02_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_M4510)
void m4510_get_info(UINT32 state, union cpuinfo *info);
#endif

#if (HAS_TMS9900)
void tms9900_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS9940)
void tms9940_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS9985)
void tms9985_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS9989)
void tms9989_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS99105A)
void tms99105a_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_TMS99110A)
void tms99110a_get_info(UINT32 state, union cpuinfo *info);
#endif

#if (HAS_DRZ80)
void drz80_get_info(UINT32 state, union cpuinfo *info);
#endif
#if (HAS_CYCLONE)
void cyclone_get_info(UINT32 state, union cpuinfo *info);
#endif

void dummy_get_info(UINT32 state, union cpuinfo *info);

static const struct
{
	int				cputype;
	cpu_info_func	get_info;
} cpu_get_info_list[] =
{
#if (HAS_M68000)
	{ CPU_M68000,	m68000_get_info },
#endif
#if (HAS_M68010)
	{ CPU_M68010,	m68010_get_info },
#endif
#if (HAS_M68EC020)
	{ CPU_M68EC020,	m68ec020_get_info },
#endif
#if (HAS_M68020)
	{ CPU_M68020,	m68020_get_info },
#endif
#if (HAS_PSXCPU)
	{ CPU_PSXCPU,	mips_get_info },
#endif
#if (HAS_Z80)
	{ CPU_Z80,		z80_get_info },
#endif
#if (HAS_Z180)
	{ CPU_Z180,		z180_get_info },
#endif
#if (HAS_SH2)
	{ CPU_SH2,		sh2_get_info },
#endif
#if (HAS_SH3)
	{ CPU_SH3,		sh3_get_info },
#endif
#if (HAS_ADSP2100)
	{ CPU_ADSP2100,	adsp2100_get_info },
#endif
#if (HAS_ADSP2101)
	{ CPU_ADSP2101,	adsp2101_get_info },
#endif
#if (HAS_ADSP2104)
	{ CPU_ADSP2104,	adsp2104_get_info },
#endif
#if (HAS_ADSP2105)
	{ CPU_ADSP2105,	adsp2105_get_info },
#endif
#if (HAS_ADSP2115)
	{ CPU_ADSP2115,	adsp2115_get_info },
#endif
#if (HAS_ADSP2181)
	{ CPU_ADSP2181,	adsp2181_get_info },
#endif
#if (HAS_R4600)
	{ CPU_R4600BE,	r4600be_get_info },
	{ CPU_R4600LE,	r4600le_get_info },
#endif
#if (HAS_R5000)
	{ CPU_R5000BE,	r5000be_get_info },
	{ CPU_R5000LE,	r5000le_get_info },
#endif
#if (HAS_8080)
	{ CPU_8080,	i8080_get_info },
#endif
#if (HAS_8085A)
	{ CPU_8085A,	i8085_get_info },
#endif
#if (HAS_M6502)
	{ CPU_M6502,	m6502_get_info },
#endif
#if (HAS_M65C02)
	{ CPU_M65C02,	m65c02_get_info },
#endif
#if (HAS_M65SC02)
	{ CPU_M65SC02,	m65sc02_get_info },
#endif
#if (HAS_M6510)
	{ CPU_M6510,	m6510_get_info },
#endif
#if (HAS_M6510T)
	{ CPU_M6510T,	m6510t_get_info },
#endif
#if (HAS_M7501)
	{ CPU_M7501,	m7501_get_info },
#endif
#if (HAS_M8502)
	{ CPU_M8502,	m8502_get_info },
#endif
#if (HAS_N2A03)
	{ CPU_N2A03,	n2a03_get_info },
#endif
#if (HAS_DECO16)
	{ CPU_DECO16,	deco16_get_info },
#endif
#if (HAS_H6280)
	{ CPU_H6280,	h6280_get_info },
#endif
#if (HAS_I86)
	{ CPU_I86,	i86_get_info },
#endif
#if (HAS_I88)
	{ CPU_I88,	i88_get_info },
#endif
#if (HAS_I186)
	{ CPU_I186,	i186_get_info },
#endif
#if (HAS_I188)
	{ CPU_I188,	i188_get_info },
#endif
#if (HAS_I286)
	{ CPU_I286,	i286_get_info },
#endif
#if (HAS_V20)
	{ CPU_V20,	v20_get_info },
#endif
#if (HAS_V30)
	{ CPU_V30,	v30_get_info },
#endif
#if (HAS_V25)
	{ CPU_V25,	v25_get_info },
#endif
#if (HAS_V33)
	{ CPU_V33,	v33_get_info },
#endif
#if (HAS_V60)
	{ CPU_V60,	v60_get_info },
#endif
#if (HAS_V70)
	{ CPU_V70,	v70_get_info },
#endif
#if (HAS_I8035)
	{ CPU_I8035,	i8035_get_info },
#endif
#if (HAS_I8039)
	{ CPU_I8039,	i8039_get_info },
#endif
#if (HAS_I8048)
	{ CPU_I8048,	i8048_get_info },
#endif
#if (HAS_N7751)
	{ CPU_N7751,	n7751_get_info },
#endif
#if (HAS_I8X41)
	{ CPU_I8X41,	i8x41_get_info },
#endif
#if (HAS_I8051)
	{ CPU_I8051,	i8051_get_info },
#endif
#if (HAS_I8052)
	{ CPU_I8052,	i8052_get_info },
#endif
#if (HAS_M6800)
	{ CPU_M6800,	m6800_get_info },
#endif
#if (HAS_M6801)
	{ CPU_M6801,	m6801_get_info },
#endif
#if (HAS_M6802)
	{ CPU_M6802,	m6802_get_info },
#endif
#if (HAS_M6803)
	{ CPU_M6803,	m6803_get_info },
#endif
#if (HAS_M6808)
	{ CPU_M6808,	m6808_get_info },
#endif
#if (HAS_HD63701)
	{ CPU_HD63701,	hd63701_get_info },
#endif
#if (HAS_NSC8105)
	{ CPU_NSC8105,	nsc8105_get_info },
#endif
#if (HAS_M6805)
	{ CPU_M6805,	m6805_get_info },
#endif
#if (HAS_M68705)
	{ CPU_M68705,	m68705_get_info },
#endif
#if (HAS_HD6309)
	{ CPU_HD6309,	hd6309_get_info },
#endif
#if (HAS_M6809)
	{ CPU_M6809,	m6809_get_info },
#endif
#if (HAS_KONAMI)
	{ CPU_KONAMI,	konami_get_info },
#endif
#if (HAS_T11)
	{ CPU_T11,	t11_get_info },
#endif
#if (HAS_S2650)
	{ CPU_S2650,	s2650_get_info },
#endif
#if (HAS_Z8000)
	{ CPU_Z8000,	z8000_get_info },
#endif
#if (HAS_HD63705)
	{ CPU_HD63705,	hd63705_get_info },
#endif
#if (HAS_TMS34010)
	{ CPU_TMS34010,	tms34010_get_info },
#endif
#if (HAS_TMS34020)
	{ CPU_TMS34020,	tms34020_get_info },
#endif
#if (HAS_TMS9980)
	{ CPU_TMS9980,	tms9980a_get_info },
#endif
#if (HAS_TMS9995)
	{ CPU_TMS9995,	tms9995_get_info },
#endif
#if (HAS_TMS32010)
	{ CPU_TMS32010,	tms32010_get_info },
#endif
#if (HAS_TMS32025)
	{ CPU_TMS32025,	tms32025_get_info },
#endif
#if (HAS_TMS32026)
	{ CPU_TMS32026,	tms32026_get_info },
#endif
#if (HAS_NAMCOC71)
	{ CPU_NAMCOC71,	c71_get_info },
#endif
#if (HAS_TMS32031)
	{ CPU_TMS32031,	tms32031_get_info },
#endif
#if (HAS_CCPU)
	{ CPU_CCPU,	ccpu_get_info },
#endif
#if (HAS_H83002)
	{ CPU_H83002,	h8_3002_get_info },
#endif
#if (HAS_I386)
	{ CPU_I386,	i386_get_info },
#endif
#if (HAS_MN10200)
	{ CPU_MN10200,	mn10200_get_info },
#endif
#if (HAS_M37702M2)
	{ CPU_M37702M2,	m37702m2_get_info },
#endif
#if (HAS_M37702S1)
	{ CPU_M37702S1,	m37702s1_get_info },
#endif
#if (HAS_M37710S4)
	{ CPU_M37710S4,	m37710s4_get_info },
#endif
#if (HAS_M37720S1)
	{ CPU_M37720S1,	m37720s1_get_info },
#endif
#if (HAS_M37730S2)
	{ CPU_M37730S2,	m37730s2_get_info },
#endif
#if (HAS_M37732S4)
	{ CPU_M37732S4,	m37732s4_get_info },
#endif
#if (HAS_ASAP)
	{ CPU_ASAP,	asap_get_info },
#endif
#if (HAS_UPD7810)
	{ CPU_UPD7810,	upd7810_get_info },
#endif
#if (HAS_UPD7807)
	{ CPU_UPD7807,	upd7807_get_info },
#endif
#if (HAS_JAGUAR)
	{ CPU_JAGUARGPU,	jaguargpu_get_info },
#endif
#if (HAS_JAGUAR)
	{ CPU_JAGUARDSP,	jaguardsp_get_info },
#endif
#if (HAS_R3000)
	{ CPU_R3000BE,	r3000be_get_info },
#endif
#if (HAS_R3000)
	{ CPU_R3000LE,	r3000le_get_info },
#endif
#if (HAS_ARM)
	{ CPU_ARM,	arm_get_info },
#endif
#if (HAS_ARM7)
	{ CPU_ARM7,	arm7_get_info },
	{ CPU_ARM946ES,	arm946es_get_info },
#endif
#if (HAS_DSP32C)
	{ CPU_DSP32C,	dsp32c_get_info },
#endif
#if (HAS_PIC16C55)
	{ CPU_PIC16C55,	pic16C55_get_info },
#endif
#if (HAS_PIC16C57)
	{ CPU_PIC16C57,	pic16C57_get_info },
#endif
#if (HAS_G65816)
	{ CPU_G65816,	g65816_get_info },
#endif
#if (HAS_SPC700)
	{ CPU_SPC700,	spc700_get_info },
#endif
#if (HAS_E132XS)
	{ CPU_E132XS,	e132xs_get_info },
#endif
#if (HAS_E116T)
	{ CPU_E116T,	e116t_get_info },
#endif
#if (HAS_E132N)
	{ CPU_E132N,	e132n_get_info },
#endif
#if (HAS_E132XT)
	{ CPU_E132XT,	e132xt_get_info },
#endif
#if (HAS_GMS30C2116)
	{ CPU_GMS30C2116,	gms30c2116_get_info },
#endif
#if (HAS_E132T)
	{ CPU_E132T,	e132t_get_info },
#endif
#if (HAS_E132XN)
	{ CPU_E132XN,	e132xn_get_info },
#endif
#if (HAS_E116XT)
	{ CPU_E116XT,	e116xt_get_info },
#endif
#if (HAS_GMS30C2132)
	{ CPU_GMS30C2132,	gms30c2132_get_info },
#endif
#if (HAS_GMS30C2232)
	{ CPU_GMS30C2232,	gms30c2232_get_info },
#endif
#if (HAS_KS0164)
	{ CPU_KS0164,	ks0164_get_info },
#endif
#if (HAS_I960)
	{ CPU_I960,	i960_get_info },
#endif
#if (HAS_MB86233)
	{ CPU_MB86233,	mb86233_get_info },
#endif
#if (HAS_MB86235)
	{ CPU_MB86235,	mb86235_get_info },
#endif
#if (HAS_ADSP21062)
	{ CPU_ADSP21062,	sharc_get_info },
#endif
#if (HAS_PIC16C54)
	{ CPU_PIC16C54,	pic16C54_get_info },
#endif
#if (HAS_PIC16C56)
	{ CPU_PIC16C56,	pic16C56_get_info },
#endif
#if (HAS_PIC16C58)
	{ CPU_PIC16C58,	pic16C58_get_info },
#endif
#if (HAS_M6509)
	{ CPU_M6509,	m6509_get_info },
#endif
#if (HAS_M65CE02)
	{ CPU_M65CE02,	m65ce02_get_info },
#endif
#if (HAS_M4510)
	{ CPU_M4510,	m4510_get_info },
#endif
#if (HAS_TMS9900)
	{ CPU_TMS9900,	tms9900_get_info },
#endif
#if (HAS_TMS9940)
	{ CPU_TMS9940,	tms9940_get_info },
#endif
#if (HAS_TMS9985)
	{ CPU_TMS9985,	tms9985_get_info },
#endif
#if (HAS_TMS9989)
	{ CPU_TMS9989,	tms9989_get_info },
#endif
#if (HAS_TMS99105A)
	{ CPU_TMS99105A,	tms99105a_get_info },
#endif
#if (HAS_TMS99110A)
	{ CPU_TMS99110A,	tms99110a_get_info },
#endif
#if (HAS_DRZ80)
	{ CPU_DRZ80,	drz80_get_info },
#endif
#if (HAS_CYCLONE)
	{ CPU_CYCLONE,	cyclone_get_info },
#endif
	{ CPU_DUMMY,	dummy_get_info },
	{ -1, NULL }
};

static void cpuintrf_setup_all(void)
{
	static int done = 0;
	int i;

	if (done)
		return;
	done = 1;
	for (i = 0; cpu_get_info_list[i].get_info; i++)
		cpuintrf_setup(cpu_get_info_list[i].cputype, cpu_get_info_list[i].get_info);
}


const struct cpu_interface *cputype_get_interface(int cputype)
{
	cpuintrf_setup_all();
	return &cpuintrf[cputype];
}



/*************************************
 *
 *	Other variables we own
 *
 *************************************/

int activecpu;		/* index of active CPU (or -1) */
int executingcpu;	/* index of executing CPU (or -1) */
int totalcpu;		/* total number of CPUs */

static struct cpu_instance cpu[MAX_CPU];

static int cpu_active_context[CPU_COUNT];
static int cpu_context_stack[4];
static int cpu_context_stack_ptr;

static unsigned (*cpu_dasm_override)(int cpunum, char *buffer, unsigned pc);



/*************************************
 *
 *	Set a new CPU context
 *
 *************************************/

INLINE void set_cpu_context(int cpunum)
{
	int newfamily = cpu[cpunum].family;
	int oldcontext = cpu_active_context[newfamily];

	/* if we need to change contexts, save the one that was there */
	if (oldcontext != cpunum && oldcontext != -1)
		(*cpu[oldcontext].intf.get_context)(cpu[oldcontext].context);

	/* swap memory spaces */
	activecpu = cpunum;
	memory_set_context(cpunum);

	/* if the new CPU's context is not swapped in, do it now */
	if (oldcontext != cpunum)
	{
		(*cpu[cpunum].intf.set_context)(cpu[cpunum].context);
		cpu_active_context[newfamily] = cpunum;
	}
}



/*************************************
 *
 *	Push/pop to a new CPU context
 *
 *************************************/

void cpuintrf_push_context(int cpunum)
{
	/* push the old context onto the stack */
	cpu_context_stack[cpu_context_stack_ptr++] = activecpu;

	/* do the rest only if this isn't the activecpu */
	if (cpunum != activecpu && cpunum != -1)
		set_cpu_context(cpunum);

	/* this is now the active CPU */
	activecpu = cpunum;
}


void cpuintrf_pop_context(void)
{
	/* push the old context onto the stack */
	int cpunum = cpu_context_stack[--cpu_context_stack_ptr];

	/* do the rest only if this isn't the activecpu */
	if (cpunum != activecpu && cpunum != -1)
		set_cpu_context(cpunum);

	/* this is now the active CPU */
	activecpu = cpunum;
}



/*************************************
 *
 *	Initialize a single CPU
 *
 *************************************/

int cpuintrf_init(void)
{
	int cputype;

	cpuintrf_setup_all();

	/* verify the order of entries in the cpuintrf[] array */
	for (cputype = 0; cputype < CPU_COUNT; cputype++)
	{
		/* make sure the index in the array matches the current index */
		if (cpuintrf[cputype].cpu_num != cputype)
		{
			log_cb(RETRO_LOG_ERROR, LOGPRE "CPU #%d [%s] wrong ID %d: check enum CPU_... in src/cpuintrf.h!\n", cputype, cputype_name(cputype), cpuintrf[cputype].cpu_num);
			exit(1);
		}

		/* also reset the active CPU context info */
		cpu_active_context[cputype] = -1;
	}

	/* zap the CPU data structure */
	memset(cpu, 0, sizeof(cpu));
	totalcpu = 0;
	cpu_dasm_override = NULL;

	/* reset the context stack */
	memset(cpu_context_stack, -1, sizeof(cpu_context_stack));
	cpu_context_stack_ptr = 0;

	/* nothing active, nothing executing */
	activecpu = -1;
	executingcpu = -1;

	return 0;
}



/*************************************
 *
 *	Set the disassembly override proc
 *
 *************************************/

void cpuintrf_set_dasm_override(unsigned (*dasm_override)(int cpunum, char *buffer, unsigned pc))
{
	cpu_dasm_override = dasm_override;
}



/*************************************
 *
 *	Initialize a single CPU
 *
 *************************************/

int cpuintrf_init_cpu(int cpunum, int cputype)
{
	char familyname[256];
	int j, size;

	/* fill in the type and interface */
	cpu[cpunum].intf = cpuintrf[cputype];
	cpu[cpunum].cputype = cputype;

	/* determine the family index */
	strcpy(familyname, cputype_core_file(cputype));
	for (j = 0; j < CPU_COUNT; j++)
		if (!strcmp(familyname, cputype_core_file(j)))
		{
			cpu[cpunum].family = j;
			break;
		}

	/* determine the context size */
	size = cpu[cpunum].intf.context_size;
	if (size == 0)
	{
		/* that can't really be true */
		/*logerror("CPU #%d claims to need no context buffer!\n", cpunum);*/
		return 1;
	}

	/* allocate a context buffer for the CPU */
	cpu[cpunum].context = calloc(1, size);
	if (cpu[cpunum].context == NULL)
	{
		/* that's really bad :( */
		/*logerror("CPU #%d failed to allocate context buffer (%d bytes)!\n", cpunum, size);*/
		return 1;
	}

	/* zap the context buffer */
	memset(cpu[cpunum].context, 0, size);

	/* initialize the CPU and stash the context */
	activecpu = cpunum;
	(*cpu[cpunum].intf.init)();
	(*cpu[cpunum].intf.get_context)(cpu[cpunum].context);
	activecpu = -1;

	/* clear out the registered CPU for this family */
	cpu_active_context[cpu[cpunum].family] = -1;

	/* make sure the total includes us */
	totalcpu = cpunum + 1;

	return 0;
}



/*************************************
 *
 *	Exit/free a single CPU
 *
 *************************************/

void cpuintrf_exit_cpu(int cpunum)
{
	/* if the CPU core defines an exit function, call it now */
	if (cpu[cpunum].intf.exit)
		(*cpu[cpunum].intf.exit)();

	/* free the context buffer for that CPU */
	if (cpu[cpunum].context)
		free(cpu[cpunum].context);
	cpu[cpunum].context = NULL;
}



/*************************************
 *
 *	Interfaces to the active CPU
 *
 *************************************/

/*--------------------------
 	Adjust/get icount
--------------------------*/

void activecpu_adjust_icount(int delta)
{
	VERIFY_ACTIVECPU_VOID(activecpu_adjust_icount);
	*cpu[activecpu].intf.icount += delta;
}


int activecpu_get_icount(void)
{
	VERIFY_ACTIVECPU(0, activecpu_get_icount);
	return *cpu[activecpu].intf.icount;
}


/*--------------------------
 	Reset banking pointers
--------------------------*/

void activecpu_reset_banking(void)
{
	VERIFY_ACTIVECPU_VOID(activecpu_reset_banking);
	memory_set_opbase(activecpu_get_pc_byte());
}


/*--------------------------
 	IRQ line setting
--------------------------*/

void activecpu_set_input_line(int irqline, int state)
{
	VERIFY_ACTIVECPU_VOID(activecpu_set_input_line);
	if (state != INTERNAL_CLEAR_LINE && state != INTERNAL_ASSERT_LINE)
	{
		/*logerror("activecpu_set_input_line called when cpunum_set_input_line should have been used!\n");*/
		return;
	}
	intf_set_irq_line(&cpu[activecpu].intf, irqline, state - INTERNAL_CLEAR_LINE);
}


/*--------------------------
 	Get/set registers
--------------------------*/

unsigned activecpu_get_reg(int regnum)
{
	VERIFY_ACTIVECPU(0, activecpu_get_reg);
	return intf_get_reg(&cpu[activecpu].intf, regnum);
}


void activecpu_set_reg(int regnum, unsigned val)
{
	VERIFY_ACTIVECPU_VOID(activecpu_set_reg);
	intf_set_reg(&cpu[activecpu].intf, regnum, val);
}


/*--------------------------
 	Get/set PC
--------------------------*/

offs_t activecpu_get_pc_byte(void)
{
	offs_t pc;
	int shift;

	VERIFY_ACTIVECPU(0, activecpu_get_pc_byte);
	shift = cpu[activecpu].intf.address_shift;
	pc = intf_get_reg(&cpu[activecpu].intf, REG_PC);
	return (shift < 0) ? (pc << -shift) : (pc >> shift);
}


void activecpu_set_op_base(unsigned val)
{
	VERIFY_ACTIVECPU_VOID(activecpu_set_op_base);
	memory_set_opbase(val);
}


/*--------------------------
 	Disassembly
--------------------------*/

static unsigned internal_dasm(int cpunum, char *buffer, unsigned pc)
{
	unsigned result;
	if (cpu_dasm_override)
	{
		result = cpu_dasm_override(cpunum, buffer, pc);
		if (result)
			return result;
	}
	return dasm_length((*cpu[cpunum].intf.disassemble)(buffer, pc));
}



unsigned activecpu_dasm(char *buffer, unsigned pc)
{
	VERIFY_ACTIVECPU(1, activecpu_dasm);
	return internal_dasm(activecpu, buffer, pc);
}


/*--------------------------
 	Register dumps
--------------------------*/

const char *activecpu_flags(void)
{
	VERIFY_ACTIVECPU("", activecpu_flags);
	return intf_string(&cpu[activecpu].intf, CPUINFO_STR_FLAGS);
}


const char *activecpu_dump_reg(int regnum)
{
	VERIFY_ACTIVECPU("", activecpu_dump_reg);
	return intf_string(&cpu[activecpu].intf, CPUINFO_STR_REGISTER + regnum);
}


/*--------------------------
 	State dumps
--------------------------*/

const char *activecpu_dump_state(void)
{
	static char buffer[1024+1];
	unsigned addr_width = (activecpu_address_bits() + 3) / 4;
	char *dst = buffer;
	const char *src;
	const INT8 *regs;
	int width;

	VERIFY_ACTIVECPU("", activecpu_dump_state);

	dst += sprintf(dst, "CPU #%d [%s]\n", activecpu, activecpu_name());
	width = 0;
	regs = (INT8 *)activecpu_reg_layout();
	while (*regs)
	{
		if (*regs == -1)
		{
			dst += sprintf(dst, "\n");
			width = 0;
		}
		else
		{
			src = activecpu_dump_reg(*regs);
			if (*src)
			{
				if (width + strlen(src) + 1 >= 80)
				{
					dst += sprintf(dst, "\n");
					width = 0;
				}
				dst += sprintf(dst, "%s ", src);
				width += strlen(src) + 1;
			}
		}
		regs++;
	}
	dst += sprintf(dst, "\n%0*X: ", addr_width, activecpu_get_pc());
	activecpu_dasm(dst, activecpu_get_pc());
	strcat(dst, "\n\n");

	return buffer;
}


/*--------------------------
 	Get/set static info
--------------------------*/

#define CPU_FUNC(rettype, name, defresult, result)			\
rettype name(void)	 										\
{ 															\
	VERIFY_ACTIVECPU(defresult, name)						\
	return result;											\
}

CPU_FUNC(int,          activecpu_default_irq_vector, 0,  cpu[activecpu].intf.default_vector)
CPU_FUNC(unsigned,     activecpu_address_bits,       0,  cpu[activecpu].intf.address_bits)
CPU_FUNC(unsigned,     activecpu_address_mask,       0,  0xffffffffUL >> (32 - cpu[activecpu].intf.address_bits))
CPU_FUNC(int,          activecpu_address_shift,      0,  cpu[activecpu].intf.address_shift)
CPU_FUNC(unsigned,     activecpu_endianess,          0,  cpu[activecpu].intf.endianess)
CPU_FUNC(unsigned,     activecpu_databus_width,      0,  cpu[activecpu].intf.databus_width)
CPU_FUNC(unsigned,     activecpu_align_unit,         0,  cpu[activecpu].intf.align_unit)
CPU_FUNC(unsigned,     activecpu_max_inst_len,       0,  cpu[activecpu].intf.max_inst_len)
CPU_FUNC(const char *, activecpu_name,               "", intf_string(&cpu[activecpu].intf, CPUINFO_STR_NAME))
CPU_FUNC(const char *, activecpu_core_family,        "", intf_string(&cpu[activecpu].intf, CPUINFO_STR_CORE_FAMILY))
CPU_FUNC(const char *, activecpu_core_version,       "", intf_string(&cpu[activecpu].intf, CPUINFO_STR_CORE_VERSION))
CPU_FUNC(const char *, activecpu_core_file,          "", intf_string(&cpu[activecpu].intf, CPUINFO_STR_CORE_FILE))
CPU_FUNC(const char *, activecpu_core_credits,       "", intf_string(&cpu[activecpu].intf, CPUINFO_STR_CORE_CREDITS))
CPU_FUNC(const char *, activecpu_reg_layout,         "", (const char *)info_get_ptr((cpu[activecpu].intf).get_info, CPUINFO_PTR_REGISTER_LAYOUT))
CPU_FUNC(const char *, activecpu_win_layout,         "", (const char *)info_get_ptr((cpu[activecpu].intf).get_info, CPUINFO_PTR_WINDOW_LAYOUT))



/*************************************
 *
 *	Interfaces to a specific CPU
 *
 *************************************/

/*--------------------------
 	Execute
--------------------------*/

int cpunum_execute(int cpunum, int cycles)
{
	int ran;
	VERIFY_CPUNUM(0, cpunum_execute);
	cpuintrf_push_context(cpunum);
	executingcpu = cpunum;
	memory_set_opbase(activecpu_get_pc_byte());
	ran = (*cpu[cpunum].intf.execute)(cycles);
	executingcpu = -1;
	cpuintrf_pop_context();
	return ran;
}


/*--------------------------
 	Reset and set IRQ ack
--------------------------*/

void cpunum_reset(int cpunum, void *param, int (*irqack)(int))
{
	VERIFY_CPUNUM_VOID(cpunum_reset);
	cpuintrf_push_context(cpunum);
	memory_set_opbase(0);
	(*cpu[cpunum].intf.reset)(param);
	if (irqack)
		intf_set_irq_callback(&cpu[cpunum].intf, irqack);
	cpuintrf_pop_context();
}


/*--------------------------
 	Read a byte
--------------------------*/

data8_t cpunum_read_byte(int cpunum, offs_t address)
{
	int result;
	VERIFY_CPUNUM(0, cpunum_read_byte);
	cpuintrf_push_context(cpunum);
	result = program_read_byte(address);
	cpuintrf_pop_context();
	return result;
}


/*--------------------------
 	Write a byte
--------------------------*/

void cpunum_write_byte(int cpunum, offs_t address, data8_t data)
{
	VERIFY_CPUNUM_VOID(cpunum_write_byte);
	cpuintrf_push_context(cpunum);
	program_write_byte(address, data);
	cpuintrf_pop_context();
}


/*--------------------------
 	Read/write a run of bytes
 	(as cpunum_read_byte/
 	cpunum_write_byte on each,
 	one context switch)
--------------------------*/

void cpunum_read_bytes(int cpunum, offs_t address, UINT8 *data, UINT32 count)
{
	VERIFY_CPUNUM_VOID(cpunum_read_bytes);
	cpuintrf_push_context(cpunum);
	while (count--)
		*data++ = program_read_byte(address++);
	cpuintrf_pop_context();
}

void cpunum_write_bytes(int cpunum, offs_t address, const UINT8 *data, UINT32 count)
{
	VERIFY_CPUNUM_VOID(cpunum_write_bytes);
	cpuintrf_push_context(cpunum);
	while (count--)
		program_write_byte(address++, *data++);
	cpuintrf_pop_context();
}


/*--------------------------
 	Get context pointer
--------------------------*/

void *cpunum_get_context_ptr(int cpunum)
{
	VERIFY_CPUNUM(NULL, cpunum_get_context_ptr);
	return (cpu_active_context[cpu[cpunum].family] == cpunum) ? NULL : cpu[cpunum].context;
}

/* the context buffer of a CPU, also from its init function (when the CPU
   does not count in totalcpu yet), whether it is active or not */
void *cpunum_get_context_buffer(int cpunum)
{
	if (cpunum < 0 || cpunum >= MAX_CPU)
		return NULL;
	return cpu[cpunum].context;
}


/*--------------------------
 	Get/set registers
--------------------------*/

unsigned cpunum_get_reg(int cpunum, int regnum)
{
	unsigned result;
	VERIFY_CPUNUM(0, cpunum_get_reg);
	cpuintrf_push_context(cpunum);
	result = intf_get_reg(&cpu[cpunum].intf, regnum);
	cpuintrf_pop_context();
	return result;
}


void cpunum_set_reg(int cpunum, int regnum, unsigned val)
{
	VERIFY_CPUNUM_VOID(cpunum_set_reg);
	cpuintrf_push_context(cpunum);
	intf_set_reg(&cpu[cpunum].intf, regnum, val);
	cpuintrf_pop_context();
}


/*--------------------------
 	Get/set PC
--------------------------*/

offs_t cpunum_get_pc_byte(int cpunum)
{
	offs_t pc;
	int shift;

	VERIFY_CPUNUM(0, cpunum_get_pc_byte);
	shift = cpu[cpunum].intf.address_shift;
	cpuintrf_push_context(cpunum);
	pc = intf_get_reg(&cpu[cpunum].intf, REG_PC);
	cpuintrf_pop_context();
	return (shift < 0) ? (pc << -shift) : (pc >> shift);
}


void cpunum_set_op_base(int cpunum, unsigned val)
{
	VERIFY_CPUNUM_VOID(cpunum_set_op_base);
	cpuintrf_push_context(cpunum);
	memory_set_opbase(val);
	cpuintrf_pop_context();
}


/*--------------------------
 	Disassembly
--------------------------*/

unsigned cpunum_dasm(int cpunum, char *buffer, unsigned pc)
{
	unsigned result;
	VERIFY_CPUNUM(1, cpunum_dasm);
	cpuintrf_push_context(cpunum);
	result = internal_dasm(cpunum, buffer, pc);
	cpuintrf_pop_context();
	return result;
}


/*--------------------------
 	Register dumps
--------------------------*/

const char *cpunum_flags(int cpunum)
{
	const char *result;
	VERIFY_CPUNUM("", cpunum_flags);
	cpuintrf_push_context(cpunum);
	result = intf_string(&cpu[cpunum].intf, CPUINFO_STR_FLAGS);
	cpuintrf_pop_context();
	return result;
}


const char *cpunum_dump_reg(int cpunum, int regnum)
{
	const char *result;
	VERIFY_CPUNUM("", cpunum_dump_reg);
	cpuintrf_push_context(cpunum);
	result = intf_string(&cpu[cpunum].intf, CPUINFO_STR_REGISTER + regnum);
	cpuintrf_pop_context();
	return result;
}


/*--------------------------
 	State dumps
--------------------------*/

const char *cpunum_dump_state(int cpunum)
{
	static char buffer[1024+1];
	VERIFY_CPUNUM("", cpunum_dump_state);
	cpuintrf_push_context(cpunum);
	strcpy(buffer, activecpu_dump_state());
	cpuintrf_pop_context();
	return buffer;
}


/*--------------------------
 	Get/set static info
--------------------------*/

#define CPUNUM_FUNC(rettype, name, defresult, result)		\
rettype name(int cpunum)									\
{ 															\
	VERIFY_CPUNUM(defresult, name)							\
	return result;											\
}

CPUNUM_FUNC(int,          cpunum_default_irq_vector, 0,  cpu[cpunum].intf.default_vector)
CPUNUM_FUNC(unsigned,     cpunum_address_bits,       0,  cpu[cpunum].intf.address_bits)
CPUNUM_FUNC(unsigned,     cpunum_address_mask,       0,  0xffffffffUL >> (32 - cpu[cpunum].intf.address_bits))
CPUNUM_FUNC(int,          cpunum_address_shift,      0,  cpu[cpunum].intf.address_shift)
CPUNUM_FUNC(unsigned,     cpunum_endianess,          0,  cpu[cpunum].intf.endianess)
CPUNUM_FUNC(unsigned,     cpunum_databus_width,      0,  cpu[cpunum].intf.databus_width)
CPUNUM_FUNC(unsigned,     cpunum_align_unit,         0,  cpu[cpunum].intf.align_unit)
CPUNUM_FUNC(unsigned,     cpunum_max_inst_len,       0,  cpu[cpunum].intf.max_inst_len)
CPUNUM_FUNC(const char *, cpunum_name,               "", intf_string(&cpu[cpunum].intf, CPUINFO_STR_NAME))
CPUNUM_FUNC(const char *, cpunum_core_family,        "", intf_string(&cpu[cpunum].intf, CPUINFO_STR_CORE_FAMILY))
CPUNUM_FUNC(const char *, cpunum_core_version,       "", intf_string(&cpu[cpunum].intf, CPUINFO_STR_CORE_VERSION))
CPUNUM_FUNC(const char *, cpunum_core_file,          "", intf_string(&cpu[cpunum].intf, CPUINFO_STR_CORE_FILE))
CPUNUM_FUNC(const char *, cpunum_core_credits,       "", intf_string(&cpu[cpunum].intf, CPUINFO_STR_CORE_CREDITS))
CPUNUM_FUNC(const char *, cpunum_reg_layout,         "", (const char *)info_get_ptr((cpu[cpunum].intf).get_info, CPUINFO_PTR_REGISTER_LAYOUT))
CPUNUM_FUNC(const char *, cpunum_win_layout,         "", (const char *)info_get_ptr((cpu[cpunum].intf).get_info, CPUINFO_PTR_WINDOW_LAYOUT))



/*************************************
 *
 *	Static info about a type of CPU
 *
 *************************************/

#define CPUTYPE_FUNC(rettype, name, defresult, result)		\
rettype name(int cputype)									\
{ 															\
	cpuintrf_setup_all();										\
	if (cputype >= 0 && cputype < CPU_COUNT)				\
		return result;										\
	return defresult;										\
}

CPUTYPE_FUNC(int,          cputype_default_irq_vector, 0,  cpuintrf[cputype].default_vector)
CPUTYPE_FUNC(unsigned,     cputype_address_bits,       0,  cpuintrf[cputype].address_bits)
CPUTYPE_FUNC(unsigned,     cputype_address_mask,       0,  0xffffffffUL >> (32 - cpuintrf[cputype].address_bits))
CPUTYPE_FUNC(int,          cputype_address_shift,      0,  cpuintrf[cputype].address_shift)
CPUTYPE_FUNC(unsigned,     cputype_endianess,          0,  cpuintrf[cputype].endianess)
CPUTYPE_FUNC(unsigned,     cputype_align_unit,         0,  cpuintrf[cputype].align_unit)
CPUTYPE_FUNC(unsigned,     cputype_max_inst_len,       0,  cpuintrf[cputype].max_inst_len)
CPUTYPE_FUNC(const char *, cputype_name,               "", intf_string(&cpuintrf[cputype], CPUINFO_STR_NAME))
CPUTYPE_FUNC(const char *, cputype_core_family,        "", intf_string(&cpuintrf[cputype], CPUINFO_STR_CORE_FAMILY))
CPUTYPE_FUNC(const char *, cputype_core_version,       "", intf_string(&cpuintrf[cputype], CPUINFO_STR_CORE_VERSION))
CPUTYPE_FUNC(const char *, cputype_core_file,          "", intf_string(&cpuintrf[cputype], CPUINFO_STR_CORE_FILE))
CPUTYPE_FUNC(const char *, cputype_core_credits,       "", intf_string(&cpuintrf[cputype], CPUINFO_STR_CORE_CREDITS))
CPUTYPE_FUNC(const char *, cputype_reg_layout,         "", (const char *)info_get_ptr((cpuintrf[cputype]).get_info, CPUINFO_PTR_REGISTER_LAYOUT))
CPUTYPE_FUNC(const char *, cputype_win_layout,         "", (const char *)info_get_ptr((cpuintrf[cputype]).get_info, CPUINFO_PTR_WINDOW_LAYOUT))



/*************************************
 *
 *	Dump states of all CPUs
 *
 *************************************/

void cpu_dump_states(void)
{
	int cpunum;

	for (cpunum = 0; cpunum < totalcpu; cpunum++)
		puts(cpunum_dump_state(cpunum));
	fflush(stdout);
}



/*************************************
 *
 *	Dummy CPU definition
 *
 *************************************/

static int dummy_icount;

static void dummy_init(void) { }
static void dummy_reset(void *param) { }
static void dummy_exit(void) { }
static int dummy_execute(int cycles) { return cycles; }
static void dummy_get_context(void *regs) { }
static void dummy_set_context(void *regs) { }

static offs_t dummy_dasm(char *buffer, offs_t pc)
{
	strcpy(buffer, "???");
	return 1;
}

static void dummy_set_info(UINT32 state, union cpuinfo *info)
{
}

void dummy_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		case CPUINFO_INT_CONTEXT_SIZE:					info->i = 0;							break;
		case CPUINFO_INT_INPUT_LINES:					info->i = 1;							break;
		case CPUINFO_INT_DEFAULT_IRQ_VECTOR:			info->i = 0;							break;
		case CPUINFO_INT_ENDIANNESS:					info->i = CPU_IS_LE;					break;
		case CPUINFO_INT_CLOCK_DIVIDER:					info->i = 1;							break;
		case CPUINFO_INT_MIN_INSTRUCTION_BYTES:			info->i = 1;							break;
		case CPUINFO_INT_MAX_INSTRUCTION_BYTES:			info->i = 1;							break;
		case CPUINFO_INT_MIN_CYCLES:					info->i = 1;							break;
		case CPUINFO_INT_MAX_CYCLES:					info->i = 1;							break;

		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_PROGRAM:	info->i = 8;					break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_PROGRAM: info->i = 16;					break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_PROGRAM: info->i = 0;					break;

		case CPUINFO_PTR_SET_INFO:						info->setinfo = dummy_set_info;			break;
		case CPUINFO_PTR_GET_CONTEXT:					info->getcontext = dummy_get_context;	break;
		case CPUINFO_PTR_SET_CONTEXT:					info->setcontext = dummy_set_context;	break;
		case CPUINFO_PTR_INIT:							info->init = dummy_init;				break;
		case CPUINFO_PTR_RESET:							info->reset = dummy_reset;				break;
		case CPUINFO_PTR_EXIT:							info->exit = dummy_exit;				break;
		case CPUINFO_PTR_EXECUTE:						info->execute = dummy_execute;			break;
		case CPUINFO_PTR_BURN:							info->burn = NULL;						break;
		case CPUINFO_PTR_DISASSEMBLE:					info->disassemble = dummy_dasm;			break;
		case CPUINFO_PTR_INSTRUCTION_COUNTER:			info->icount = &dummy_icount;			break;
		case CPUINFO_PTR_WINDOW_LAYOUT:					info->p = default_win_layout;			break;

		case CPUINFO_STR_NAME:							strcpy(info->s = cpuintrf_temp_str(), "");				break;
		case CPUINFO_STR_CORE_FAMILY:					strcpy(info->s = cpuintrf_temp_str(), "no CPU");		break;
		case CPUINFO_STR_CORE_VERSION:					strcpy(info->s = cpuintrf_temp_str(), "0.0");			break;
		case CPUINFO_STR_CORE_FILE:						strcpy(info->s = cpuintrf_temp_str(), __FILE__);		break;
		case CPUINFO_STR_CORE_CREDITS:					strcpy(info->s = cpuintrf_temp_str(), "The MAME team.");	break;
	}
}



INT64 cputype_get_info_int(int cputype, UINT32 state)
{
	cpuintrf_setup_all();
	if (cputype < 0 || cputype >= CPU_COUNT || !cpuintrf[cputype].get_info)
		return 0;
	return info_get_int(cpuintrf[cputype].get_info, state);
}

void *cputype_get_info_ptr(int cputype, UINT32 state)
{
	cpuintrf_setup_all();
	if (cputype < 0 || cputype >= CPU_COUNT || !cpuintrf[cputype].get_info)
		return NULL;
	return info_get_ptr(cpuintrf[cputype].get_info, state);
}

genf *cputype_get_info_fct(int cputype, UINT32 state)
{
	cpuintrf_setup_all();
	if (cputype < 0 || cputype >= CPU_COUNT || !cpuintrf[cputype].get_info)
		return NULL;
	return info_get_func(cpuintrf[cputype].get_info, state);
}

const char *cputype_get_info_string(int cputype, UINT32 state)
{
	union cpuinfo info;
	cpuintrf_setup_all();
	if (cputype < 0 || cputype >= CPU_COUNT || !cpuintrf[cputype].get_info)
		return "";
	info.s = NULL;
	(*cpuintrf[cputype].get_info)(state, &info);
	return info.s ? info.s : "";
}

unsigned cputype_databus_width(int cputype, int space)
{
	cpuintrf_setup_all();
	if (cputype < 0 || cputype >= CPU_COUNT || space < 0 || space >= ADDRESS_SPACES)
		return 0;
	return cpuintrf[cputype].space_dbits[space];
}

unsigned cputype_addrbus_width(int cputype, int space)
{
	cpuintrf_setup_all();
	if (cputype < 0 || cputype >= CPU_COUNT || space < 0 || space >= ADDRESS_SPACES)
		return 0;
	return cpuintrf[cputype].space_abits[space];
}

int cputype_addrbus_shift(int cputype, int space)
{
	cpuintrf_setup_all();
	if (cputype < 0 || cputype >= CPU_COUNT || space < 0 || space >= ADDRESS_SPACES)
		return 0;
	return cpuintrf[cputype].space_shift[space];
}


INT64 activecpu_get_info_int(UINT32 state)
{
	VERIFY_ACTIVECPU(0, activecpu_get_info_int);
	return info_get_int(cpu[activecpu].intf.get_info, state);
}

void *activecpu_get_info_ptr(UINT32 state)
{
	VERIFY_ACTIVECPU(NULL, activecpu_get_info_ptr);
	return info_get_ptr(cpu[activecpu].intf.get_info, state);
}

genf *activecpu_get_info_fct(UINT32 state)
{
	VERIFY_ACTIVECPU(NULL, activecpu_get_info_fct);
	return info_get_func(cpu[activecpu].intf.get_info, state);
}

const char *activecpu_get_info_string(UINT32 state)
{
	union cpuinfo info;
	VERIFY_ACTIVECPU("", activecpu_get_info_string);
	info.s = NULL;
	(*cpu[activecpu].intf.get_info)(state, &info);
	return info.s ? info.s : "";
}

void activecpu_set_info_int(UINT32 state, INT64 data)
{
	union cpuinfo info;
	VERIFY_ACTIVECPU_VOID(activecpu_set_info_int);
	if (!cpu[activecpu].intf.set_info)
		return;
	info.i = data;
	(*cpu[activecpu].intf.set_info)(state, &info);
}

void activecpu_set_info_ptr(UINT32 state, void *data)
{
	union cpuinfo info;
	VERIFY_ACTIVECPU_VOID(activecpu_set_info_ptr);
	if (!cpu[activecpu].intf.set_info)
		return;
	info.p = data;
	(*cpu[activecpu].intf.set_info)(state, &info);
}

void activecpu_set_info_fct(UINT32 state, genf *data)
{
	union cpuinfo info;
	VERIFY_ACTIVECPU_VOID(activecpu_set_info_fct);
	if (!cpu[activecpu].intf.set_info)
		return;
	info.f = data;
	(*cpu[activecpu].intf.set_info)(state, &info);
}

void activecpu_set_opbase(unsigned val)
{
	VERIFY_ACTIVECPU_VOID(activecpu_set_opbase);
	memory_set_opbase(val);
}


INT64 cpunum_get_info_int(int cpunum, UINT32 state)
{
	INT64 result;
	VERIFY_CPUNUM(0, cpunum_get_info_int);
	cpuintrf_push_context(cpunum);
	result = info_get_int(cpu[cpunum].intf.get_info, state);
	cpuintrf_pop_context();
	return result;
}

void *cpunum_get_info_ptr(int cpunum, UINT32 state)
{
	void *result;
	VERIFY_CPUNUM(NULL, cpunum_get_info_ptr);
	cpuintrf_push_context(cpunum);
	result = info_get_ptr(cpu[cpunum].intf.get_info, state);
	cpuintrf_pop_context();
	return result;
}

genf *cpunum_get_info_fct(int cpunum, UINT32 state)
{
	genf *result;
	VERIFY_CPUNUM(NULL, cpunum_get_info_fct);
	cpuintrf_push_context(cpunum);
	result = info_get_func(cpu[cpunum].intf.get_info, state);
	cpuintrf_pop_context();
	return result;
}

const char *cpunum_get_info_string(int cpunum, UINT32 state)
{
	union cpuinfo info;
	VERIFY_CPUNUM("", cpunum_get_info_string);
	cpuintrf_push_context(cpunum);
	info.s = NULL;
	(*cpu[cpunum].intf.get_info)(state, &info);
	cpuintrf_pop_context();
	return info.s ? info.s : "";
}

void cpunum_set_info_int(int cpunum, UINT32 state, INT64 data)
{
	union cpuinfo info;
	VERIFY_CPUNUM_VOID(cpunum_set_info_int);
	if (!cpu[cpunum].intf.set_info)
		return;
	cpuintrf_push_context(cpunum);
	info.i = data;
	(*cpu[cpunum].intf.set_info)(state, &info);
	cpuintrf_pop_context();
}

void cpunum_set_info_ptr(int cpunum, UINT32 state, void *data)
{
	union cpuinfo info;
	VERIFY_CPUNUM_VOID(cpunum_set_info_ptr);
	if (!cpu[cpunum].intf.set_info)
		return;
	cpuintrf_push_context(cpunum);
	info.p = data;
	(*cpu[cpunum].intf.set_info)(state, &info);
	cpuintrf_pop_context();
}


#define TEMP_STRING_POOL_ENTRIES 16
static char temp_string_pool[TEMP_STRING_POOL_ENTRIES][256];
static int temp_string_pool_index;

char *cpuintrf_temp_str(void)
{
	char *string = &temp_string_pool[temp_string_pool_index++ % TEMP_STRING_POOL_ENTRIES][0];
	string[0] = 0;
	return string;
}

void cpunum_set_info_fct(int cpunum, UINT32 state, genf *data)
{
	union cpuinfo info;
	VERIFY_CPUNUM_VOID(cpunum_set_info_fct);
	if (!cpu[cpunum].intf.set_info)
		return;
	cpuintrf_push_context(cpunum);
	info.f = data;
	(*cpu[cpunum].intf.set_info)(state, &info);
	cpuintrf_pop_context();
}
