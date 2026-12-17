/*###################################################################################################
**
**
**		mips3.c
**		Core implementation for the portable MIPS III/IV emulator.
**		Written by Aaron Giles
**
**
**		Still not implemented:
**			* MMU (it is logged, however)
**			* DMULT needs to be fixed properly
**
**
**#################################################################################################*/

#include "mips3jit.h"
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "driver.h"
#include "mamedbg.h"
#include "mips3.h"
#include "state.h"


#define ENABLE_OVERFLOWS	0


/*###################################################################################################
**	CONSTANTS
**#################################################################################################*/

/* COP0 registers */
#define COP0_Index			0
#define COP0_Random			1
#define COP0_EntryLo		2
#define COP0_EntryLo0		2
#define COP0_EntryLo1		3
#define COP0_Context		4
#define COP0_PageMask		5
#define COP0_Wired			6
#define COP0_BadVAddr		8
#define COP0_Count			9
#define COP0_EntryHi		10
#define COP0_Compare		11
#define COP0_Status			12
#define COP0_Cause			13
#define COP0_EPC			14
#define COP0_PRId			15
#define COP0_XContext		20

/* Status register bits */
#define SR_IE				0x00000001
#define SR_EXL				0x00000002
#define SR_ERL				0x00000004
#define SR_KSU_MASK			0x00000018
#define SR_KSU_KERNEL		0x00000000
#define SR_KSU_SUPERVISOR	0x00000008
#define SR_KSU_USER			0x00000010
#define SR_IMSW0			0x00000100
#define SR_IMSW1			0x00000200
#define SR_IMEX0			0x00000400
#define SR_IMEX1			0x00000800
#define SR_IMEX2			0x00001000
#define SR_IMEX3			0x00002000
#define SR_IMEX4			0x00004000
#define SR_IMEX5			0x00008000
#define SR_DE				0x00010000
#define SR_CE				0x00020000
#define SR_CH				0x00040000
#define SR_SR				0x00100000
#define SR_TS				0x00200000
#define SR_BEV				0x00400000
#define SR_RE				0x02000000
#define SR_COP0				0x10000000
#define SR_COP1				0x20000000
#define SR_COP2				0x40000000
#define SR_COP3				0x80000000

/* exception types */
#define EXCEPTION_INTERRUPT	0
#define EXCEPTION_TLBMOD	1
#define EXCEPTION_TLBLOAD	2
#define EXCEPTION_TLBSTORE	3
#define EXCEPTION_ADDRLOAD	4
#define EXCEPTION_ADDRSTORE	5
#define EXCEPTION_BUSINST	6
#define EXCEPTION_BUSDATA	7
#define EXCEPTION_SYSCALL	8
#define EXCEPTION_BREAK		9
#define EXCEPTION_INVALIDOP	10
#define EXCEPTION_BADCOP	11
#define EXCEPTION_OVERFLOW	12
#define EXCEPTION_TRAP		13



/*###################################################################################################
**	HELPER MACROS
**#################################################################################################*/

#define RSREG		((op >> 21) & 31)
#define RTREG		((op >> 16) & 31)
#define RDREG		((op >> 11) & 31)
#define SHIFT		((op >> 6) & 31)

#define RSVAL32		((UINT32)mips3.r[RSREG])
#define RTVAL32		((UINT32)mips3.r[RTREG])
#define RDVAL32		((UINT32)mips3.r[RDREG])

#define RSVAL64		(mips3.r[RSREG])
#define RTVAL64		(mips3.r[RTREG])
#define RDVAL64		(mips3.r[RDREG])

#define FRREG		((op >> 21) & 31)
#define FTREG		((op >> 16) & 31)
#define FSREG		((op >> 11) & 31)
#define FDREG		((op >> 6) & 31)

#define FRVALS		(((float *)&mips3.cpr[1][FRREG])[BYTE_XOR_LE(0)])
#define FTVALS		(((float *)&mips3.cpr[1][FTREG])[BYTE_XOR_LE(0)])
#define FSVALS		(((float *)&mips3.cpr[1][FSREG])[BYTE_XOR_LE(0)])
#define FDVALS		(((float *)&mips3.cpr[1][FDREG])[BYTE_XOR_LE(0)])

#define FRVALD		(*(double *)&mips3.cpr[1][FRREG])
#define FTVALD		(*(double *)&mips3.cpr[1][FTREG])
#define FSVALD		(*(double *)&mips3.cpr[1][FSREG])
#define FDVALD		(*(double *)&mips3.cpr[1][FDREG])

#define IS_SINGLE(o) (((o) & (1 << 21)) == 0)
#define IS_DOUBLE(o) (((o) & (1 << 21)) != 0)
#define IS_FLOAT(o) (((o) & (1 << 23)) == 0)
#define IS_INTEGRAL(o) (((o) & (1 << 23)) != 0)

#define SIMMVAL		((INT16)op)
#define UIMMVAL		((UINT16)op)
#define LIMMVAL		(op & 0x03ffffff)

#define ADDPC(x)	mips3.nextpc = mips3.pc + ((x) << 2)
#define ADDPCL(x,l)	{ mips3.nextpc = mips3.pc + ((x) << 2); mips3.r[l] = mips3.pc + 4; }
#define ABSPC(x)	mips3.nextpc = (mips3.pc & 0xf0000000) | ((x) << 2)
#define ABSPCL(x,l)	{ mips3.nextpc = (mips3.pc & 0xf0000000) | ((x) << 2); mips3.r[l] = mips3.pc + 4; }
#define SETPC(x)	mips3.nextpc = (x)
#define SETPCL(x,l)	{ mips3.nextpc = (x); mips3.r[l] = mips3.pc + 4; }

#define RBYTE(x)	(*mips3.memory.readbyte)(x)
#define RWORD(x)	(*mips3.memory.readword)(x)
#define RLONG(x)	(*mips3.memory.readlong)(x)
#define RDOUBLE(x)	(*mips3.memory.readdouble)(x)

#define WBYTE(x,v)	(*mips3.memory.writebyte)(x,v)
#define WWORD(x,v)	(*mips3.memory.writeword)(x,v)
#define WLONG(x,v)	(*mips3.memory.writelong)(x,v)
#define WDOUBLE(x,v) (*mips3.memory.writedouble)(x,v)

#define HIVAL		(UINT32)mips3.hi
#define LOVAL		(UINT32)mips3.lo
#define HIVAL64		mips3.hi
#define LOVAL64		mips3.lo
#define SR			mips3.cpr[0][COP0_Status]
#define CAUSE		mips3.cpr[0][COP0_Cause]

#define GET_FCC(n)	((mips3.ccr[1][31] >> fcc_shift[n]) & 1)
#define SET_FCC(n,v) (mips3.ccr[1][31] = (mips3.ccr[1][31] & ~(1 << fcc_shift[n])) | ((v) << fcc_shift[n]))


/*###################################################################################################
**	STRUCTURES & TYPEDEFS
**#################################################################################################*/

/* memory access function table */
typedef struct
{
	data8_t		(*readbyte)(offs_t);
	data16_t	(*readword)(offs_t);
	data32_t	(*readlong)(offs_t);
	UINT64		(*readdouble)(offs_t);
	void		(*writebyte)(offs_t, data8_t);
	void		(*writeword)(offs_t, data16_t);
	void		(*writelong)(offs_t, data32_t);
	void		(*writedouble)(offs_t, UINT64);
} memory_handlers;


/* MIPS3 Registers */
typedef struct
{
	/* core registers */
	UINT32		pc;
	UINT64		hi;
	UINT64		lo;
	UINT64		r[32];

	/* COP registers */
	UINT64		cpr[4][32];
	UINT64		ccr[4][32];
	UINT8		cf[4];

	/* internal stuff */
	UINT32		ppc;
	UINT32		nextpc;
	int			op;
	int			interrupt_cycles;
	int 		(*irq_callback)(int irqline);
	UINT64		count_zero_time;
	void *		compare_int_timer;
	UINT8		is_mips4;

	/* endian-dependent load/store */
	void		(*lwl)(UINT32 op);
	void		(*lwr)(UINT32 op);
	void		(*swl)(UINT32 op);
	void		(*swr)(UINT32 op);
	void		(*ldl)(UINT32 op);
	void		(*ldr)(UINT32 op);
	void		(*sdl)(UINT32 op);
	void		(*sdr)(UINT32 op);

	/* memory accesses */
	UINT8		bigendian;
	memory_handlers memory;

	/* cache memory */
	data32_t *	icache;
	data32_t *	dcache;
	size_t		icache_size;
	size_t		dcache_size;
} mips3_regs;



/*###################################################################################################
**	PROTOTYPES
**#################################################################################################*/

static void lwl_be(UINT32 op);
static void lwr_be(UINT32 op);
static void swl_be(UINT32 op);
static void swr_be(UINT32 op);

static void lwl_le(UINT32 op);
static void lwr_le(UINT32 op);
static void swl_le(UINT32 op);
static void swr_le(UINT32 op);

static void ldl_be(UINT32 op);
static void ldr_be(UINT32 op);
static void sdl_be(UINT32 op);
static void sdr_be(UINT32 op);

static void ldl_le(UINT32 op);
static void ldr_le(UINT32 op);
static void sdl_le(UINT32 op);
static void sdr_le(UINT32 op);

static UINT64 readmem32bedw_double(offs_t offset);
static UINT64 readmem32ledw_double(offs_t offset);

static void writemem32bedw_double(offs_t offset, UINT64 data);
static void writemem32ledw_double(offs_t offset, UINT64 data);

static UINT8 fcc_shift[8] = { 23, 25, 26, 27, 28, 29, 30, 31 };



/*###################################################################################################
**	PUBLIC GLOBAL VARIABLES
**#################################################################################################*/

int	mips3_icount=50000;



/*###################################################################################################
**	PRIVATE GLOBAL VARIABLES
**#################################################################################################*/

static mips3_regs mips3;


static const memory_handlers be_memory =
{
	program_read_byte_32be,  program_read_word_32be,  program_read_dword_32be,	readmem32bedw_double,
	program_write_byte_32be, program_write_word_32be, program_write_dword_32be,	writemem32bedw_double
};

static const memory_handlers le_memory =
{
	program_read_byte_32le,  program_read_word_32le,  program_read_dword_32le,	readmem32ledw_double,
	program_write_byte_32le, program_write_word_32le, program_write_dword_32le,	writemem32ledw_double
};



/*###################################################################################################
**	OPTIONAL SPEEDUPS
**
**	Off unless a driver enables them (currently only Killer Instinct):
**	- fast RAM: plain RAM regions read and written through a direct pointer
**	  instead of the memory system, including instruction fetch;
**	- idle loop: a loop that polls the COP0 Cause register for an interrupt
**	  gives up the rest of its timeslice instead of spinning.
**	They live outside the CPU context and are cleared by mips3_init().
**#################################################################################################*/

#define MIPS3_MAX_FASTRAM	8

struct mips3_fastram
{
	offs_t		start;
	offs_t		end;
	UINT8 *		base;
	UINT8		readonly;
	int			wait;			/* cycles each data read costs (wait states), 0 = none */
};

static struct mips3_fastram fastram[MIPS3_MAX_FASTRAM];
static int fastram_count;
static offs_t fastram_byte_xor, fastram_word_xor;
static memory_handlers fastram_slow;		/* handlers for everything else */
static int fastram_has_wait;				/* a region with read wait states exists */

/* exact skip of the loops that poll Cause for an interrupt (see cause_poll_skip) */
#define MIPS3_MAX_POLLREAD	4
static int cause_poll_enabled;
static struct { offs_t start, end; } pollread[MIPS3_MAX_POLLREAD];
static int pollread_count;


void mips3_add_fastram(offs_t start, offs_t end, int readonly, void *base)
{
	mips3_add_fastram_wait(start, end, readonly, base, 0);
}

/* the same, with wait states: each data read (not instruction fetch) costs */
/* wait cycles, as a slow ROM does (instruction fetch and translation stay direct) */
void mips3_add_fastram_wait(offs_t start, offs_t end, int readonly, void *base, int wait)
{
	if (fastram_count < MIPS3_MAX_FASTRAM)
	{
		fastram[fastram_count].start = start;
		fastram[fastram_count].end = end;
		fastram[fastram_count].base = (UINT8 *)base;
		fastram[fastram_count].readonly = readonly;
		fastram[fastram_count].wait = wait;
		if (wait)
			fastram_has_wait = 1;
		fastram_count++;
	}
}


void mips3_set_cause_poll_skip(int enable)
{
	cause_poll_enabled = enable;
}


void mips3_add_poll_read(offs_t start, offs_t end)
{
	if (pollread_count < MIPS3_MAX_POLLREAD)
	{
		pollread[pollread_count].start = start;
		pollread[pollread_count].end = end;
		pollread_count++;
	}
}


static struct mips3_fastram *fastram_last = &fastram[0];

/* recompiler hook (mips3jit.c): a write may hit translated code */
INLINE void jit_check_write(const void *host);

INLINE struct mips3_fastram *find_fastram(offs_t address)
{
	struct mips3_fastram *r = fastram_last;
	int i;

	/* most accesses hit the same region as the previous one */
	if (address - r->start <= r->end - r->start)
		return r;
	for (i = 0; i < fastram_count; i++)
		if (address - fastram[i].start <= fastram[i].end - fastram[i].start)
			return fastram_last = &fastram[i];
	return NULL;
}

static data8_t fastram_readbyte(offs_t address)
{
	struct mips3_fastram *r = find_fastram(address);
	if (r) { mips3_icount -= r->wait; return r->base[(address - r->start) ^ fastram_byte_xor]; }
	return (*fastram_slow.readbyte)(address);
}

static data16_t fastram_readword(offs_t address)
{
	struct mips3_fastram *r = find_fastram(address);
	if (r) { mips3_icount -= r->wait; return *(data16_t *)&r->base[(address - r->start) ^ fastram_word_xor]; }
	return (*fastram_slow.readword)(address);
}

static data32_t fastram_readlong(offs_t address)
{
	struct mips3_fastram *r = find_fastram(address);
	if (r) { mips3_icount -= r->wait; return *(data32_t *)&r->base[address - r->start]; }
	return (*fastram_slow.readlong)(address);
}

