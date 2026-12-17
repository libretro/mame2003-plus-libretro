/****************************************************************************
*			  real mode i286 emulator v1.4 by Fabrice Frances				*
*				(initial work based on David Hedley's pcemu)                *
****************************************************************************/
/* 26.March 2000 PeT changed set_irq_line */

#include <stdio.h>
#include <string.h>
#include "host.h"
#include "cpuintrf.h"
#include "memory.h"
#include "mamedbg.h"
#include "mame.h"
#include "state.h"

#include "i86.h"
#include "i86intf.h"
#include "i88intf.h"
#include "i188intf.h"


/* All pre-i286 CPUs have a 1MB address space */
#define AMASK	0xfffff


static UINT8 i86_reg_layout[] =
{
	I86_AX, I86_BX, I86_DS, I86_ES, I86_SS, I86_FLAGS, I86_CS, I86_VECTOR, -1,
	I86_CX, I86_DX, I86_SI, I86_DI, I86_SP, I86_BP, I86_IP,
	I86_IRQ_STATE, I86_NMI_STATE, 0
};

/* Layout of the debugger windows x,y,w,h */
static UINT8 i86_win_layout[] =
{
	0, 0, 80, 2,					   /* register window (top rows) */
	0, 3, 34, 19,					   /* disassembler window (left colums) */
	35, 3, 45, 9,					   /* memory #1 window (right, upper middle) */
	35, 13, 45, 9,					   /* memory #2 window (right, lower middle) */
	0, 23, 80, 1,					   /* command line window (bottom rows) */
};

/* I86 registers */
typedef union
{									   /* eight general registers */
	UINT16 w[8];					   /* viewed as 16 bits registers */
	UINT8 b[16];					   /* or as 8 bit registers */
}
i86basicregs;

typedef struct
{
	i86basicregs regs;
	UINT32 pc;
	UINT32 prevpc;
	UINT32 base[4];
	UINT16 sregs[4];
	UINT16 flags;
	int (*irq_callback) (int irqline);
	int AuxVal, OverVal, SignVal, ZeroVal, CarryVal, DirVal;		/* 0 or non-0 valued flags */
	UINT8 ParityVal;
	UINT8 TF, IF;				   /* 0 or 1 valued flags */
	UINT8 MF;						   /* V30 mode flag */
	UINT8 int_vector;
	INT8 nmi_state;
	INT8 irq_state;
	int extra_cycles;       /* extra cycles for interrupts */
	INT8 test_state;		/* the TEST input */
}
i86_Regs;


#include "i86time.c"

/***************************************************************************/
/* cpu state                                                               */
/***************************************************************************/

int i86_ICount;

static i86_Regs I;
static unsigned prefix_base;		   /* base address of the latest prefix segment */
static char seg_prefix;				   /* prefix segment indicator */

static UINT8 parity_table[256];

static struct i86_timing cycles;

/* The interrupt number of a pending external interrupt pending NMI is 2.	*/
/* For INTR interrupts, the level is caught on the bus during an INTA cycle */

#define PREFIX(name) i86##name
#define PREFIX86(name) i86##name

#define I86
#include "instr86.h"
#include "ea.h"
#include "modrm.h"
#include "table86.h"

#include "instr86.c"
#undef I86