static UINT64 fastram_readdouble(offs_t address)
{
	struct mips3_fastram *r = find_fastram(address);
	if (r && address + 7 <= r->end)
	{
		UINT64 first;
		UINT64 second;
		mips3_icount -= r->wait;
		first = *(data32_t *)&r->base[address - r->start];
		second = *(data32_t *)&r->base[address + 4 - r->start];
		return mips3.bigendian ? ((first << 32) | second) : (first | (second << 32));
	}
	return (*fastram_slow.readdouble)(address);
}

static void fastram_writebyte(offs_t address, data8_t data)
{
	struct mips3_fastram *r = find_fastram(address);
	if (r && !r->readonly) { jit_check_write(&r->base[address - r->start]); r->base[(address - r->start) ^ fastram_byte_xor] = data; return; }
	(*fastram_slow.writebyte)(address, data);
}

static void fastram_writeword(offs_t address, data16_t data)
{
	struct mips3_fastram *r = find_fastram(address);
	if (r && !r->readonly) { jit_check_write(&r->base[address - r->start]); *(data16_t *)&r->base[(address - r->start) ^ fastram_word_xor] = data; return; }
	(*fastram_slow.writeword)(address, data);
}

static void fastram_writelong(offs_t address, data32_t data)
{
	struct mips3_fastram *r = find_fastram(address);
	if (r && !r->readonly) { jit_check_write(&r->base[address - r->start]); *(data32_t *)&r->base[address - r->start] = data; return; }
	(*fastram_slow.writelong)(address, data);
}

static void fastram_writedouble(offs_t address, UINT64 data)
{
	struct mips3_fastram *r = find_fastram(address);
	if (r && !r->readonly && address + 7 <= r->end)
	{
		jit_check_write(&r->base[address - r->start]);
		jit_check_write(&r->base[address + 4 - r->start]);
		*(data32_t *)&r->base[address - r->start] = mips3.bigendian ? (data32_t)(data >> 32) : (data32_t)data;
		*(data32_t *)&r->base[address + 4 - r->start] = mips3.bigendian ? (data32_t)data : (data32_t)(data >> 32);
		return;
	}
	(*fastram_slow.writedouble)(address, data);
}

static const memory_handlers fastram_memory =
{
	fastram_readbyte,  fastram_readword,  fastram_readlong,  fastram_readdouble,
	fastram_writebyte, fastram_writeword, fastram_writelong, fastram_writedouble
};

/* switch the memory handlers when fast RAM is in use */
static void fastram_attach(void)
{
	if (!fastram_count || mips3.memory.readlong == fastram_readlong)
		return;
	fastram_slow = mips3.bigendian ? be_memory : le_memory;
	fastram_byte_xor = mips3.bigendian ? BYTE4_XOR_BE(0) : BYTE4_XOR_LE(0);
	fastram_word_xor = mips3.bigendian ? WORD_XOR_BE(0) : WORD_XOR_LE(0);
	mips3.memory = fastram_memory;
}


#include "mips3jit.c"



/*###################################################################################################
**	MEMORY ACCESSORS
**#################################################################################################*/

#define ROPCODE(pc)		cpu_readop32(pc)



/*###################################################################################################
**	EXECEPTION HANDLING
**#################################################################################################*/

INLINE void generate_exception(int exception, int backup)
{
/*
	useful for catching exceptions:

	if (exception != 0)
	{
		fprintf(stderr, "Exception: PC=%08X, PPC=%08X\n", mips3.pc, mips3.ppc);
		#ifdef MAME_DEBUG
		{
		extern int debug_key_pressed;
		debug_key_pressed = 1;
		}
		#endif
	}
*/

	/* back up if necessary */
	if (backup)
		mips3.pc = mips3.ppc;

	/* set the exception PC */
	mips3.cpr[0][COP0_EPC] = mips3.pc;

	/* put the cause in the low 8 bits and clear the branch delay flag */
	CAUSE = (CAUSE & ~0x800000ff) | (exception << 2);

	/* if we were in a branch delay slot, adjust */
	if (mips3.nextpc != ~0)
	{
		mips3.nextpc = ~0;
		mips3.cpr[0][COP0_EPC] -= 4;
		CAUSE |= 0x80000000;
	}

	/* set the exception level */
	SR |= SR_EXL;

	/* based on the BEV bit, we either go to ROM or RAM */
	mips3.pc = (SR & SR_BEV) ? 0xbfc00200 : 0x80000000;

	/* most exceptions go to offset 0x180, except for TLB stuff */
	if (exception >= EXCEPTION_TLBMOD && exception <= EXCEPTION_TLBSTORE)
		mips3.pc += 0x80;
	else
		mips3.pc += 0x180;

/*
	useful for tracking interrupts

	if ((CAUSE & 0x7f) == 0)
		log_cb(RETRO_LOG_DEBUG, LOGPRE "Took interrupt -- Cause = %08X, PC =  %08X\n", (UINT32)CAUSE, mips3.pc);
*/

	/* swap to the new space */
	if (mips3.bigendian)
		change_pc(mips3.pc);
	else
		change_pc(mips3.pc);
}


INLINE void invalid_instruction(UINT32 op)
{
	generate_exception(EXCEPTION_INVALIDOP, 1);
}



/*###################################################################################################
**	IRQ HANDLING
**#################################################################################################*/

static void check_irqs(void)
{
	if ((CAUSE & SR & 0xfc00) && (SR & SR_IE) && !(SR & SR_EXL) && !(SR & SR_ERL))
		generate_exception(EXCEPTION_INTERRUPT, 0);
}


static void mips3_set_irq_line(int irqline, int state)
{
	if (state != CLEAR_LINE)
		CAUSE |= 0x400 << irqline;
	else
		CAUSE &= ~(0x400 << irqline);
}


/*###################################################################################################
**	CONTEXT SWITCHING
**#################################################################################################*/

static void mips3_get_context(void *dst)
{
	/* copy the context */
	if (dst)
		*(mips3_regs *)dst = mips3;
}


static void mips3_set_context(void *src)
{
	/* copy the context */
	if (src)
		mips3 = *(mips3_regs *)src;

	if (mips3.bigendian)
		change_pc(mips3.pc);
	else
		change_pc(mips3.pc);
}



/*###################################################################################################
**	INITIALIZATION AND SHUTDOWN
**#################################################################################################*/

static void compare_int_callback(int cpu)
{
	cpunum_set_input_line(cpu, 5, ASSERT_LINE);
}


/* the Compare interrupt timer is not saved by the core: whether it is set
   is. After a load it is set again from Count and Compare, in cycles of
   this CPU, as a write to Compare sets it (both functions run in the
   context of this CPU) */
static UINT8 compare_timer_set;

static void mips3_presave(void)
{
	compare_timer_set = (timer_timeleft(mips3.compare_int_timer) < TIME_NEVER / 2);
}

static void mips3_postload(void)
{
	int cpunum = cpu_getactivecpu();

	timer_adjust(mips3.compare_int_timer, TIME_NEVER, cpunum, 0);
	if (compare_timer_set)
	{
		UINT32 count = (cpunum_gettotalcycles64(cpunum) - mips3.count_zero_time) / 2;
		UINT32 cyclesleft = (UINT32)mips3.cpr[0][COP0_Compare] - count;
		timer_adjust(mips3.compare_int_timer, TIME_IN_CYCLES(((UINT64)cyclesleft * 2), cpunum), cpunum, 0);
	}

	if (mips3.bigendian)
		change_pc(mips3.pc);
	else
		change_pc(mips3.pc);
}

static void mips3_init(void)
{
	int cpunum = cpu_getactivecpu();

	/* optional speedups are off until a driver asks for them */
	fastram_count = 0;
	fastram_has_wait = 0;
	fastram_last = &fastram[0];
	mips3_set_jit(0);
	cause_poll_enabled = 0;
	pollread_count = 0;

	mips3.compare_int_timer = timer_alloc(compare_int_callback);

	/* save states: the registers of the active context, swapped in per CPU
	   when the state is saved; the 64-bit registers as pairs of 32 bits */
	state_save_register_UINT32("mips3", cpunum, "pc",               &mips3.pc, 1);
	state_save_register_UINT32("mips3", cpunum, "hi",               (UINT32 *)&mips3.hi, 2);
	state_save_register_UINT32("mips3", cpunum, "lo",               (UINT32 *)&mips3.lo, 2);
	state_save_register_UINT32("mips3", cpunum, "r",                (UINT32 *)mips3.r, 32 * 2);
	state_save_register_UINT32("mips3", cpunum, "cpr",              (UINT32 *)mips3.cpr, 4 * 32 * 2);
	state_save_register_UINT32("mips3", cpunum, "ccr",              (UINT32 *)mips3.ccr, 4 * 32 * 2);
	state_save_register_UINT8 ("mips3", cpunum, "cf",               mips3.cf, 4);
	state_save_register_UINT32("mips3", cpunum, "ppc",              &mips3.ppc, 1);
	state_save_register_UINT32("mips3", cpunum, "nextpc",           &mips3.nextpc, 1);
	state_save_register_int   ("mips3", cpunum, "op",               &mips3.op);
	state_save_register_int   ("mips3", cpunum, "interrupt_cycles", &mips3.interrupt_cycles);
	state_save_register_UINT32("mips3", cpunum, "count_zero_time",  (UINT32 *)&mips3.count_zero_time, 2);
	state_save_register_UINT8 ("mips3", cpunum, "compare_timer_set", &compare_timer_set, 1);
	state_save_register_func_presave(mips3_presave);
	state_save_register_func_postload(mips3_postload);
}


static void mips3_reset(void *param, int bigendian)
{
	struct mips3_config *config = param;

	/* allocate memory */
	mips3.icache = malloc(config->icache);
	mips3.dcache = malloc(config->dcache);
	if (!mips3.icache || !mips3.dcache)
	{
		fprintf(stderr, "error: couldn't allocate cache for mips3!\n");
		exit(1);
	}

	/* set up the endianness */
	mips3.bigendian = bigendian;
	if (mips3.bigendian)
	{
		mips3.memory = be_memory;
		mips3.lwl = lwl_be;
		mips3.lwr = lwr_be;
		mips3.swl = swl_be;
		mips3.swr = swr_be;
		mips3.ldl = ldl_be;
		mips3.ldr = ldr_be;
		mips3.sdl = sdl_be;
		mips3.sdr = sdr_be;
	}
	else
	{
		mips3.memory = le_memory;
		mips3.lwl = lwl_le;
		mips3.lwr = lwr_le;
		mips3.swl = swl_le;
		mips3.swr = swr_le;
		mips3.ldl = ldl_le;
		mips3.ldr = ldr_le;
		mips3.sdl = sdl_le;
		mips3.sdr = sdr_le;
	}

	/* initialize the rest of the config */
	mips3.icache_size = config->icache;
	mips3.dcache_size = config->dcache;

	/* initialize the state */
	mips3.pc = 0xbfc00000;
	mips3.nextpc = ~0;
	mips3.cpr[0][COP0_Status] = SR_BEV | SR_ERL;
	mips3.cpr[0][COP0_Compare] = 0xffffffff;
	mips3.cpr[0][COP0_Count] = 0;
	mips3.count_zero_time = activecpu_gettotalcycles64();

	/* adjust for the initial PC */
	if (mips3.bigendian)
		change_pc(mips3.pc);
	else
		change_pc(mips3.pc);
}

static void r4600be_reset(void *param)
{
	mips3_reset(param, 1);
	mips3.cpr[0][COP0_PRId] = 0x2000;
	mips3.is_mips4 = 0;
}

static void r4600le_reset(void *param)
{
	mips3_reset(param, 0);
	mips3.cpr[0][COP0_PRId] = 0x2000;
	mips3.is_mips4 = 0;
}

static void r5000be_reset(void *param)
{
	mips3_reset(param, 1);
	mips3.cpr[0][COP0_PRId] = 0x2300;
	mips3.is_mips4 = 1;
}

static void r5000le_reset(void *param)
{
	mips3_reset(param, 0);
	mips3.cpr[0][COP0_PRId] = 0x2300;
	mips3.is_mips4 = 1;
}


static void mips3_exit(void)
{
	mips3_set_jit(0);

	/* free cache memory */
	if (mips3.icache)
		free(mips3.icache);
	mips3.icache = NULL;

	if (mips3.dcache)
		free(mips3.dcache);
	mips3.dcache = NULL;
}


/* kludge for DRC support */
void mips3drc_set_options(UINT8 cpunum, UINT32 opts)
{
}



/*###################################################################################################
**	COP0 (SYSTEM) EXECUTION HANDLING
**#################################################################################################*/

static void update_cycle_counting(void)
{
	/* modify the timer to go off */
	if ((SR & 0x8000) && mips3.cpr[0][COP0_Compare] != 0xffffffff)
	{
		UINT32 count = (activecpu_gettotalcycles64() - mips3.count_zero_time) / 2;
		UINT32 compare = mips3.cpr[0][COP0_Compare];
		UINT32 cyclesleft = compare - count;
		double newtime = TIME_IN_CYCLES(((UINT64)cyclesleft * 2), cpu_getactivecpu());
		
		/* due to accuracy issues, don't bother setting timers unless they're for less than 100msec */
		if (newtime < TIME_IN_MSEC(100))
			timer_adjust(mips3.compare_int_timer, newtime, cpu_getactivecpu(), 0);
	}
	else
		timer_adjust(mips3.compare_int_timer, TIME_NEVER, cpu_getactivecpu(), 0);
}

INLINE UINT64 get_cop0_reg(int idx)
{
	if (idx == COP0_Count)
	{
		/* it doesn't really take 25 cycles to read this register, but it helps speed */
		/* up loops that hammer on it */
		if (mips3_icount >= 25)
			mips3_icount -= 25;
		else
			mips3_icount = 0;
		return (UINT32)((activecpu_gettotalcycles64() - mips3.count_zero_time) / 2);
	}
	else if (idx == COP0_Cause)
	{
		/* it doesn't really take 25 cycles to read this register, but it helps speed */
		/* up loops that hammer on it */
		if (mips3_icount >= 25)
			mips3_icount -= 25;
		else
			mips3_icount = 0;
	}
	return mips3.cpr[0][idx];
}