/***************************************************************************/
static void i86_state_register(void)
{
	int cpu = cpu_getactivecpu();
	const char *type = "I86";
	state_save_register_UINT16(type, cpu, "REGS",			I.regs.w, 8);
	state_save_register_UINT32(type, cpu, "PC",				&I.pc, 1);
	state_save_register_UINT32(type, cpu, "PREVPC",			&I.prevpc, 1);
	state_save_register_UINT32(type, cpu, "BASE",			I.base, 4);
	state_save_register_UINT16(type, cpu, "SREGS",			I.sregs, 4);
	state_save_register_UINT16(type, cpu, "FLAGS",			&I.flags, 1);
	state_save_register_int(   type, cpu, "AUXVAL",			&I.AuxVal);
	state_save_register_int(   type, cpu, "OVERVAL",		&I.OverVal);
	state_save_register_int(   type, cpu, "SIGNVAL",		&I.SignVal);
	state_save_register_int(   type, cpu, "ZEROVAL",		&I.ZeroVal);
	state_save_register_int(   type, cpu, "CARRYVAL",		&I.CarryVal);
	state_save_register_int(   type, cpu, "DIRVAL",			&I.DirVal);
	state_save_register_UINT8( type, cpu, "PARITYVAL",		&I.ParityVal, 1);
	state_save_register_UINT8( type, cpu, "TF",				&I.TF, 1);
	state_save_register_UINT8( type, cpu, "IF",				&I.IF, 1);
	state_save_register_UINT8( type, cpu, "MF",				&I.MF, 1);
	state_save_register_UINT8( type, cpu, "INT_VECTOR",		&I.int_vector, 1);
	state_save_register_INT8(  type, cpu, "NMI_STATE",		&I.nmi_state, 1);
	state_save_register_INT8(  type, cpu, "IRQ_STATE",		&I.irq_state, 1);
	state_save_register_int(   type, cpu, "EXTRA_CYCLES",	&I.extra_cycles);
	state_save_register_INT8(  type, cpu, "TEST_STATE",		&I.test_state, 1);
}

/* the 16-bit data bus, see i86intf.h */
int i86_bus16;
int i86_bus16_word;

unsigned i86_read_word16(unsigned ea)
{
	unsigned lo, hi;

	/* an odd address is two byte cycles on the 8086 too */
	if (ea & 1)
	{
		lo = program_read_byte_8(ea);
		hi = program_read_byte_8((ea + 1) & AMASK);
		return lo | (hi << 8);
	}
	i86_bus16_word = 1;
	lo = program_read_byte_8(ea);
	hi = program_read_byte_8(ea + 1);
	i86_bus16_word = 0;
	return lo | (hi << 8);
}

void i86_write_word16(unsigned ea, unsigned val)
{
	if (ea & 1)
	{
		program_write_byte_8(ea, val & 0xff);
		program_write_byte_8((ea + 1) & AMASK, (val >> 8) & 0xff);
		return;
	}
	i86_bus16_word = 1;
	program_write_byte_8(ea, val & 0xff);
	program_write_byte_8(ea + 1, (val >> 8) & 0xff);
	i86_bus16_word = 0;
}

static void i86_init(void)
{
	unsigned int i, j, c;
	BREGS reg_name[8] = {AL, CL, DL, BL, AH, CH, DH, BH};

	/* the 16-bit data bus is off unless the driver turns it on */
	i86_bus16 = 0;
	i86_bus16_word = 0;
	for (i = 0; i < 256; i++)
	{
		for (j = i, c = 0; j > 0; j >>= 1)
			if (j & 1)
				c++;

		parity_table[i] = !(c & 1);
	}

	for (i = 0; i < 256; i++)
	{
		Mod_RM.reg.b[i] = reg_name[(i & 0x38) >> 3];
		Mod_RM.reg.w[i] = (WREGS) ((i & 0x38) >> 3);
	}

	for (i = 0xc0; i < 0x100; i++)
	{
		Mod_RM.RM.w[i] = (WREGS) (i & 7);
		Mod_RM.RM.b[i] = (BREGS) reg_name[i & 7];
	}

	i86_state_register();
}

static void i86_reset(void *param)
{
	memset(&I, 0, sizeof (I));

	I.test_state = 1;
	I.sregs[CS] = 0xf000;
	I.base[CS] = SegBase(CS);
	I.pc = 0xffff0 & AMASK;
	ExpandFlags(I.flags);

	change_pc(I.pc);
}

static void i86_exit(void)
{
	/* nothing to do ? */
}

/* ASG 971222 -- added these interface functions */