INLINE void set_cop0_reg(int idx, UINT64 val)
{
	switch (idx)
	{
		case COP0_Cause:
			CAUSE = (CAUSE & 0xfc00) | (val & ~0xfc00);
			if (CAUSE & 0x300)
			{
				/* if we're in a delay slot, propogate the target PC before generating the exception */
				if (mips3.nextpc != ~0)
				{
					mips3.pc = mips3.nextpc;
					mips3.nextpc = ~0;
				}
				generate_exception(EXCEPTION_INTERRUPT, 0);
			}
			break;

		case COP0_Status:
		{
			/* update interrupts and cycle counting */
			UINT32 diff = mips3.cpr[0][idx] ^ val;
			mips3.cpr[0][idx] = val;
			if (diff & 0x8000)
				update_cycle_counting();
			/* the recompiler translates FPU instructions only while COP1 is usable */
			if (diff & SR_COP1)
				jit_flush();
			check_irqs();
			break;
		}

		case COP0_Count:
			mips3.count_zero_time = activecpu_gettotalcycles64() - ((UINT64)val * 2);
			update_cycle_counting();
			break;

		case COP0_Compare:
			CAUSE &= ~0x8000;
			mips3.cpr[0][idx] = val;
			update_cycle_counting();
			break;

		case COP0_PRId:
			break;

		default:
			mips3.cpr[0][idx] = val;
			break;
	}
}

INLINE UINT64 get_cop0_creg(int idx)
{
	return mips3.ccr[0][idx];
}

INLINE void set_cop0_creg(int idx, UINT64 val)
{
	mips3.ccr[0][idx] = val;
}

INLINE void logonetlbentry(int which)
{
	UINT64 hi = mips3.cpr[0][COP0_EntryHi];
	UINT64 lo = mips3.cpr[0][COP0_EntryLo0 + which];
	UINT32 vpn = (((hi >> 13) & 0x07ffffff) << 1) + which;
	UINT32 asid = hi & 0xff;
	UINT32 r = (hi >> 62) & 3;
	UINT32 pfn = (lo >> 6) & 0x00ffffff;
	UINT32 c = (lo >> 3) & 7;
	UINT32 pagesize = ((mips3.cpr[0][COP0_PageMask] >> 1) | 0xfff) + 1;
	UINT64 vaddr = (UINT64)vpn * (UINT64)pagesize;
	UINT64 paddr = (UINT64)pfn * (UINT64)pagesize;

	logerror("pagesize = %08X  vaddr = %08X%08X  paddr = %08X%08X  asid = %02X  r = %X  c = %X  dvg=%c%c%c\n",
			pagesize, (UINT32)(vaddr >> 32), (UINT32)vaddr, (UINT32)(paddr >> 32), (UINT32)paddr,
			asid, r, c, (lo & 4) ? 'd' : '.', (lo & 2) ? 'v' : '.', (lo & 1) ? 'g' : '.');
}

static void logtlbentry(void)
{
	logonetlbentry(0);
	logonetlbentry(1);
}

/*
	Exact skip of the loops that wait for an interrupt by polling Cause.

	Within a timeslice nothing changes Cause: interrupt lines and the
	Count/Compare timer only change between timeslices. So every pass of
	such a loop leaves the same state, except for counters, and the whole
	passes that still fit in the timeslice can be skipped: registers and
	cycles end up exactly as if they had run.  The last passes always run
	normally.  Called by the MFC0 of Cause (mips3.ppc), after its read.

	The loop, from the branch target L to the backward branch and its
	delay slot, may only hold:
		mfc0  rt, Cause              (this instruction, once)
		andi  rt, rt, mask           (Cause & mask is 0 now)
		nop
		lw/lh/lb $zero, off(rb)      (rb + off in a range declared free of
		                              side effects, mips3_add_poll_read)
		beq   rc, $zero, outside     (a timeout counter)
		beq   rt, $zero, L           (the loop branch, last)
		delay slot: nop, or addi/addiu rc, rc, imm (a counter)
	A timeout counter must count down by 1 and stays at 1 or more.
*/
static void cause_poll_skip(UINT32 mfc0_op)
{
	UINT32 pc = mips3.ppc, a, op, branch_pc = 0, rt = (mfc0_op >> 16) & 31, mask = 0;
	int count, i, n, cost, rc = -1, timeout = 0;
	INT32 imm = 0;
	UINT32 body[16];

	if (rt == 0 || mips3.nextpc != ~0)
		return;

	/* find the backward branch beq rt, $zero, L with L <= pc */
	for (a = pc + 4; a < pc + 4 * 12; a += 4)
	{
		op = ROPCODE(a);
		if ((op >> 26) == 0x04 && ((op >> 21) & 31) == rt && ((op >> 16) & 31) == 0)
		{
			UINT32 target = a + 4 + ((INT32)(INT16)op << 2);
			if (target <= pc && pc - target < 4 * 8)
			{
				branch_pc = a;
				break;
			}
		}
	}
	if (!branch_pc)
		return;
	{
		UINT32 target = branch_pc + 4 + ((INT32)(INT16)ROPCODE(branch_pc) << 2);
		count = (branch_pc + 8 - target) / 4;
		if (count > 16)
			return;
		for (i = 0; i < count; i++)
			body[i] = ROPCODE(target + i * 4);
		a = target;
	}

	/* check every instruction of the loop */
	for (i = 0; i < count; i++)
	{
		UINT32 ia = a + i * 4;
		op = body[i];
		if (ia == pc)
			continue;
		if (ia == branch_pc)
			continue;
		if (op == 0)
			continue;
		if (ia == branch_pc + 4)
		{
			/* delay slot: a counter */
			if (((op >> 26) == 0x08 || (op >> 26) == 0x09) && ((op >> 21) & 31) == ((op >> 16) & 31) &&
				((op >> 16) & 31) != 0 && ((op >> 16) & 31) != rt)
			{
				rc = (op >> 16) & 31;
				imm = (INT16)op;
				continue;
			}
			return;
		}
		if ((op >> 26) == 0x0c && ((op >> 21) & 31) == rt && ((op >> 16) & 31) == rt)
		{
			/* the mask, between the mfc0 and the branch */
			if (ia < pc || ia > branch_pc)
				return;
			mask |= op & 0xffff;
			continue;
		}
		if (((op >> 26) == 0x23 || (op >> 26) == 0x21 || (op >> 26) == 0x20) && ((op >> 16) & 31) == 0)
		{
			UINT32 address = (UINT32)mips3.r[(op >> 21) & 31] + (INT16)op;
			int p, ok = 0;
			for (p = 0; p < pollread_count; p++)
				if (address >= pollread[p].start && address <= pollread[p].end)
					ok = 1;
			if (ok)
				continue;
			return;
		}
		if ((op >> 26) == 0x04 && ((op >> 16) & 31) == 0 && ((op >> 21) & 31) != rt)
		{
			/* a timeout: beq rc, $zero, out of the loop */
			UINT32 target = ia + 4 + ((INT32)(INT16)op << 2);
			if (target >= a && target <= branch_pc + 4)
				return;
			if (timeout)
				return;
			timeout = (op >> 21) & 31;
			continue;
		}
		return;
	}
	if (!mask || (CAUSE & mask))
		return;
	if (timeout && (timeout != rc || imm != -1))
		return;

	/* whole passes that fit, leaving at least two to run normally */
	cost = count + 25;
	n = mips3_icount / cost - 2;
	if (n <= 0)
		return;
	if (rc >= 0)
	{
		INT64 value = (INT32)(UINT32)mips3.r[rc];
		if (timeout)
		{
			if (value <= 1)
				return;
			if (n > value - 1)
				n = (int)(value - 1);
		}
		else if ((body[(branch_pc + 4 - a) / 4] >> 26) == 0x08)
		{
			/* ADDI traps on overflow: stop before it */
			INT64 limit = imm > 0 ? ((INT64)0x7fffffff - value) / imm : (value + (INT64)0x80000000) / -imm;
			if (imm == 0)
				limit = n;
			if (n > limit)
				n = (int)limit;
		}
		if (n <= 0)
			return;
		mips3.r[rc] = (INT64)(INT32)((UINT32)value + (UINT32)(imm * n));
	}
	mips3_icount -= n * cost;
}

INLINE void handle_cop0(UINT32 op)
{
	if ((SR & SR_KSU_MASK) != SR_KSU_KERNEL && !(SR & SR_COP0))
		generate_exception(EXCEPTION_BADCOP, 1);

	switch (RSREG)
	{
		case 0x00:	/* MFCz */		if (RTREG) RTVAL64 = (INT32)get_cop0_reg(RDREG);
									/* optional: whole passes of a loop waiting for an interrupt in Cause */
									if (cause_poll_enabled && RDREG == COP0_Cause)
										cause_poll_skip(op);
									break;
		case 0x01:	/* DMFCz */		if (RTREG) RTVAL64 = get_cop0_reg(RDREG);				break;
		case 0x02:	/* CFCz */		if (RTREG) RTVAL64 = (INT32)get_cop0_creg(RDREG);		break;
		case 0x04:	/* MTCz */		set_cop0_reg(RDREG, RTVAL32);							break;
		case 0x05:	/* DMTCz */		set_cop0_reg(RDREG, RTVAL64);							break;
		case 0x06:	/* CTCz */		set_cop0_creg(RDREG, RTVAL32);							break;
		case 0x08:	/* BC */
			switch (RTREG)
			{
				case 0x00:	/* BCzF */	if (!mips3.cf[0]) ADDPC(SIMMVAL);					break;
				case 0x01:	/* BCzF */	if (mips3.cf[0]) ADDPC(SIMMVAL);					break;
				case 0x02:	/* BCzFL */	invalid_instruction(op);							break;
				case 0x03:	/* BCzTL */	invalid_instruction(op);							break;
				default:	invalid_instruction(op);										break;
			}
			break;
		case 0x10:
		case 0x11:
		case 0x12:
		case 0x13:
		case 0x14:
		case 0x15:
		case 0x16:
		case 0x17:
		case 0x18:
		case 0x19:
		case 0x1a:
		case 0x1b:
		case 0x1c:
		case 0x1d:
		case 0x1e:
		case 0x1f:	/* COP */
			switch (op & 0x01ffffff)
			{
				case 0x01:	/* TLBR */														break;
				case 0x02:	/* TLBWI */	logtlbentry();										break;
				case 0x06:	/* TLBWR */	logtlbentry();										break;
				case 0x08:	/* TLBP */														break;
				case 0x10:	/* RFE */	invalid_instruction(op);							break;
				case 0x18:	/* ERET */	log_cb(RETRO_LOG_DEBUG, LOGPRE "ERET\n"); mips3.pc = mips3.cpr[0][COP0_EPC]; SR &= ~SR_EXL; check_irqs();	break;
				default:	invalid_instruction(op);										break;
			}
			break;
		default:	invalid_instruction(op);												break;
	}
}



/*###################################################################################################
**	COP1 (FPU) EXECUTION HANDLING
**#################################################################################################*/

INLINE UINT64 get_cop1_reg(int idx)
{
	return mips3.cpr[1][idx];
}

INLINE void set_cop1_reg(int idx, UINT64 val)
{
	mips3.cpr[1][idx] = val;
}

INLINE UINT64 get_cop1_creg(int idx)
{
	return mips3.ccr[1][idx];
}

INLINE void set_cop1_creg(int idx, UINT64 val)
{
	mips3.ccr[1][idx] = val;
}