static void i86_get_context(void *dst)
{
	if (dst)
		*(i86_Regs *) dst = I;
}

static void i86_set_context(void *src)
{
	if (src)
	{
		I = *(i86_Regs *)src;
		I.base[CS] = SegBase(CS);
		I.base[DS] = SegBase(DS);
		I.base[ES] = SegBase(ES);
		I.base[SS] = SegBase(SS);
		change_pc(I.pc);
	}
}

static void i86_set_irq_line(int irqline, int state)
{
	if (irqline == I86_TEST_LINE)
	{
		I.test_state = (state != CLEAR_LINE);
		return;
	}
	if (irqline == INPUT_LINE_NMI)
	{
		if (I.nmi_state == state)
			return;
		I.nmi_state = state;

		/* on a rising edge, signal the NMI */
		if (state != CLEAR_LINE)
			PREFIX(_interrupt)(I86_NMI_INT_VECTOR);
	}
	else
	{
		I.irq_state = state;

		/* if the IF is set, signal an interrupt */
		if (state != CLEAR_LINE && I.IF)
			PREFIX(_interrupt)(-1);
	}
}

static int i86_execute(int num_cycles)
{
	/* copy over the cycle counts if they're not correct */
	if (cycles.id != 8086)
		cycles = i86_cycles;

	/* adjust for any interrupts that came in */
	i86_ICount = num_cycles;
	i86_ICount -= I.extra_cycles;
	I.extra_cycles = 0;

	/* run until we're out */
	while (i86_ICount > 0)
	{
/*#define VERBOSE_DEBUG*/
#ifdef VERBOSE_DEBUG
		logerror("[%04x:%04x]=%02x\tF:%04x\tAX=%04x\tBX=%04x\tCX=%04x\tDX=%04x %d%d%d%d%d%d%d%d%d\n",
				I.sregs[CS], I.pc - I.base[CS], ReadByte(I.pc), I.flags, I.regs.w[AX], I.regs.w[BX], I.regs.w[CX], I.regs.w[DX], I.AuxVal ? 1 : 0, I.OverVal ? 1 : 0,
				I.SignVal ? 1 : 0, I.ZeroVal ? 1 : 0, I.CarryVal ? 1 : 0, I.ParityVal ? 1 : 0, I.TF, I.IF, I.DirVal < 0 ? 1 : 0);
#endif
		CALL_MAME_DEBUG;

		seg_prefix = FALSE;
		I.prevpc = I.pc;
		TABLE86;
	}

	/* adjust for any interrupts that came in */
	i86_ICount -= I.extra_cycles;
	I.extra_cycles = 0;

	return num_cycles - i86_ICount;
}

static offs_t i86_dasm(char *buffer, offs_t pc)
{
#ifdef MAME_DEBUG
	return DasmI86(buffer, pc);
#else
	sprintf(buffer, "$%02X", cpu_readop(pc));
	return 1;
#endif
}

#if (HAS_I88)
#endif

#if (HAS_I186 || HAS_I188)

#include "i186intf.h"

#undef PREFIX
#define PREFIX(name) i186##name
#define PREFIX186(name) i186##name

#define I186
#include "instr186.h"
#include "table186.h"

#include "instr86.c"
#include "instr186.c"
#undef I186

static int i186_execute(int num_cycles)
{
	/* copy over the cycle counts if they're not correct */
	if (cycles.id != 80186)
		cycles = i186_cycles;

	/* adjust for any interrupts that came in */
	i86_ICount = num_cycles;
	i86_ICount -= I.extra_cycles;
	I.extra_cycles = 0;

	/* run until we're out */
	while (i86_ICount > 0)
	{
#ifdef VERBOSE_DEBUG
		printf("[%04x:%04x]=%02x\tAX=%04x\tBX=%04x\tCX=%04x\tDX=%04x\n", I.sregs[CS], I.pc, ReadByte(I.pc), I.regs.w[AX],
			   I.regs.w[BX], I.regs.w[CX], I.regs.w[DX]);
#endif
		CALL_MAME_DEBUG;

		seg_prefix = FALSE;
		I.prevpc = I.pc;
		TABLE186;
	}

	/* adjust for any interrupts that came in */
	i86_ICount -= I.extra_cycles;
	I.extra_cycles = 0;

	return num_cycles - i86_ICount;
}

#if (HAS_I188)
#endif

#if (HAS_I186)
#endif

static offs_t i186_dasm(char *buffer, offs_t pc)
{
#ifdef MAME_DEBUG
	return DasmI186(buffer, pc);
#else
	sprintf(buffer, "$%02X", cpu_readop(pc));
	return 1;
#endif
}

#endif

#if (HAS_I86)
/**************************************************************************
 * Generic set_info
 **************************************************************************/

static void i86_set_info(UINT32 state, union cpuinfo *info)
{
	if (state >= CPUINFO_INT_INPUT_STATE && state <= CPUINFO_INT_INPUT_STATE_LAST)
	{
		i86_set_irq_line(state - CPUINFO_INT_INPUT_STATE, info->i);
		return;
	}
	switch (state)
	{
		/* --- the following bits of info are set as 64-bit signed integers --- */
		case CPUINFO_INT_PC:
			if (info->i - I.base[CS] >= 0x10000)
			{
				I.base[CS] = info->i & 0xffff0;
				I.sregs[CS] = I.base[CS] >> 4;
			}
			I.pc = info->i;
			break;
		case CPUINFO_INT_REGISTER + I86_IP:		I.pc = I.base[CS] + info->i;	break;
		case CPUINFO_INT_SP:
			if (info->i - I.base[SS] < 0x10000)
			{
				I.regs.w[SP] = info->i - I.base[SS];
			}
			else
			{
				I.base[SS] = info->i & 0xffff0;
				I.sregs[SS] = I.base[SS] >> 4;
				I.regs.w[SP] = info->i & 0x0000f;
			}
			break;
		case CPUINFO_INT_REGISTER + I86_SP:		I.regs.w[SP] = info->i; 		break;
		case CPUINFO_INT_REGISTER + I86_FLAGS: 	I.flags = info->i;	ExpandFlags(info->i); break;
		case CPUINFO_INT_REGISTER + I86_AX:		I.regs.w[AX] = info->i; 		break;
		case CPUINFO_INT_REGISTER + I86_CX:		I.regs.w[CX] = info->i; 		break;
		case CPUINFO_INT_REGISTER + I86_DX:		I.regs.w[DX] = info->i; 		break;
		case CPUINFO_INT_REGISTER + I86_BX:		I.regs.w[BX] = info->i; 		break;
		case CPUINFO_INT_REGISTER + I86_BP:		I.regs.w[BP] = info->i; 		break;
		case CPUINFO_INT_REGISTER + I86_SI:		I.regs.w[SI] = info->i; 		break;
		case CPUINFO_INT_REGISTER + I86_DI:		I.regs.w[DI] = info->i; 		break;
		case CPUINFO_INT_REGISTER + I86_ES:		I.sregs[ES] = info->i;	I.base[ES] = SegBase(ES);	break;
		case CPUINFO_INT_REGISTER + I86_CS:		I.sregs[CS] = info->i;	I.base[CS] = SegBase(CS);	break;
		case CPUINFO_INT_REGISTER + I86_SS:		I.sregs[SS] = info->i;	I.base[SS] = SegBase(SS);	break;
		case CPUINFO_INT_REGISTER + I86_DS:		I.sregs[DS] = info->i;	I.base[DS] = SegBase(DS);	break;
		case CPUINFO_INT_REGISTER + I86_VECTOR:	I.int_vector = info->i; 		break;
		case CPUINFO_INT_REGISTER + I86_PENDING:								break;
		case CPUINFO_INT_REGISTER + I86_NMI_STATE: i86_set_irq_line(INPUT_LINE_NMI,info->i);		break;
		case CPUINFO_INT_REGISTER + I86_IRQ_STATE: i86_set_irq_line(0, info->i);	break;

		/* --- the following bits of info are set as pointers to data or functions --- */
		case CPUINFO_PTR_IRQ_CALLBACK:					I.irq_callback = info->irqcallback;	break;
	}
}