INLINE void handle_cop1(UINT32 op)
{
	double dtemp;

	/* note: additional condition codes available on R5000 only */

	if (!(SR & SR_COP1))
		generate_exception(EXCEPTION_BADCOP, 1);

	switch (RSREG)
	{
		case 0x00:	/* MFCz */		if (RTREG) RTVAL64 = (INT32)get_cop1_reg(RDREG);		break;
		case 0x01:	/* DMFCz */		if (RTREG) RTVAL64 = get_cop1_reg(RDREG);				break;
		case 0x02:	/* CFCz */		if (RTREG) RTVAL64 = (INT32)get_cop1_creg(RDREG);		break;
		case 0x04:	/* MTCz */		set_cop1_reg(RDREG, RTVAL32);							break;
		case 0x05:	/* DMTCz */		set_cop1_reg(RDREG, RTVAL64);							break;
		case 0x06:	/* CTCz */		set_cop1_creg(RDREG, RTVAL32);							break;
		case 0x08:	/* BC */
			switch ((op >> 16) & 3)
			{
				case 0x00:	/* BCzF */	if (!GET_FCC((op >> 18) & 7)) ADDPC(SIMMVAL);	break;
				case 0x01:	/* BCzT */	if (GET_FCC((op >> 18) & 7)) ADDPC(SIMMVAL);	break;
				case 0x02:	/* BCzFL */	if (!GET_FCC((op >> 18) & 7)) ADDPC(SIMMVAL); else mips3.pc += 4;	break;
				case 0x03:	/* BCzTL */	if (GET_FCC((op >> 18) & 7)) ADDPC(SIMMVAL); else mips3.pc += 4;	break;
			}
			break;
		default:
			switch (op & 0x3f)
			{
				case 0x00:
					if (IS_SINGLE(op))	/* ADD.S */
						FDVALS = FSVALS + FTVALS;
					else				/* ADD.D */
						FDVALD = FSVALD + FTVALD;
					break;

				case 0x01:
					if (IS_SINGLE(op))	/* SUB.S */
						FDVALS = FSVALS - FTVALS;
					else				/* SUB.D */
						FDVALD = FSVALD - FTVALD;
					break;

				case 0x02:
					if (IS_SINGLE(op))	/* MUL.S */
						FDVALS = FSVALS * FTVALS;
					else				/* MUL.D */
						FDVALD = FSVALD * FTVALD;
					break;

				case 0x03:
					if (IS_SINGLE(op))	/* DIV.S */
						FDVALS = FSVALS / FTVALS;
					else				/* DIV.D */
						FDVALD = FSVALD / FTVALD;
					break;

				case 0x04:
					if (IS_SINGLE(op))	/* SQRT.S */
						FDVALS = sqrt(FSVALS);
					else				/* SQRT.D */
						FDVALD = sqrt(FSVALD);
					break;

				case 0x05:
					if (IS_SINGLE(op))	/* ABS.S */
						FDVALS = fabs(FSVALS);
					else				/* ABS.D */
						FDVALD = fabs(FSVALD);
					break;

				case 0x06:
					if (IS_SINGLE(op))	/* MOV.S */
						FDVALS = FSVALS;
					else				/* MOV.D */
						FDVALD = FSVALD;
					break;

				case 0x07:
					if (IS_SINGLE(op))	/* NEG.S */
						FDVALS = -FSVALS;
					else				/* NEG.D */
						FDVALD = -FSVALD;
					break;

				case 0x08:
					if (IS_SINGLE(op))	/* ROUND.L.S */
					{
						double temp = FSVALS;
						if (temp < 0)
							temp = ceil(temp - 0.5);
						else
							temp = floor(temp + 0.5);
						mips3.cpr[1][FDREG] = (INT64)temp;
					}
					else				/* ROUND.L.D */
					{
						double temp = FSVALD;
						if (temp < 0)
							temp = ceil(temp - 0.5);
						else
							temp = floor(temp + 0.5);
						mips3.cpr[1][FDREG] = (INT64)temp;
					}
					break;

				case 0x09:
					if (IS_SINGLE(op))	/* TRUNC.L.S */
					{
						double temp = FSVALS;
						if (temp < 0)
							temp = ceil(temp);
						else
							temp = floor(temp);
						mips3.cpr[1][FDREG] = (INT64)temp;
					}
					else				/* TRUNC.L.D */
					{
						double temp = FSVALD;
						if (temp < 0)
							temp = ceil(temp);
						else
							temp = floor(temp);
						mips3.cpr[1][FDREG] = (INT64)temp;
					}
					break;

				case 0x0a:
					if (IS_SINGLE(op))	/* CEIL.L.S */
						dtemp = ceil(FSVALS);
					else				/* CEIL.L.D */
						dtemp = ceil(FSVALD);
					mips3.cpr[1][FDREG] = (INT64)dtemp;
					break;

				case 0x0b:
					if (IS_SINGLE(op))	/* FLOOR.L.S */
						dtemp = floor(FSVALS);
					else				/* FLOOR.L.D */
						dtemp = floor(FSVALD);
					mips3.cpr[1][FDREG] = (INT64)dtemp;
					break;

				case 0x0c:
					if (IS_SINGLE(op))	/* ROUND.W.S */
					{
						dtemp = FSVALS;
						if (dtemp < 0)
							dtemp = ceil(dtemp - 0.5);
						else
							dtemp = floor(dtemp + 0.5);
						mips3.cpr[1][FDREG] = (INT32)dtemp;
					}
					else				/* ROUND.W.D */
					{
						dtemp = FSVALD;
						if (dtemp < 0)
							dtemp = ceil(dtemp - 0.5);
						else
							dtemp = floor(dtemp + 0.5);
						mips3.cpr[1][FDREG] = (INT32)dtemp;
					}
					break;

				case 0x0d:
					if (IS_SINGLE(op))	/* TRUNC.W.S */
					{
						dtemp = FSVALS;
						if (dtemp < 0)
							dtemp = ceil(dtemp);
						else
							dtemp = floor(dtemp);
						mips3.cpr[1][FDREG] = (INT32)dtemp;
					}
					else				/* TRUNC.W.D */
					{
						dtemp = FSVALD;
						if (dtemp < 0)
							dtemp = ceil(dtemp);
						else
							dtemp = floor(dtemp);
						mips3.cpr[1][FDREG] = (INT32)dtemp;
					}
					break;

				case 0x0e:
					if (IS_SINGLE(op))	/* CEIL.W.S */
						dtemp = ceil(FSVALS);
					else				/* CEIL.W.D */
						dtemp = ceil(FSVALD);
					mips3.cpr[1][FDREG] = (INT32)dtemp;
					break;

				case 0x0f:
					if (IS_SINGLE(op))	/* FLOOR.W.S */
						dtemp = floor(FSVALS);
					else				/* FLOOR.W.D */
						dtemp = floor(FSVALD);
					mips3.cpr[1][FDREG] = (INT32)dtemp;
					break;

				case 0x11:	/* R5000 */
					if (GET_FCC((op >> 18) & 7) == ((op >> 16) & 1))
					{
						if (IS_SINGLE(op))	/* MOVT/F.S */
							FDVALS = FSVALS;
						else				/* MOVT/F.D */
							FDVALD = FSVALD;
					}
					break;

				case 0x12:	/* R5000 */
					if (RTVAL64 == 0)
					{
						if (IS_SINGLE(op))	/* MOVZ.S */
							FDVALS = FSVALS;
						else				/* MOVZ.D */
							FDVALD = FSVALD;
					}
					break;

				case 0x13:	/* R5000 */
					if (RTVAL64 != 0)
					{
						if (IS_SINGLE(op))	/* MOVN.S */
							FDVALS = FSVALS;
						else				/* MOVN.D */
							FDVALD = FSVALD;
					}
					break;

				case 0x15:	/* R5000 */
					if (IS_SINGLE(op))	/* RECIP.S */
						FDVALS = 1.0 / FSVALS;
					else				/* RECIP.D */
						FDVALD = 1.0 / FSVALD;
					break;

				case 0x16:	/* R5000 */
					if (IS_SINGLE(op))	/* RSQRT.S */
						FDVALS = 1.0 / sqrt(FSVALS);
					else				/* RSQRT.D */
						FDVALD = 1.0 / sqrt(FSVALD);
					break;

				case 0x20:
					if (IS_INTEGRAL(op))
					{
						if (IS_SINGLE(op))	/* CVT.S.W */
							FDVALS = (INT32)mips3.cpr[1][FSREG];
						else				/* CVT.S.L */
							FDVALS = (INT64)mips3.cpr[1][FSREG];
					}
					else					/* CVT.S.D */
						FDVALS = FSVALD;
					break;

				case 0x21:
					if (IS_INTEGRAL(op))
					{
						if (IS_SINGLE(op))	/* CVT.D.W */
							FDVALD = (INT32)mips3.cpr[1][FSREG];
						else				/* CVT.D.L */
							FDVALD = (INT64)mips3.cpr[1][FSREG];
					}
					else					/* CVT.D.S */
						FDVALD = FSVALS;
					break;

				case 0x24:
					if (IS_SINGLE(op))	/* CVT.W.S */
						mips3.cpr[1][FDREG] = (INT32)FSVALS;
					else
						mips3.cpr[1][FDREG] = (INT32)FSVALD;
					break;

				case 0x25:
					if (IS_SINGLE(op))	/* CVT.L.S */
						mips3.cpr[1][FDREG] = (INT64)FSVALS;
					else				/* CVT.L.D */
						mips3.cpr[1][FDREG] = (INT64)FSVALD;
					break;

				case 0x30:
				case 0x38:
					if (IS_SINGLE(op))	/* C.F.S */
						SET_FCC((op >> 8) & 7, 0);
					else				/* C.F.D */
						SET_FCC((op >> 8) & 7, 0);
					break;

				case 0x31:
				case 0x39:
					if (IS_SINGLE(op))	/* C.UN.S */
						SET_FCC((op >> 8) & 7, 0);
					else				/* C.UN.D */
						SET_FCC((op >> 8) & 7, 0);
					break;

				case 0x32:
				case 0x3a:
					if (IS_SINGLE(op))	/* C.EQ.S */
						SET_FCC((op >> 8) & 7, (FSVALS == FTVALS));
					else				/* C.EQ.D */
						SET_FCC((op >> 8) & 7, (FSVALD == FTVALD));
					break;

				case 0x33:
				case 0x3b:
					if (IS_SINGLE(op))	/* C.UEQ.S */
						SET_FCC((op >> 8) & 7, (FSVALS == FTVALS));
					else				/* C.UEQ.D */
						SET_FCC((op >> 8) & 7, (FSVALD == FTVALD));
					break;

				case 0x34:
				case 0x3c:
					if (IS_SINGLE(op))	/* C.OLT.S */
						SET_FCC((op >> 8) & 7, (FSVALS < FTVALS));
					else				/* C.OLT.D */
						SET_FCC((op >> 8) & 7, (FSVALD < FTVALD));
					break;

				case 0x35:
				case 0x3d:
					if (IS_SINGLE(op))	/* C.ULT.S */
						SET_FCC((op >> 8) & 7, (FSVALS < FTVALS));
					else				/* C.ULT.D */
						SET_FCC((op >> 8) & 7, (FSVALD < FTVALD));
					break;

				case 0x36:
				case 0x3e:
					if (IS_SINGLE(op))	/* C.OLE.S */
						SET_FCC((op >> 8) & 7, (FSVALS <= FTVALS));
					else				/* C.OLE.D */
						SET_FCC((op >> 8) & 7, (FSVALD <= FTVALD));
					break;

				case 0x37:
				case 0x3f:
					if (IS_SINGLE(op))	/* C.ULE.S */
						SET_FCC((op >> 8) & 7, (FSVALS <= FTVALS));
					else				/* C.ULE.D */
						SET_FCC((op >> 8) & 7, (FSVALD <= FTVALD));
					break;

				default:
					fprintf(stderr, "cop1 %X\n", op);
					break;
			}
			break;
	}
}



/* a COP1 instruction (not a branch) from translated code: exactly the interpreter's */
static void jit_cop1_helper(UINT32 op)
{
	handle_cop1(op);
}



/*###################################################################################################
**	COP1X (FPU EXTRA) EXECUTION HANDLING
**#################################################################################################*/

INLINE void handle_cop1x(UINT32 op)
{
	if (!(SR & SR_COP1))
		generate_exception(EXCEPTION_BADCOP, 1);

	switch (op & 0x3f)
	{
		case 0x00:		/* LWXC1 */
			FDVALS = RLONG(RSVAL32 + RTVAL32);
			break;

		case 0x01:		/* LDXC1 */
			FDVALD = RDOUBLE(RSVAL32 + RTVAL32);
			break;

		case 0x08:		/* SWXC1 */
			WDOUBLE(RSVAL32 + RTVAL32, FSVALS);
			break;

		case 0x09:		/* SDXC1 */
			WDOUBLE(RSVAL32 + RTVAL32, FSVALD);
			break;

		case 0x0f:		/* PREFX */
			break;

		case 0x20:		/* MADD.S */
			FDVALS = FSVALS * FTVALS + FRVALS;
			break;

		case 0x21:		/* MADD.D */
			FDVALD = FSVALD * FTVALD + FRVALD;
			break;

		case 0x28:		/* MSUB.S */
			FDVALS = FSVALS * FTVALS - FRVALS;
			break;

		case 0x29:		/* MSUB.D */
			FDVALD = FSVALD * FTVALD - FRVALD;
			break;

		case 0x30:		/* NMADD.S */
			FDVALS = -(FSVALS * FTVALS + FRVALS);
			break;

		case 0x31:		/* NMADD.D */
			FDVALD = -(FSVALD * FTVALD + FRVALD);
			break;

		case 0x38:		/* NMSUB.S */
			FDVALS = -(FSVALS * FTVALS - FRVALS);
			break;

		case 0x39:		/* NMSUB.D */
			FDVALD = -(FSVALD * FTVALD - FRVALD);
			break;

		case 0x24:		/* MADD.W */
		case 0x25:		/* MADD.L */
		case 0x2c:		/* MSUB.W */
		case 0x2d:		/* MSUB.L */
		case 0x34:		/* NMADD.W */
		case 0x35:		/* NMADD.L */
		case 0x3c:		/* NMSUB.W */
		case 0x3d:		/* NMSUB.L */
		default:
			fprintf(stderr, "cop1x %X\n", op);
			break;
	}
}



/*###################################################################################################
**	COP2 (CUSTOM) EXECUTION HANDLING
**#################################################################################################*/

INLINE UINT64 get_cop2_reg(int idx)
{
	return mips3.cpr[2][idx];
}

INLINE void set_cop2_reg(int idx, UINT64 val)
{
	mips3.cpr[2][idx] = val;
}

INLINE UINT64 get_cop2_creg(int idx)
{
	return mips3.ccr[2][idx];
}

INLINE void set_cop2_creg(int idx, UINT64 val)
{
	mips3.ccr[2][idx] = val;
}

INLINE void handle_cop2(UINT32 op)
{
	if (!(SR & SR_COP2))
		generate_exception(EXCEPTION_BADCOP, 1);

	switch (RSREG)
	{
		case 0x00:	/* MFCz */		if (RTREG) RTVAL64 = (INT32)get_cop2_reg(RDREG);		break;
		case 0x01:	/* DMFCz */		if (RTREG) RTVAL64 = get_cop2_reg(RDREG);				break;
		case 0x02:	/* CFCz */		if (RTREG) RTVAL64 = (INT32)get_cop2_creg(RDREG);		break;
		case 0x04:	/* MTCz */		set_cop2_reg(RDREG, RTVAL32);							break;
		case 0x05:	/* DMTCz */		set_cop2_reg(RDREG, RTVAL64);							break;
		case 0x06:	/* CTCz */		set_cop2_creg(RDREG, RTVAL32);							break;
		case 0x08:	/* BC */
			switch (RTREG)
			{
				case 0x00:	/* BCzF */	if (!mips3.cf[2]) ADDPC(SIMMVAL);					break;
				case 0x01:	/* BCzF */	if (mips3.cf[2]) ADDPC(SIMMVAL);					break;
				case 0x02:	/* BCzFL */	invalid_instruction(op);							break;
				case 0x03:	/* BCzTL */	invalid_instruction(op);							break;
				default:	invalid_instruction(op);										break;
			}
			break;
		case 0x10:
		case 0x11:
		case 0x12:
		case 0x13:
		case 0x14:
		case 0x15:
		case 0x16:
		case 0x17:
		case 0x18:
		case 0x19:
		case 0x1a:
		case 0x1b:
		case 0x1c:
		case 0x1d:
		case 0x1e:
		case 0x1f:	/* COP */		invalid_instruction(op);								break;
		default:	invalid_instruction(op);												break;
	}
}



/*###################################################################################################
**	CORE EXECUTION LOOP
**#################################################################################################*/

static int mips3_execute(int cycles)
{
	/* count cycles and interrupt cycles */
	mips3_icount = cycles;
	mips3_icount -= mips3.interrupt_cycles;
	mips3.interrupt_cycles = 0;

	if (mips3.bigendian)
		change_pc(mips3.pc);
	else
		change_pc(mips3.pc);


	/* optional fast RAM (see mips3_add_fastram) */
	fastram_attach();

	/* check for IRQs */
	check_irqs();

	/* core execution loop */
	do
	{
		UINT32 op;
		UINT64 temp64;
		int temp;

		/* debugging */
		mips3.ppc = mips3.pc;
		CALL_MAME_DEBUG;

#if MIPS3_JIT_SUPPORTED
		/* recompiled block, when there are enough cycles left for all of it */
		if (jit_enabled && mips3.nextpc == ~0)
		{
			struct jit_block *block = jit_lookup(mips3.pc);
			if (block && (int)block->len <= mips3_icount)
			{
				/* run blocks back to back while they fit in the timeslice; */
				/* each takes its own cycles, and none taken means a side exit */
				/* before its first instruction, which the interpreter then runs */
				int ran = 0, stalled = 0;
				for (;;)
				{
					int before = mips3_icount;
					mips3.pc = ((jit_func)block->code)();
					if (mips3_icount == before)
					{
						stalled = 1;
						break;
					}
					ran = 1;
					if (mips3_icount <= 0)
						break;
					block = jit_lookup(mips3.pc);
					if (!block || (int)block->len > mips3_icount)
						break;
				}
				if (ran)
				{
					change_pc(mips3.pc);
					if (!stalled)
					{
						mips3.ppc = mips3.pc - 4;
						continue;
					}
					mips3.ppc = mips3.pc;
				}
			}
		}
#endif

		/* instruction fetch */
		op = ROPCODE(mips3.pc);

		/* adjust for next PC */
		if (mips3.nextpc != ~0)
		{
			mips3.pc = mips3.nextpc;
			mips3.nextpc = ~0;
			if (mips3.bigendian)
				change_pc(mips3.pc);
			else
				change_pc(mips3.pc);
		}
		else
			mips3.pc += 4;

		/* parse the instruction */
		switch (op >> 26)
		{
			case 0x00:	/* SPECIAL */
				switch (op & 63)
				{
					case 0x00:	/* SLL */		if (RDREG) RDVAL64 = (INT32)(RTVAL32 << SHIFT);					break;
					case 0x01:	/* MOVF - R5000*/if (RDREG && GET_FCC((op >> 18) & 7) == ((op >> 16) & 1)) RDVAL64 = RSVAL64;	break;
					case 0x02:	/* SRL */		if (RDREG) RDVAL64 = (INT32)(RTVAL32 >> SHIFT);					break;
					case 0x03:	/* SRA */		if (RDREG) RDVAL64 = (INT32)RTVAL32 >> SHIFT;					break;
					case 0x04:	/* SLLV */		if (RDREG) RDVAL64 = (INT32)(RTVAL32 << (RSVAL32 & 31));		break;
					case 0x06:	/* SRLV */		if (RDREG) RDVAL64 = (INT32)(RTVAL32 >> (RSVAL32 & 31));		break;
					case 0x07:	/* SRAV */		if (RDREG) RDVAL64 = (INT32)RTVAL32 >> (RSVAL32 & 31);			break;
					case 0x08:	/* JR */		SETPC(RSVAL32);													break;
					case 0x09:	/* JALR */		SETPCL(RSVAL32,RDREG);											break;
					case 0x0a:	/* MOVZ - R5000 */if (RTVAL64 == 0) { if (RDREG) RDVAL64 = RSVAL64; }			break;
					case 0x0b:	/* MOVN - R5000 */if (RTVAL64 != 0) { if (RDREG) RDVAL64 = RSVAL64; }			break;
					case 0x0c:	/* SYSCALL */	generate_exception(EXCEPTION_SYSCALL, 1);						break;
					case 0x0d:	/* BREAK */		generate_exception(EXCEPTION_BREAK, 1);							break;
					case 0x0f:	/* SYNC */		/* effective no-op */											break;
					case 0x10:	/* MFHI */		if (RDREG) RDVAL64 = HIVAL64;									break;
					case 0x11:	/* MTHI */		HIVAL64 = RSVAL64;												break;
					case 0x12:	/* MFLO */		if (RDREG) RDVAL64 = LOVAL64;									break;
					case 0x13:	/* MTLO */		LOVAL64 = RSVAL64;												break;
					case 0x14:	/* DSLLV */		if (RDREG) RDVAL64 = RTVAL64 << (RSVAL32 & 63);					break;
					case 0x16:	/* DSRLV */		if (RDREG) RDVAL64 = RTVAL64 >> (RSVAL32 & 63);					break;
					case 0x17:	/* DSRAV */		if (RDREG) RDVAL64 = (INT64)RTVAL64 >> (RSVAL32 & 63);			break;
					case 0x18:	/* MULT */
						temp64 = (INT64)(INT32)RSVAL32 * (INT64)(INT32)RTVAL32;
						LOVAL64 = (INT32)temp64;
						HIVAL64 = (INT32)(temp64 >> 32);
						mips3_icount -= 3;
						break;
					case 0x19:	/* MULTU */
						temp64 = (UINT64)RSVAL32 * (UINT64)RTVAL32;
						LOVAL64 = (INT32)temp64;
						HIVAL64 = (INT32)(temp64 >> 32);
						mips3_icount -= 3;
						break;
					case 0x1a:	/* DIV */
						if (RTVAL32)
						{
							LOVAL64 = (INT32)((INT32)RSVAL32 / (INT32)RTVAL32);
							HIVAL64 = (INT32)((INT32)RSVAL32 % (INT32)RTVAL32);
						}
						mips3_icount -= 35;
						break;
					case 0x1b:	/* DIVU */
						if (RTVAL32)
						{
							LOVAL64 = (INT32)(RSVAL32 / RTVAL32);
							HIVAL64 = (INT32)(RSVAL32 % RTVAL32);
						}
						mips3_icount -= 35;
						break;
					case 0x1c:	/* DMULT */
						temp64 = (INT64)RSVAL64 * (INT64)RTVAL64;
						LOVAL64 = temp64;
						HIVAL64 = (INT64)temp64 >> 63;
						mips3_icount -= 7;
						break;
					case 0x1d:	/* DMULTU */
						temp64 = (UINT64)RSVAL64 * (UINT64)RTVAL64;
						LOVAL64 = temp64;
						HIVAL64 = 0;
						mips3_icount -= 7;
						break;
					case 0x1e:	/* DDIV */
						if (RTVAL64)
						{
							LOVAL64 = (INT64)RSVAL64 / (INT64)RTVAL64;
							HIVAL64 = (INT64)RSVAL64 % (INT64)RTVAL64;
						}
						mips3_icount -= 67;
						break;
					case 0x1f:	/* DDIVU */
						if (RTVAL64)
						{
							LOVAL64 = RSVAL64 / RTVAL64;
							HIVAL64 = RSVAL64 % RTVAL64;
						}
						mips3_icount -= 67;
						break;
					case 0x20:	/* ADD */
						if (ENABLE_OVERFLOWS && RSVAL32 > ~RTVAL32) generate_exception(EXCEPTION_OVERFLOW, 1);
						else RDVAL64 = (INT32)(RSVAL32 + RTVAL32);
						break;
					case 0x21:	/* ADDU */		if (RDREG) RDVAL64 = (INT32)(RSVAL32 + RTVAL32);				break;
					case 0x22:	/* SUB */
						if (ENABLE_OVERFLOWS && RSVAL32 < RTVAL32) generate_exception(EXCEPTION_OVERFLOW, 1);
						else RDVAL64 = (INT32)(RSVAL32 - RTVAL32);
						break;
					case 0x23:	/* SUBU */		if (RDREG) RDVAL64 = (INT32)(RSVAL32 - RTVAL32);				break;
					case 0x24:	/* AND */		if (RDREG) RDVAL64 = RSVAL64 & RTVAL64;							break;
					case 0x25:	/* OR */		if (RDREG) RDVAL64 = RSVAL64 | RTVAL64;							break;
					case 0x26:	/* XOR */		if (RDREG) RDVAL64 = RSVAL64 ^ RTVAL64;							break;
					case 0x27:	/* NOR */		if (RDREG) RDVAL64 = ~(RSVAL64 | RTVAL64);						break;
					case 0x2a:	/* SLT */		if (RDREG) RDVAL64 = (INT64)RSVAL64 < (INT64)RTVAL64;			break;
					case 0x2b:	/* SLTU */		if (RDREG) RDVAL64 = (UINT64)RSVAL64 < (UINT64)RTVAL64;			break;
					case 0x2c:	/* DADD */
						if (ENABLE_OVERFLOWS && RSVAL64 > ~RTVAL64) generate_exception(EXCEPTION_OVERFLOW, 1);
						else RDVAL64 = RSVAL64 + RTVAL64;
						break;
					case 0x2d:	/* DADDU */		if (RDREG) RDVAL64 = RSVAL64 + RTVAL64;							break;
					case 0x2e:	/* DSUB */
						if (ENABLE_OVERFLOWS && RSVAL64 < RTVAL64) generate_exception(EXCEPTION_OVERFLOW, 1);
						else RDVAL64 = RSVAL64 - RTVAL64;
						break;
					case 0x2f:	/* DSUBU */		if (RDREG) RDVAL64 = RSVAL64 - RTVAL64;							break;
					case 0x30:	/* TGE */		if ((INT64)RSVAL64 >= (INT64)RTVAL64) generate_exception(EXCEPTION_TRAP, 1); break;
					case 0x31:	/* TGEU */		if (RSVAL64 >= RTVAL64) generate_exception(EXCEPTION_TRAP, 1);	break;
					case 0x32:	/* TLT */		if ((INT64)RSVAL64 < (INT64)RTVAL64) generate_exception(EXCEPTION_TRAP, 1); break;
					case 0x33:	/* TLTU */		if (RSVAL64 < RTVAL64) generate_exception(EXCEPTION_TRAP, 1);	break;
					case 0x34:	/* TEQ */		if (RSVAL64 == RTVAL64) generate_exception(EXCEPTION_TRAP, 1);	break;
					case 0x36:	/* TNE */		if (RSVAL64 != RTVAL64) generate_exception(EXCEPTION_TRAP, 1);	break;
					case 0x38:	/* DSLL */		if (RDREG) RDVAL64 = RTVAL64 << SHIFT;							break;
					case 0x3a:	/* DSRL */		if (RDREG) RDVAL64 = RTVAL64 >> SHIFT;							break;
					case 0x3b:	/* DSRA */		if (RDREG) RDVAL64 = (INT64)RTVAL64 >> SHIFT;					break;
					case 0x3c:	/* DSLL32 */	if (RDREG) RDVAL64 = RTVAL64 << (SHIFT + 32);					break;
					case 0x3e:	/* DSRL32 */	if (RDREG) RDVAL64 = RTVAL64 >> (SHIFT + 32);					break;
					case 0x3f:	/* DSRA32 */	if (RDREG) RDVAL64 = (INT64)RTVAL64 >> (SHIFT + 32);			break;
					default:	/* ??? */		invalid_instruction(op);										break;
				}
				break;

			case 0x01:	/* REGIMM */
				switch (RTREG)
				{
					case 0x00:	/* BLTZ */		if ((INT64)RSVAL64 < 0) ADDPC(SIMMVAL);							break;
					case 0x01:	/* BGEZ */		if ((INT64)RSVAL64 >= 0) ADDPC(SIMMVAL);						break;
					case 0x02:	/* BLTZL */		if ((INT64)RSVAL64 < 0) ADDPC(SIMMVAL);	else mips3.pc += 4;		break;
					case 0x03:	/* BGEZL */		if ((INT64)RSVAL64 >= 0) ADDPC(SIMMVAL); else mips3.pc += 4; 	break;
					case 0x08:	/* TGEI */		if ((INT64)RSVAL64 >= SIMMVAL) generate_exception(EXCEPTION_TRAP, 1);	break;
					case 0x09:	/* TGEIU */		if (RSVAL64 >= SIMMVAL) generate_exception(EXCEPTION_TRAP, 1);	break;
					case 0x0a:	/* TLTI */		if ((INT64)RSVAL64 < SIMMVAL) generate_exception(EXCEPTION_TRAP, 1);	break;
					case 0x0b:	/* TLTIU */		if (RSVAL64 >= SIMMVAL) generate_exception(EXCEPTION_TRAP, 1);	break;
					case 0x0c:	/* TEQI */		if (RSVAL64 == SIMMVAL) generate_exception(EXCEPTION_TRAP, 1);	break;
					case 0x0e:	/* TNEI */		if (RSVAL64 != SIMMVAL) generate_exception(EXCEPTION_TRAP, 1);	break;
					case 0x10:	/* BLTZAL */	if ((INT64)RSVAL64 < 0) ADDPCL(SIMMVAL,31);						break;
					case 0x11:	/* BGEZAL */	if ((INT64)RSVAL64 >= 0) ADDPCL(SIMMVAL,31);					break;
					case 0x12:	/* BLTZALL */	if ((INT64)RSVAL64 < 0) ADDPCL(SIMMVAL,31) else mips3.pc += 4;	break;
					case 0x13:	/* BGEZALL */	if ((INT64)RSVAL64 >= 0) ADDPCL(SIMMVAL,31) else mips3.pc += 4;	break;
					default:	/* ??? */		invalid_instruction(op);										break;
				}
				break;

			case 0x02:	/* J */			ABSPC(LIMMVAL);															break;
			case 0x03:	/* JAL */		ABSPCL(LIMMVAL,31);														break;
			case 0x04:	/* BEQ */		if (RSVAL64 == RTVAL64) ADDPC(SIMMVAL);									break;
			case 0x05:	/* BNE */		if (RSVAL64 != RTVAL64) ADDPC(SIMMVAL);									break;
			case 0x06:	/* BLEZ */		if ((INT64)RSVAL64 <= 0) ADDPC(SIMMVAL);								break;
			case 0x07:	/* BGTZ */		if ((INT64)RSVAL64 > 0) ADDPC(SIMMVAL);									break;
			case 0x08:	/* ADDI */
				if (ENABLE_OVERFLOWS && RSVAL32 > ~SIMMVAL) generate_exception(EXCEPTION_OVERFLOW, 1);
				else if (RTREG) RTVAL64 = (INT32)(RSVAL32 + SIMMVAL);
				break;
			case 0x09:	/* ADDIU */		if (RTREG) RTVAL64 = (INT32)(RSVAL32 + SIMMVAL);						break;
			case 0x0a:	/* SLTI */		if (RTREG) RTVAL64 = (INT64)RSVAL64 < (INT64)SIMMVAL;					break;
			case 0x0b:	/* SLTIU */		if (RTREG) RTVAL64 = (UINT64)RSVAL64 < (UINT64)SIMMVAL;					break;
			case 0x0c:	/* ANDI */		if (RTREG) RTVAL64 = RSVAL64 & UIMMVAL;									break;
			case 0x0d:	/* ORI */		if (RTREG) RTVAL64 = RSVAL64 | UIMMVAL;									break;
			case 0x0e:	/* XORI */		if (RTREG) RTVAL64 = RSVAL64 ^ UIMMVAL;									break;
			case 0x0f:	/* LUI */		if (RTREG) RTVAL64 = (INT32)(UIMMVAL << 16);							break;
			case 0x10:	/* COP0 */		handle_cop0(op);														break;
			case 0x11:	/* COP1 */		handle_cop1(op);														break;
			case 0x12:	/* COP2 */		handle_cop2(op);														break;
			case 0x13:	/* COP1X - R5000 */handle_cop1x(op);													break;
			case 0x14:	/* BEQL */		if (RSVAL64 == RTVAL64) ADDPC(SIMMVAL); else mips3.pc += 4;				break;
			case 0x15:	/* BNEL */		if (RSVAL64 != RTVAL64) ADDPC(SIMMVAL);	else mips3.pc += 4;				break;
			case 0x16:	/* BLEZL */		if ((INT64)RSVAL64 <= 0) ADDPC(SIMMVAL); else mips3.pc += 4;			break;
			case 0x17:	/* BGTZL */		if ((INT64)RSVAL64 > 0) ADDPC(SIMMVAL); else mips3.pc += 4;				break;
			case 0x18:	/* DADDI */
				if (ENABLE_OVERFLOWS && RSVAL64 > ~SIMMVAL) generate_exception(EXCEPTION_OVERFLOW, 1);
				else if (RTREG) RTVAL64 = RSVAL64 + (INT64)SIMMVAL;
				break;
			case 0x19:	/* DADDIU */	if (RTREG) RTVAL64 = RSVAL64 + (UINT64)SIMMVAL;							break;
			case 0x1a:	/* LDL */		(*mips3.ldl)(op);														break;
			case 0x1b:	/* LDR */		(*mips3.ldr)(op);														break;
			case 0x20:	/* LB */		temp = RBYTE(SIMMVAL+RSVAL32); if (RTREG) RTVAL64 = (INT8)temp;			break;
			case 0x21:	/* LH */		temp = RWORD(SIMMVAL+RSVAL32); if (RTREG) RTVAL64 = (INT16)temp;		break;
			case 0x22:	/* LWL */		(*mips3.lwl)(op);														break;
			case 0x23:	/* LW */		temp = RLONG(SIMMVAL+RSVAL32); if (RTREG) RTVAL64 = (INT32)temp;		break;
			case 0x24:	/* LBU */		temp = RBYTE(SIMMVAL+RSVAL32); if (RTREG) RTVAL64 = (UINT8)temp;		break;
			case 0x25:	/* LHU */		temp = RWORD(SIMMVAL+RSVAL32); if (RTREG) RTVAL64 = (UINT16)temp;		break;
			case 0x26:	/* LWR */		(*mips3.lwr)(op);														break;
			case 0x27:	/* LWU */		temp = RLONG(SIMMVAL+RSVAL32); if (RTREG) RTVAL64 = (UINT32)temp;		break;
			case 0x28:	/* SB */		WBYTE(SIMMVAL+RSVAL32, RTVAL32);										break;
			case 0x29:	/* SH */		WWORD(SIMMVAL+RSVAL32, RTVAL32); 										break;
			case 0x2a:	/* SWL */		(*mips3.swl)(op);														break;
			case 0x2b:	/* SW */		WLONG(SIMMVAL+RSVAL32, RTVAL32);										break;
			case 0x2c:	/* SDL */		(*mips3.sdl)(op);														break;
			case 0x2d:	/* SDR */		(*mips3.sdr)(op);														break;
			case 0x2e:	/* SWR */		(*mips3.swr)(op);														break;
			case 0x2f:	/* CACHE */		/* effective no-op */													break;
			case 0x30:	/* LL */		log_cb(RETRO_LOG_DEBUG, LOGPRE "mips3 Unhandled op: LL\n");									break;
			case 0x31:	/* LWC1 */		set_cop1_reg(RTREG, RLONG(SIMMVAL+RSVAL32));							break;
			case 0x32:	/* LWC2 */		set_cop2_reg(RTREG, RLONG(SIMMVAL+RSVAL32));							break;
			case 0x33:	/* PREF */		/* effective no-op */													break;
			case 0x34:	/* LLD */		log_cb(RETRO_LOG_DEBUG, LOGPRE "mips3 Unhandled op: LLD\n");									break;
			case 0x35:	/* LDC1 */		set_cop1_reg(RTREG, RDOUBLE(SIMMVAL+RSVAL32));							break;
			case 0x36:	/* LDC2 */		set_cop2_reg(RTREG, RDOUBLE(SIMMVAL+RSVAL32));							break;
			case 0x37:	/* LD */		temp64 = RDOUBLE(SIMMVAL+RSVAL32); if (RTREG) RTVAL64 = temp64;			break;
			case 0x38:	/* SC */		log_cb(RETRO_LOG_DEBUG, LOGPRE "mips3 Unhandled op: SC\n");									break;
			case 0x39:	/* SWC1 */		WLONG(SIMMVAL+RSVAL32, get_cop1_reg(RTREG));							break;
			case 0x3a:	/* SWC2 */		WLONG(SIMMVAL+RSVAL32, get_cop2_reg(RTREG));							break;
			case 0x3b:	/* SWC3 */		invalid_instruction(op);												break;
			case 0x3c:	/* SCD */		log_cb(RETRO_LOG_DEBUG, LOGPRE "mips3 Unhandled op: SCD\n");									break;
			case 0x3d:	/* SDC1 */		WDOUBLE(SIMMVAL+RSVAL32, get_cop1_reg(RTREG));							break;
			case 0x3e:	/* SDC2 */		WDOUBLE(SIMMVAL+RSVAL32, get_cop2_reg(RTREG));							break;
			case 0x3f:	/* SD */		WDOUBLE(SIMMVAL+RSVAL32, RTVAL64);										break;
			default:	/* ??? */		invalid_instruction(op);												break;
		}
		mips3_icount--;

	} while (mips3_icount > 0 || mips3.nextpc != ~0);

	mips3_icount -= mips3.interrupt_cycles;
	mips3.interrupt_cycles = 0;
	return cycles - mips3_icount;
}