/**************************************************************************
 * Generic get_info
 **************************************************************************/

void i86_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		/* --- the following bits of info are returned as 64-bit signed integers --- */
		case CPUINFO_INT_CONTEXT_SIZE:					info->i = sizeof (i86_Regs);	break;
		case CPUINFO_INT_INPUT_LINES:					info->i = 1;	break;
		case CPUINFO_INT_DEFAULT_IRQ_VECTOR:			info->i = 255;	break;
		case CPUINFO_INT_ENDIANNESS:					info->i = CPU_IS_LE;	break;
		case CPUINFO_INT_CLOCK_DIVIDER:					info->i = 1;	break;
		case CPUINFO_INT_MIN_INSTRUCTION_BYTES:			info->i = 1;	break;
		case CPUINFO_INT_MAX_INSTRUCTION_BYTES:			info->i = 5;	break;
		case CPUINFO_INT_MIN_CYCLES:					info->i = 1;	break;
		case CPUINFO_INT_MAX_CYCLES:					info->i = 50;	break;

		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_PROGRAM:	info->i = 8;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_PROGRAM:	info->i = 20;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_PROGRAM:	info->i = 0;	break;
		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_IO:		info->i = 8;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_IO:		info->i = 16;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_IO:		info->i = 0;	break;

		case CPUINFO_INT_PC:		info->i = I.pc; break;
		case CPUINFO_INT_REGISTER + I86_IP:		info->i = I.pc - I.base[CS]; break;
		case CPUINFO_INT_SP:		info->i = I.base[SS] + I.regs.w[SP]; break;
		case CPUINFO_INT_REGISTER + I86_SP:		info->i = I.regs.w[SP]; break;
		case CPUINFO_INT_REGISTER + I86_FLAGS: 	CompressFlags(); info->i = I.flags; break;
		case CPUINFO_INT_REGISTER + I86_AX:		info->i = I.regs.w[AX]; break;
		case CPUINFO_INT_REGISTER + I86_CX:		info->i = I.regs.w[CX]; break;
		case CPUINFO_INT_REGISTER + I86_DX:		info->i = I.regs.w[DX]; break;
		case CPUINFO_INT_REGISTER + I86_BX:		info->i = I.regs.w[BX]; break;
		case CPUINFO_INT_REGISTER + I86_BP:		info->i = I.regs.w[BP]; break;
		case CPUINFO_INT_REGISTER + I86_SI:		info->i = I.regs.w[SI]; break;
		case CPUINFO_INT_REGISTER + I86_DI:		info->i = I.regs.w[DI]; break;
		case CPUINFO_INT_REGISTER + I86_ES:		info->i = I.sregs[ES]; break;
		case CPUINFO_INT_REGISTER + I86_CS:		info->i = I.sregs[CS]; break;
		case CPUINFO_INT_REGISTER + I86_SS:		info->i = I.sregs[SS]; break;
		case CPUINFO_INT_REGISTER + I86_DS:		info->i = I.sregs[DS]; break;
		case CPUINFO_INT_REGISTER + I86_VECTOR:	info->i = I.int_vector; break;
		case CPUINFO_INT_REGISTER + I86_PENDING:	info->i = I.irq_state; break;
		case CPUINFO_INT_REGISTER + I86_NMI_STATE: info->i = I.nmi_state; break;
		case CPUINFO_INT_REGISTER + I86_IRQ_STATE: info->i = I.irq_state; break;
		case CPUINFO_INT_PREVIOUSPC:info->i = I.prevpc; break;

		/* --- the following bits of info are returned as pointers to data or functions --- */
		case CPUINFO_PTR_SET_INFO:						info->setinfo = i86_set_info;	break;
		case CPUINFO_PTR_GET_CONTEXT:					info->getcontext = i86_get_context;	break;
		case CPUINFO_PTR_SET_CONTEXT:					info->setcontext = i86_set_context;	break;
		case CPUINFO_PTR_INIT:							info->init = i86_init;	break;
		case CPUINFO_PTR_RESET:							info->reset = i86_reset;	break;
		case CPUINFO_PTR_EXIT:							info->exit = i86_exit;	break;
		case CPUINFO_PTR_EXECUTE:						info->execute = i86_execute;	break;
		case CPUINFO_PTR_BURN:							info->burn = NULL;	break;
		case CPUINFO_PTR_DISASSEMBLE:					info->disassemble = i86_dasm;	break;
		case CPUINFO_PTR_IRQ_CALLBACK:					info->irqcallback = I.irq_callback;	break;
		case CPUINFO_PTR_INSTRUCTION_COUNTER:			info->icount = &i86_ICount;	break;

		/* --- the following bits of info are returned as NULL-terminated strings --- */
	case CPUINFO_STR_REGISTER + I86_IP: 		sprintf(info->s = cpuintrf_temp_str(), "IP: %04X", I.pc - I.base[CS]); break;
	case CPUINFO_STR_REGISTER + I86_SP: 		sprintf(info->s = cpuintrf_temp_str(), "SP: %04X", I.regs.w[SP]);  break;
	case CPUINFO_STR_REGISTER + I86_FLAGS:		sprintf(info->s = cpuintrf_temp_str(), "F:%04X", I.flags);         break;
	case CPUINFO_STR_REGISTER + I86_AX: 		sprintf(info->s = cpuintrf_temp_str(), "AX:%04X", I.regs.w[AX]);   break;
	case CPUINFO_STR_REGISTER + I86_CX: 		sprintf(info->s = cpuintrf_temp_str(), "CX:%04X", I.regs.w[CX]);   break;
	case CPUINFO_STR_REGISTER + I86_DX: 		sprintf(info->s = cpuintrf_temp_str(), "DX:%04X", I.regs.w[DX]);   break;
	case CPUINFO_STR_REGISTER + I86_BX: 		sprintf(info->s = cpuintrf_temp_str(), "BX:%04X", I.regs.w[BX]);   break;
	case CPUINFO_STR_REGISTER + I86_BP: 		sprintf(info->s = cpuintrf_temp_str(), "BP:%04X", I.regs.w[BP]);   break;
	case CPUINFO_STR_REGISTER + I86_SI: 		sprintf(info->s = cpuintrf_temp_str(), "SI: %04X", I.regs.w[SI]);  break;
	case CPUINFO_STR_REGISTER + I86_DI: 		sprintf(info->s = cpuintrf_temp_str(), "DI: %04X", I.regs.w[DI]);  break;
	case CPUINFO_STR_REGISTER + I86_ES: 		sprintf(info->s = cpuintrf_temp_str(), "ES:%04X", I.sregs[ES]);    break;
	case CPUINFO_STR_REGISTER + I86_CS: 		sprintf(info->s = cpuintrf_temp_str(), "CS:%04X", I.sregs[CS]);    break;
	case CPUINFO_STR_REGISTER + I86_SS: 		sprintf(info->s = cpuintrf_temp_str(), "SS:%04X", I.sregs[SS]);    break;
	case CPUINFO_STR_REGISTER + I86_DS: 		sprintf(info->s = cpuintrf_temp_str(), "DS:%04X", I.sregs[DS]);    break;
	case CPUINFO_STR_REGISTER + I86_VECTOR: 	sprintf(info->s = cpuintrf_temp_str(), "V:%02X", I.int_vector);    break;
	case CPUINFO_STR_REGISTER + I86_PENDING:	sprintf(info->s = cpuintrf_temp_str(), "P:%X", I.irq_state);       break;
	case CPUINFO_STR_REGISTER + I86_NMI_STATE:	sprintf(info->s = cpuintrf_temp_str(), "NMI:%X", I.nmi_state);     break;
	case CPUINFO_STR_REGISTER + I86_IRQ_STATE:	sprintf(info->s = cpuintrf_temp_str(), "IRQ:%X", I.irq_state);     break;
	case CPUINFO_STR_FLAGS:
		I.flags = CompressFlags();
		sprintf(info->s = cpuintrf_temp_str(), "%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c",
				I.flags & 0x8000 ? '?' : '.',
				I.flags & 0x4000 ? '?' : '.',
				I.flags & 0x2000 ? '?' : '.',
				I.flags & 0x1000 ? '?' : '.',
				I.flags & 0x0800 ? 'O' : '.',
				I.flags & 0x0400 ? 'D' : '.',
				I.flags & 0x0200 ? 'I' : '.',
				I.flags & 0x0100 ? 'T' : '.',
				I.flags & 0x0080 ? 'S' : '.',
				I.flags & 0x0040 ? 'Z' : '.',
				I.flags & 0x0020 ? '?' : '.',
				I.flags & 0x0010 ? 'A' : '.',
				I.flags & 0x0008 ? '?' : '.',
				I.flags & 0x0004 ? 'P' : '.',
				I.flags & 0x0002 ? 'N' : '.',
				I.flags & 0x0001 ? 'C' : '.');
		break;
	case CPUINFO_STR_NAME: 		strcpy(info->s = cpuintrf_temp_str(), "I8086"); break;
	case CPUINFO_STR_CORE_FAMILY:		strcpy(info->s = cpuintrf_temp_str(), "Intel 80x86"); break;
	case CPUINFO_STR_CORE_VERSION:		strcpy(info->s = cpuintrf_temp_str(), "1.4"); break;
	case CPUINFO_STR_CORE_FILE: 		strcpy(info->s = cpuintrf_temp_str(), __FILE__); break;
	case CPUINFO_STR_CORE_CREDITS:		strcpy(info->s = cpuintrf_temp_str(), "Real mode i286 emulator v1.4 by Fabrice Frances\n(initial work I.based on David Hedley's pcemu)"); break;
	case CPUINFO_PTR_REGISTER_LAYOUT:	info->p = (void *)i86_reg_layout; break;
	case CPUINFO_PTR_WINDOW_LAYOUT:	info->p = (void *)i86_win_layout; break;
	
	}
}
#endif