/*###################################################################################################
**	REGISTER SNOOP
**#################################################################################################*/

/*###################################################################################################
**	REGISTER MODIFY
**#################################################################################################*/

/*###################################################################################################
**	DEBUGGER DEFINITIONS
**#################################################################################################*/

static UINT8 mips3_reg_layout[] =
{
	MIPS3_PC,		MIPS3_SR,		-1,
	MIPS3_EPC,		MIPS3_CAUSE,	-1,
	MIPS3_COUNT,	MIPS3_COMPARE,	-1,
	MIPS3_HI,		MIPS3_LO,		-1,
	MIPS3_R0,	 	MIPS3_R16,		-1,
	MIPS3_R1, 		MIPS3_R17,		-1,
	MIPS3_R2, 		MIPS3_R18,		-1,
	MIPS3_R3, 		MIPS3_R19,		-1,
	MIPS3_R4, 		MIPS3_R20,		-1,
	MIPS3_R5, 		MIPS3_R21,		-1,
	MIPS3_R6, 		MIPS3_R22,		-1,
	MIPS3_R7, 		MIPS3_R23,		-1,
	MIPS3_R8,		MIPS3_R24,		-1,
	MIPS3_R9,		MIPS3_R25,		-1,
	MIPS3_R10,		MIPS3_R26,		-1,
	MIPS3_R11,		MIPS3_R27,		-1,
	MIPS3_R12,		MIPS3_R28,		-1,
	MIPS3_R13,		MIPS3_R29,		-1,
	MIPS3_R14,		MIPS3_R30,		-1,
	MIPS3_R15,		MIPS3_R31,		0
};

static UINT8 mips3_win_layout[] =
{
	 0, 0,45,20,	/* register window (top rows) */
	46, 0,33,14,	/* disassembler window (left colums) */
	 0,21,45, 1,	/* memory #1 window (right, upper middle) */
	46,15,33, 7,	/* memory #2 window (right, lower middle) */
	 0,23,80, 1,	/* command line window (bottom rows) */
};



/*###################################################################################################
**	DISASSEMBLY HOOK
**#################################################################################################*/

static offs_t mips3_dasm(char *buffer, offs_t pc)
{
#ifdef MAME_DEBUG
	extern unsigned dasmmips3(char *, unsigned);
	unsigned result;
	if (mips3.bigendian)
		change_pc(pc);
	else
		change_pc(pc);
    result = dasmmips3(buffer, pc);
	if (mips3.bigendian)
		change_pc(mips3.pc);
	else
		change_pc(mips3.pc);
    return result;
#else
	sprintf(buffer, "$%04X", ROPCODE(pc));
	return 4;
#endif
}



/*###################################################################################################
**	DOUBLEWORD READS/WRITES
**#################################################################################################*/

static UINT64 readmem32bedw_double(offs_t offset)
{
	UINT64 result = (UINT64)program_read_dword_32be(offset) << 32;
	return result | program_read_dword_32be(offset + 4);
}

static UINT64 readmem32ledw_double(offs_t offset)
{
	UINT64 result = program_read_dword_32le(offset);
	return result | ((UINT64)program_read_dword_32le(offset + 4) << 32);
}

static void writemem32bedw_double(offs_t offset, UINT64 data)
{
	program_write_dword_32be(offset, data >> 32);
	program_write_dword_32be(offset + 4, data);
}

static void writemem32ledw_double(offs_t offset, UINT64 data)
{
	program_write_dword_32le(offset, data);
	program_write_dword_32le(offset + 4, data >> 32);
}



/*###################################################################################################
**	COMPLEX OPCODE IMPLEMENTATIONS
**#################################################################################################*/

static void lwl_be(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	data32_t temp = RLONG(offs & ~3);
	if (RTREG)
	{
		if (!(offs & 3)) RTVAL64 = (INT32)temp;
		else
		{
			int shift = 8 * (offs & 3);
			RTVAL64 = (INT32)((RTVAL32 & (0x00ffffff >> (24 - shift))) | (temp << shift));
		}
	}
}

static void lwr_be(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	data32_t temp = RLONG(offs & ~3);
	if (RTREG)
	{
		if ((offs & 3) == 3) RTVAL64 = (INT32)temp;
		else
		{
			int shift = 8 * (offs & 3);
			RTVAL64 = (INT32)((RTVAL32 & (0xffffff00 << shift)) | (temp >> (24 - shift)));
		}
	}
}

static void ldl_be(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	UINT64 temp = RDOUBLE(offs & ~7);
	if (RTREG)
	{
		if (!(offs & 7)) RTVAL64 = temp;
		else
		{
			UINT64 mask = ~((UINT64)0xff << 56);
			int shift = 8 * (offs & 7);
			RTVAL64 = (RTVAL64 & (mask >> (56 - shift))) | (temp << shift);
		}
	}
}

static void ldr_be(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	UINT64 temp = RDOUBLE(offs & ~7);
	if (RTREG)
	{
		if ((offs & 7) == 7) RTVAL64 = temp;
		else
		{
			UINT64 mask = ~((UINT64)0xff);
			int shift = 8 * (offs & 7);
			RTVAL64 = (RTVAL64 & (mask << shift)) | (temp >> (56 - shift));
		}
	}
}

static void swl_be(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	if (!(offs & 3)) WLONG(offs, RTVAL32);
	else
	{
		data32_t temp = RLONG(offs & ~3);
		int shift = 8 * (offs & 3);
		WLONG(offs & ~3, (temp & (0xffffff00 << (24 - shift))) | (RTVAL32 >> shift));
	}
}


static void swr_be(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	if ((offs & 3) == 3) WLONG(offs & ~3, RTVAL32);
	else
	{
		data32_t temp = RLONG(offs & ~3);
		int shift = 8 * (offs & 3);
		WLONG(offs & ~3, (temp & (0x00ffffff >> shift)) | (RTVAL32 << (24 - shift)));
	}
}

static void sdl_be(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	if (!(offs & 7)) WDOUBLE(offs, RTVAL64);
	else
	{
		UINT64 temp = RDOUBLE(offs & ~7);
		UINT64 mask = ~((UINT64)0xff);
		int shift = 8 * (offs & 7);
		WDOUBLE(offs & ~7, (temp & (mask << (56 - shift))) | (RTVAL64 >> shift));
	}
}

static void sdr_be(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	if ((offs & 7) == 7) WDOUBLE(offs & ~7, RTVAL64);
	else
	{
		UINT64 temp = RDOUBLE(offs & ~7);
		UINT64 mask = ~((UINT64)0xff << 56);
		int shift = 8 * (offs & 7);
		WDOUBLE(offs & ~7, (temp & (mask >> shift)) | (RTVAL64 << (56 - shift)));
	}
}



static void lwl_le(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	data32_t temp = RLONG(offs & ~3);
	if (RTREG)
	{
		if ((offs & 3) == 3) RTVAL64 = (INT32)temp;
		else
		{
			int shift = 8 * (offs & 3);
			RTVAL64 = (INT32)((RTVAL32 & (0x00ffffff >> shift)) | (temp << (24 - shift)));
		}
	}
}

static void lwr_le(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	data32_t temp = RLONG(offs & ~3);
	if (RTREG)
	{
		if (!(offs & 3)) RTVAL64 = (INT32)temp;
		else
		{
			int shift = 8 * (offs & 3);
			RTVAL64 = (INT32)((RTVAL32 & (0xffffff00 << (24 - shift))) | (temp >> shift));
		}
	}
}

static void ldl_le(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	UINT64 temp = RDOUBLE(offs & ~7);
	if (RTREG)
	{
		if ((offs & 7) == 7) RTVAL64 = temp;
		else
		{
			UINT64 mask = ~((UINT64)0xff << 56);
			int shift = 8 * (offs & 7);
			RTVAL64 = (RTVAL64 & (mask >> shift)) | (temp << (56 - shift));
		}
	}
}

static void ldr_le(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	UINT64 temp = RDOUBLE(offs & ~7);
	if (RTREG)
	{
		if (!(offs & 7)) RTVAL64 = temp;
		else
		{
			UINT64 mask = ~((UINT64)0xff);
			int shift = 8 * (offs & 7);
			RTVAL64 = (RTVAL64 & (mask << (56 - shift))) | (temp >> shift);
		}
	}
}

static void swl_le(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	if ((offs & 3) == 3) WLONG(offs & ~3, RTVAL32);
	else
	{
		data32_t temp = RLONG(offs & ~3);
		int shift = 8 * (offs & 3);
		WLONG(offs & ~3, (temp & (0xffffff00 << shift)) | (RTVAL32 >> (24 - shift)));
	}
}

static void swr_le(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	if (!(offs & 3)) WLONG(offs, RTVAL32);
	else
	{
		data32_t temp = RLONG(offs & ~3);
		int shift = 8 * (offs & 3);
		WLONG(offs & ~3, (temp & (0x00ffffff >> (24 - shift))) | (RTVAL32 << shift));
	}
}

static void sdl_le(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	if ((offs & 7) == 7) WDOUBLE(offs & ~7, RTVAL64);
	else
	{
		UINT64 temp = RDOUBLE(offs & ~7);
		UINT64 mask = ~((UINT64)0xff);
		int shift = 8 * (offs & 7);
		WDOUBLE(offs & ~7, (temp & (mask << shift)) | (RTVAL64 >> (56 - shift)));
	}
}

static void sdr_le(UINT32 op)
{
	offs_t offs = SIMMVAL + RSVAL32;
	if (!(offs & 7)) WDOUBLE(offs, RTVAL64);
	else
	{
		UINT64 temp = RDOUBLE(offs & ~7);
		UINT64 mask = ~((UINT64)0xff << 56);
		int shift = 8 * (offs & 7);
		WDOUBLE(offs & ~7, (temp & (mask >> (56 - shift))) | (RTVAL64 << shift));
	}
}


#if (HAS_R4600)
/**************************************************************************
 * Generic set_info
 **************************************************************************/