#if (HAS_I88)
/**************************************************************************
 * CPU-specific get_info
 **************************************************************************/

void i88_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		case CPUINFO_PTR_INSTRUCTION_COUNTER:			info->icount = &i88_ICount;	break;
		case CPUINFO_STR_NAME:	strcpy(info->s = cpuintrf_temp_str(), "I8088");	break;

		default:
			i86_get_info(state, info);
			break;
	}
}
#endif

#if (HAS_I186)
/**************************************************************************
 * CPU-specific get_info
 **************************************************************************/

void i186_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		case CPUINFO_PTR_INSTRUCTION_COUNTER:			info->icount = &i186_ICount;	break;
		case CPUINFO_PTR_EXECUTE:	info->execute = i186_execute;	break;
		case CPUINFO_PTR_DISASSEMBLE:	info->disassemble = i186_dasm;	break;
		case CPUINFO_STR_NAME:	strcpy(info->s = cpuintrf_temp_str(), "I80186");	break;

		default:
			i86_get_info(state, info);
			break;
	}
}
#endif

#if (HAS_I188)
/**************************************************************************
 * CPU-specific get_info
 **************************************************************************/

void i188_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		case CPUINFO_PTR_INSTRUCTION_COUNTER:			info->icount = &i188_ICount;	break;
		case CPUINFO_STR_NAME:	strcpy(info->s = cpuintrf_temp_str(), "I80188");	break;

		default:
			i86_get_info(state, info);
			break;
	}
}
#endif