static void r4600be_set_info(UINT32 state, union cpuinfo *info)
{
	if (state >= CPUINFO_INT_INPUT_STATE && state <= CPUINFO_INT_INPUT_STATE_LAST)
	{
		if (state <= CPUINFO_INT_INPUT_STATE + MIPS3_IRQ5)
			mips3_set_irq_line(state - CPUINFO_INT_INPUT_STATE, info->i);
		return;
	}
	switch (state)
	{
		/* --- the following bits of info are set as 64-bit signed integers --- */
		case CPUINFO_INT_PC:
		case CPUINFO_INT_REGISTER + MIPS3_PC:		mips3.pc = info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_SR:		SR = info->i;		break;
		case CPUINFO_INT_REGISTER + MIPS3_EPC:		mips3.cpr[0][COP0_EPC] = info->i; break;
		case CPUINFO_INT_REGISTER + MIPS3_CAUSE:	mips3.cpr[0][COP0_Cause] = info->i; break;
		case CPUINFO_INT_REGISTER + MIPS3_COUNT:	mips3.cpr[0][COP0_Count] = info->i; break;
		case CPUINFO_INT_REGISTER + MIPS3_COMPARE:	mips3.cpr[0][COP0_Compare] = info->i; break;

		case CPUINFO_INT_REGISTER + MIPS3_R0:		mips3.r[0] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R1:		mips3.r[1] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R2:		mips3.r[2] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R3:		mips3.r[3] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R4:		mips3.r[4] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R5:		mips3.r[5] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R6:		mips3.r[6] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R7:		mips3.r[7] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R8:		mips3.r[8] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R9:		mips3.r[9] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R10:		mips3.r[10] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R11:		mips3.r[11] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R12:		mips3.r[12] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R13:		mips3.r[13] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R14:		mips3.r[14] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R15:		mips3.r[15] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R16:		mips3.r[16] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R17:		mips3.r[17] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R18:		mips3.r[18] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R19:		mips3.r[19] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R20:		mips3.r[20] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R21:		mips3.r[21] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R22:		mips3.r[22] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R23:		mips3.r[23] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R24:		mips3.r[24] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R25:		mips3.r[25] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R26:		mips3.r[26] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R27:		mips3.r[27] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R28:		mips3.r[28] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R29:		mips3.r[29] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R30:		mips3.r[30] = (INT32)info->i;	break;
		case CPUINFO_INT_SP:
		case CPUINFO_INT_REGISTER + MIPS3_R31:		mips3.r[31] = (INT32)info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_HI:		mips3.hi = (INT32)info->i;		break;
		case CPUINFO_INT_REGISTER + MIPS3_LO:		mips3.lo = (INT32)info->i;		break;

		case CPUINFO_INT_REGISTER + MIPS3_R0LO:	mips3.r[0] = (mips3.r[0] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R1LO:	mips3.r[1] = (mips3.r[1] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R2LO:	mips3.r[2] = (mips3.r[2] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R3LO:	mips3.r[3] = (mips3.r[3] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R4LO:	mips3.r[4] = (mips3.r[4] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R5LO:	mips3.r[5] = (mips3.r[5] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R6LO:	mips3.r[6] = (mips3.r[6] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R7LO:	mips3.r[7] = (mips3.r[7] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R8LO:	mips3.r[8] = (mips3.r[8] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R9LO:	mips3.r[9] = (mips3.r[9] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R10LO:	mips3.r[10] = (mips3.r[10] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R11LO:	mips3.r[11] = (mips3.r[11] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R12LO:	mips3.r[12] = (mips3.r[12] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R13LO:	mips3.r[13] = (mips3.r[13] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R14LO:	mips3.r[14] = (mips3.r[14] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R15LO:	mips3.r[15] = (mips3.r[15] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R16LO:	mips3.r[16] = (mips3.r[16] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R17LO:	mips3.r[17] = (mips3.r[17] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R18LO:	mips3.r[18] = (mips3.r[18] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R19LO:	mips3.r[19] = (mips3.r[19] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R20LO:	mips3.r[20] = (mips3.r[20] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R21LO:	mips3.r[21] = (mips3.r[21] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R22LO:	mips3.r[22] = (mips3.r[22] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R23LO:	mips3.r[23] = (mips3.r[23] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R24LO:	mips3.r[24] = (mips3.r[24] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R25LO:	mips3.r[25] = (mips3.r[25] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R26LO:	mips3.r[26] = (mips3.r[26] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R27LO:	mips3.r[27] = (mips3.r[27] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R28LO:	mips3.r[28] = (mips3.r[28] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R29LO:	mips3.r[29] = (mips3.r[29] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R30LO:	mips3.r[30] = (mips3.r[30] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_R31LO:	mips3.r[31] = (mips3.r[31] & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_HILO:	mips3.hi = (mips3.hi & ~((UINT64)0xffffffff)) | info->i;	break;
		case CPUINFO_INT_REGISTER + MIPS3_LOLO:	mips3.lo = (mips3.lo & ~((UINT64)0xffffffff)) | info->i;	break;

		case CPUINFO_INT_REGISTER + MIPS3_R0HI:	mips3.r[0] = (mips3.r[0] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R1HI:	mips3.r[1] = (mips3.r[1] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R2HI:	mips3.r[2] = (mips3.r[2] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R3HI:	mips3.r[3] = (mips3.r[3] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R4HI:	mips3.r[4] = (mips3.r[4] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R5HI:	mips3.r[5] = (mips3.r[5] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R6HI:	mips3.r[6] = (mips3.r[6] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R7HI:	mips3.r[7] = (mips3.r[7] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R8HI:	mips3.r[8] = (mips3.r[8] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R9HI:	mips3.r[9] = (mips3.r[9] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R10HI:	mips3.r[10] = (mips3.r[10] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R11HI:	mips3.r[11] = (mips3.r[11] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R12HI:	mips3.r[12] = (mips3.r[12] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R13HI:	mips3.r[13] = (mips3.r[13] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R14HI:	mips3.r[14] = (mips3.r[14] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R15HI:	mips3.r[15] = (mips3.r[15] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R16HI:	mips3.r[16] = (mips3.r[16] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R17HI:	mips3.r[17] = (mips3.r[17] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R18HI:	mips3.r[18] = (mips3.r[18] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R19HI:	mips3.r[19] = (mips3.r[19] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R20HI:	mips3.r[20] = (mips3.r[20] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R21HI:	mips3.r[21] = (mips3.r[21] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R22HI:	mips3.r[22] = (mips3.r[22] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R23HI:	mips3.r[23] = (mips3.r[23] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R24HI:	mips3.r[24] = (mips3.r[24] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R25HI:	mips3.r[25] = (mips3.r[25] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R26HI:	mips3.r[26] = (mips3.r[26] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R27HI:	mips3.r[27] = (mips3.r[27] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R28HI:	mips3.r[28] = (mips3.r[28] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R29HI:	mips3.r[29] = (mips3.r[29] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R30HI:	mips3.r[30] = (mips3.r[30] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_R31HI:	mips3.r[31] = (mips3.r[31] & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_HIHI:	mips3.hi = (mips3.hi & 0xffffffff) | ((UINT64)info->i << 32);	break;
		case CPUINFO_INT_REGISTER + MIPS3_LOHI:	mips3.lo = (mips3.lo & 0xffffffff) | ((UINT64)info->i << 32);	break;

		/* --- the following bits of info are set as pointers to data or functions --- */
		case CPUINFO_PTR_IRQ_CALLBACK:					mips3.irq_callback = info->irqcallback;	break;
	}
}



/**************************************************************************
 * Generic get_info
 **************************************************************************/

void r4600be_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		/* --- the following bits of info are returned as 64-bit signed integers --- */
		case CPUINFO_INT_CONTEXT_SIZE:					info->i = sizeof(mips3_regs);	break;
		case CPUINFO_INT_INPUT_LINES:					info->i = 1;	break;
		case CPUINFO_INT_DEFAULT_IRQ_VECTOR:			info->i = 0;	break;
		case CPUINFO_INT_ENDIANNESS:					info->i = CPU_IS_BE;	break;
		case CPUINFO_INT_CLOCK_DIVIDER:					info->i = 1;	break;
		case CPUINFO_INT_MIN_INSTRUCTION_BYTES:			info->i = 4;	break;
		case CPUINFO_INT_MAX_INSTRUCTION_BYTES:			info->i = 4;	break;
		case CPUINFO_INT_MIN_CYCLES:					info->i = 1;	break;
		case CPUINFO_INT_MAX_CYCLES:					info->i = 40;	break;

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
		case CPUINFO_INT_REGISTER + MIPS3_PC:		info->i = mips3.pc; break;
		case CPUINFO_INT_REGISTER + MIPS3_SR:		info->i = SR; break;
		case CPUINFO_INT_REGISTER + MIPS3_EPC:		info->i = mips3.cpr[0][COP0_EPC]; break;
		case CPUINFO_INT_REGISTER + MIPS3_CAUSE:	info->i = mips3.cpr[0][COP0_Cause]; break;
		case CPUINFO_INT_REGISTER + MIPS3_COUNT:	info->i = ((activecpu_gettotalcycles64() - mips3.count_zero_time) / 2); break;
		case CPUINFO_INT_REGISTER + MIPS3_COMPARE:	info->i = mips3.cpr[0][COP0_Compare]; break;

		case CPUINFO_INT_REGISTER + MIPS3_R0:		info->i = (UINT32)mips3.r[0]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R1:		info->i = (UINT32)mips3.r[1]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R2:		info->i = (UINT32)mips3.r[2]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R3:		info->i = (UINT32)mips3.r[3]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R4:		info->i = (UINT32)mips3.r[4]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R5:		info->i = (UINT32)mips3.r[5]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R6:		info->i = (UINT32)mips3.r[6]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R7:		info->i = (UINT32)mips3.r[7]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R8:		info->i = (UINT32)mips3.r[8]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R9:		info->i = (UINT32)mips3.r[9]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R10:		info->i = (UINT32)mips3.r[10]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R11:		info->i = (UINT32)mips3.r[11]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R12:		info->i = (UINT32)mips3.r[12]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R13:		info->i = (UINT32)mips3.r[13]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R14:		info->i = (UINT32)mips3.r[14]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R15:		info->i = (UINT32)mips3.r[15]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R16:		info->i = (UINT32)mips3.r[16]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R17:		info->i = (UINT32)mips3.r[17]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R18:		info->i = (UINT32)mips3.r[18]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R19:		info->i = (UINT32)mips3.r[19]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R20:		info->i = (UINT32)mips3.r[20]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R21:		info->i = (UINT32)mips3.r[21]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R22:		info->i = (UINT32)mips3.r[22]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R23:		info->i = (UINT32)mips3.r[23]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R24:		info->i = (UINT32)mips3.r[24]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R25:		info->i = (UINT32)mips3.r[25]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R26:		info->i = (UINT32)mips3.r[26]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R27:		info->i = (UINT32)mips3.r[27]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R28:		info->i = (UINT32)mips3.r[28]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R29:		info->i = (UINT32)mips3.r[29]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R30:		info->i = (UINT32)mips3.r[30]; break;
		case CPUINFO_INT_SP:
		case CPUINFO_INT_REGISTER + MIPS3_R31:		info->i = (UINT32)mips3.r[31]; break;
		case CPUINFO_INT_REGISTER + MIPS3_HI:		info->i = (UINT32)mips3.hi; break;
		case CPUINFO_INT_REGISTER + MIPS3_LO:		info->i = (UINT32)mips3.lo; break;

		case CPUINFO_INT_REGISTER + MIPS3_R0LO:	info->i = (UINT32)mips3.r[0]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R1LO:	info->i = (UINT32)mips3.r[1]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R2LO:	info->i = (UINT32)mips3.r[2]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R3LO:	info->i = (UINT32)mips3.r[3]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R4LO:	info->i = (UINT32)mips3.r[4]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R5LO:	info->i = (UINT32)mips3.r[5]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R6LO:	info->i = (UINT32)mips3.r[6]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R7LO:	info->i = (UINT32)mips3.r[7]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R8LO:	info->i = (UINT32)mips3.r[8]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R9LO:	info->i = (UINT32)mips3.r[9]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R10LO:	info->i = (UINT32)mips3.r[10]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R11LO:	info->i = (UINT32)mips3.r[11]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R12LO:	info->i = (UINT32)mips3.r[12]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R13LO:	info->i = (UINT32)mips3.r[13]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R14LO:	info->i = (UINT32)mips3.r[14]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R15LO:	info->i = (UINT32)mips3.r[15]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R16LO:	info->i = (UINT32)mips3.r[16]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R17LO:	info->i = (UINT32)mips3.r[17]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R18LO:	info->i = (UINT32)mips3.r[18]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R19LO:	info->i = (UINT32)mips3.r[19]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R20LO:	info->i = (UINT32)mips3.r[20]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R21LO:	info->i = (UINT32)mips3.r[21]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R22LO:	info->i = (UINT32)mips3.r[22]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R23LO:	info->i = (UINT32)mips3.r[23]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R24LO:	info->i = (UINT32)mips3.r[24]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R25LO:	info->i = (UINT32)mips3.r[25]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R26LO:	info->i = (UINT32)mips3.r[26]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R27LO:	info->i = (UINT32)mips3.r[27]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R28LO:	info->i = (UINT32)mips3.r[28]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R29LO:	info->i = (UINT32)mips3.r[29]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R30LO:	info->i = (UINT32)mips3.r[30]; break;
		case CPUINFO_INT_REGISTER + MIPS3_R31LO:	info->i = (UINT32)mips3.r[31]; break;
		case CPUINFO_INT_REGISTER + MIPS3_HILO:	info->i = (UINT32)mips3.hi; break;
		case CPUINFO_INT_REGISTER + MIPS3_LOLO:	info->i = (UINT32)mips3.lo; break;

		case CPUINFO_INT_REGISTER + MIPS3_R0HI:	info->i = (UINT32)(mips3.r[0] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R1HI:	info->i = (UINT32)(mips3.r[1] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R2HI:	info->i = (UINT32)(mips3.r[2] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R3HI:	info->i = (UINT32)(mips3.r[3] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R4HI:	info->i = (UINT32)(mips3.r[4] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R5HI:	info->i = (UINT32)(mips3.r[5] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R6HI:	info->i = (UINT32)(mips3.r[6] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R7HI:	info->i = (UINT32)(mips3.r[7] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R8HI:	info->i = (UINT32)(mips3.r[8] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R9HI:	info->i = (UINT32)(mips3.r[9] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R10HI:	info->i = (UINT32)(mips3.r[10] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R11HI:	info->i = (UINT32)(mips3.r[11] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R12HI:	info->i = (UINT32)(mips3.r[12] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R13HI:	info->i = (UINT32)(mips3.r[13] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R14HI:	info->i = (UINT32)(mips3.r[14] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R15HI:	info->i = (UINT32)(mips3.r[15] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R16HI:	info->i = (UINT32)(mips3.r[16] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R17HI:	info->i = (UINT32)(mips3.r[17] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R18HI:	info->i = (UINT32)(mips3.r[18] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R19HI:	info->i = (UINT32)(mips3.r[19] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R20HI:	info->i = (UINT32)(mips3.r[20] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R21HI:	info->i = (UINT32)(mips3.r[21] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R22HI:	info->i = (UINT32)(mips3.r[22] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R23HI:	info->i = (UINT32)(mips3.r[23] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R24HI:	info->i = (UINT32)(mips3.r[24] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R25HI:	info->i = (UINT32)(mips3.r[25] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R26HI:	info->i = (UINT32)(mips3.r[26] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R27HI:	info->i = (UINT32)(mips3.r[27] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R28HI:	info->i = (UINT32)(mips3.r[28] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R29HI:	info->i = (UINT32)(mips3.r[29] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R30HI:	info->i = (UINT32)(mips3.r[30] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_R31HI:	info->i = (UINT32)(mips3.r[31] >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_HIHI:	info->i = (UINT32)(mips3.hi >> 32); break;
		case CPUINFO_INT_REGISTER + MIPS3_LOHI:	info->i = (UINT32)(mips3.lo >> 32); break;

		case CPUINFO_INT_PREVIOUSPC: info->i = mips3.ppc; break;

		/* --- the following bits of info are returned as pointers to data or functions --- */
		case CPUINFO_PTR_SET_INFO:						info->setinfo = r4600be_set_info;	break;
		case CPUINFO_PTR_GET_CONTEXT:					info->getcontext = mips3_get_context;	break;
		case CPUINFO_PTR_SET_CONTEXT:					info->setcontext = mips3_set_context;	break;
		case CPUINFO_PTR_INIT:							info->init = mips3_init;	break;
		case CPUINFO_PTR_RESET:							info->reset = r4600be_reset;	break;
		case CPUINFO_PTR_EXIT:							info->exit = mips3_exit;	break;
		case CPUINFO_PTR_EXECUTE:						info->execute = mips3_execute;	break;
		case CPUINFO_PTR_BURN:							info->burn = NULL;	break;
		case CPUINFO_PTR_DISASSEMBLE:					info->disassemble = mips3_dasm;	break;
		case CPUINFO_PTR_IRQ_CALLBACK:					info->irqcallback = mips3.irq_callback;	break;
		case CPUINFO_PTR_INSTRUCTION_COUNTER:			info->icount = &mips3_icount;	break;

		/* --- the following bits of info are returned as NULL-terminated strings --- */
		case CPUINFO_STR_NAME: strcpy(info->s = cpuintrf_temp_str(), "R4600"); break;
		case CPUINFO_STR_CORE_FAMILY: strcpy(info->s = cpuintrf_temp_str(), mips3.bigendian ? "MIPS R4600 (big-endian)" : "MIPS R4600 (little-endian)"); break;
		case CPUINFO_STR_REGISTER + MIPS3_PC:  	sprintf(info->s = cpuintrf_temp_str(), "PC: %08X", mips3.pc); break;
		case CPUINFO_STR_REGISTER + MIPS3_SR:  	sprintf(info->s = cpuintrf_temp_str(), "SR: %08X", (UINT32)mips3.cpr[0][COP0_Status]); break;
		case CPUINFO_STR_REGISTER + MIPS3_EPC:  	sprintf(info->s = cpuintrf_temp_str(), "EPC:%08X", (UINT32)mips3.cpr[0][COP0_EPC]); break;
		case CPUINFO_STR_REGISTER + MIPS3_CAUSE: 	sprintf(info->s = cpuintrf_temp_str(), "Cause:%08X", (UINT32)mips3.cpr[0][COP0_Cause]); break;
		case CPUINFO_STR_REGISTER + MIPS3_COUNT: 	sprintf(info->s = cpuintrf_temp_str(), "Count:%08X", (UINT32)((activecpu_gettotalcycles64() - mips3.count_zero_time) / 2)); break;
		case CPUINFO_STR_REGISTER + MIPS3_COMPARE:sprintf(info->s = cpuintrf_temp_str(), "Compare:%08X", (UINT32)mips3.cpr[0][COP0_Compare]); break;

		case CPUINFO_STR_REGISTER + MIPS3_R0:		sprintf(info->s = cpuintrf_temp_str(), "R0: %08X%08X", (UINT32)(mips3.r[0] >> 32), (UINT32)mips3.r[0]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R1:		sprintf(info->s = cpuintrf_temp_str(), "R1: %08X%08X", (UINT32)(mips3.r[1] >> 32), (UINT32)mips3.r[1]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R2:		sprintf(info->s = cpuintrf_temp_str(), "R2: %08X%08X", (UINT32)(mips3.r[2] >> 32), (UINT32)mips3.r[2]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R3:		sprintf(info->s = cpuintrf_temp_str(), "R3: %08X%08X", (UINT32)(mips3.r[3] >> 32), (UINT32)mips3.r[3]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R4:		sprintf(info->s = cpuintrf_temp_str(), "R4: %08X%08X", (UINT32)(mips3.r[4] >> 32), (UINT32)mips3.r[4]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R5:		sprintf(info->s = cpuintrf_temp_str(), "R5: %08X%08X", (UINT32)(mips3.r[5] >> 32), (UINT32)mips3.r[5]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R6:		sprintf(info->s = cpuintrf_temp_str(), "R6: %08X%08X", (UINT32)(mips3.r[6] >> 32), (UINT32)mips3.r[6]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R7:		sprintf(info->s = cpuintrf_temp_str(), "R7: %08X%08X", (UINT32)(mips3.r[7] >> 32), (UINT32)mips3.r[7]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R8:		sprintf(info->s = cpuintrf_temp_str(), "R8: %08X%08X", (UINT32)(mips3.r[8] >> 32), (UINT32)mips3.r[8]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R9:		sprintf(info->s = cpuintrf_temp_str(), "R9: %08X%08X", (UINT32)(mips3.r[9] >> 32), (UINT32)mips3.r[9]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R10:	sprintf(info->s = cpuintrf_temp_str(), "R10:%08X%08X", (UINT32)(mips3.r[10] >> 32), (UINT32)mips3.r[10]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R11:	sprintf(info->s = cpuintrf_temp_str(), "R11:%08X%08X", (UINT32)(mips3.r[11] >> 32), (UINT32)mips3.r[11]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R12:	sprintf(info->s = cpuintrf_temp_str(), "R12:%08X%08X", (UINT32)(mips3.r[12] >> 32), (UINT32)mips3.r[12]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R13:	sprintf(info->s = cpuintrf_temp_str(), "R13:%08X%08X", (UINT32)(mips3.r[13] >> 32), (UINT32)mips3.r[13]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R14:	sprintf(info->s = cpuintrf_temp_str(), "R14:%08X%08X", (UINT32)(mips3.r[14] >> 32), (UINT32)mips3.r[14]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R15:	sprintf(info->s = cpuintrf_temp_str(), "R15:%08X%08X", (UINT32)(mips3.r[15] >> 32), (UINT32)mips3.r[15]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R16:	sprintf(info->s = cpuintrf_temp_str(), "R16:%08X%08X", (UINT32)(mips3.r[16] >> 32), (UINT32)mips3.r[16]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R17:	sprintf(info->s = cpuintrf_temp_str(), "R17:%08X%08X", (UINT32)(mips3.r[17] >> 32), (UINT32)mips3.r[17]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R18:	sprintf(info->s = cpuintrf_temp_str(), "R18:%08X%08X", (UINT32)(mips3.r[18] >> 32), (UINT32)mips3.r[18]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R19:	sprintf(info->s = cpuintrf_temp_str(), "R19:%08X%08X", (UINT32)(mips3.r[19] >> 32), (UINT32)mips3.r[19]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R20:	sprintf(info->s = cpuintrf_temp_str(), "R20:%08X%08X", (UINT32)(mips3.r[20] >> 32), (UINT32)mips3.r[20]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R21:	sprintf(info->s = cpuintrf_temp_str(), "R21:%08X%08X", (UINT32)(mips3.r[21] >> 32), (UINT32)mips3.r[21]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R22:	sprintf(info->s = cpuintrf_temp_str(), "R22:%08X%08X", (UINT32)(mips3.r[22] >> 32), (UINT32)mips3.r[22]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R23:	sprintf(info->s = cpuintrf_temp_str(), "R23:%08X%08X", (UINT32)(mips3.r[23] >> 32), (UINT32)mips3.r[23]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R24:	sprintf(info->s = cpuintrf_temp_str(), "R24:%08X%08X", (UINT32)(mips3.r[24] >> 32), (UINT32)mips3.r[24]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R25:	sprintf(info->s = cpuintrf_temp_str(), "R25:%08X%08X", (UINT32)(mips3.r[25] >> 32), (UINT32)mips3.r[25]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R26:	sprintf(info->s = cpuintrf_temp_str(), "R26:%08X%08X", (UINT32)(mips3.r[26] >> 32), (UINT32)mips3.r[26]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R27:	sprintf(info->s = cpuintrf_temp_str(), "R27:%08X%08X", (UINT32)(mips3.r[27] >> 32), (UINT32)mips3.r[27]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R28:	sprintf(info->s = cpuintrf_temp_str(), "R28:%08X%08X", (UINT32)(mips3.r[28] >> 32), (UINT32)mips3.r[28]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R29:	sprintf(info->s = cpuintrf_temp_str(), "R29:%08X%08X", (UINT32)(mips3.r[29] >> 32), (UINT32)mips3.r[29]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R30:	sprintf(info->s = cpuintrf_temp_str(), "R30:%08X%08X", (UINT32)(mips3.r[30] >> 32), (UINT32)mips3.r[30]); break;
		case CPUINFO_STR_REGISTER + MIPS3_R31:	sprintf(info->s = cpuintrf_temp_str(), "R31:%08X%08X", (UINT32)(mips3.r[31] >> 32), (UINT32)mips3.r[31]); break;
		case CPUINFO_STR_REGISTER + MIPS3_HI:		sprintf(info->s = cpuintrf_temp_str(), "HI: %08X%08X", (UINT32)(mips3.hi >> 32), (UINT32)mips3.hi); break;
		case CPUINFO_STR_REGISTER + MIPS3_LO:		sprintf(info->s = cpuintrf_temp_str(), "LO: %08X%08X", (UINT32)(mips3.lo >> 32), (UINT32)mips3.lo); break;

		case CPUINFO_STR_CORE_VERSION: strcpy(info->s = cpuintrf_temp_str(), "1.0"); break;
		case CPUINFO_STR_CORE_FILE: strcpy(info->s = cpuintrf_temp_str(), __FILE__); break;
		case CPUINFO_STR_CORE_CREDITS: strcpy(info->s = cpuintrf_temp_str(), "Copyright (C) Aaron Giles 2000-2002"); break;
		case CPUINFO_STR_REGISTER + 10000: strcpy(info->s = cpuintrf_temp_str(), "         "); break;
    
	}
}
/**************************************************************************
 * CPU-specific get_info
 **************************************************************************/

void r4600le_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		case CPUINFO_INT_ENDIANNESS:	info->i = CPU_IS_LE;	break;
		case CPUINFO_PTR_RESET:	info->reset = r4600le_reset;	break;

		default:
			r4600be_get_info(state, info);
			break;
	}
}
#endif
#if (HAS_R5000)
/**************************************************************************
 * CPU-specific get_info
 **************************************************************************/

void r5000be_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		case CPUINFO_STR_CORE_FAMILY:	strcpy(info->s = cpuintrf_temp_str(), mips3.bigendian ? "MIPS R5000 (big-endian)" : "MIPS R5000 (little-endian)");	break;
		case CPUINFO_PTR_RESET:	info->reset = r5000be_reset;	break;
		case CPUINFO_STR_NAME:	strcpy(info->s = cpuintrf_temp_str(), "R5000");	break;

		default:
			r4600be_get_info(state, info);
			break;
	}
}
/**************************************************************************
 * CPU-specific get_info
 **************************************************************************/

void r5000le_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		case CPUINFO_STR_CORE_FAMILY:	strcpy(info->s = cpuintrf_temp_str(), mips3.bigendian ? "MIPS R5000 (big-endian)" : "MIPS R5000 (little-endian)");	break;
		case CPUINFO_INT_ENDIANNESS:	info->i = CPU_IS_LE;	break;
		case CPUINFO_PTR_RESET:	info->reset = r5000le_reset;	break;
		case CPUINFO_STR_NAME:	strcpy(info->s = cpuintrf_temp_str(), "R5000");	break;

		default:
			r4600be_get_info(state, info);
			break;
	}
}
#endif
