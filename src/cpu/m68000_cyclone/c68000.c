#include "c68000.h"
#include "driver.h"
#include "cpuintrf.h"
#include "memory.h"
#include "cpu/m68000/m68000.h"

void m68k_set_reset_instr_callback(void (*callback)(void));


Cyclone_Regs cyclone;

static unsigned int MyCheckPc(unsigned int pc)
{
  	pc = (pc-cyclone.regs.membase) & 0xffffff; /* Get the real program counter */
	change_pc(pc);
	cyclone.regs.membase=(unsigned int)opcode_base;
  	return cyclone.regs.membase+pc; /* New program counter */
}

static void update_irq_line(void)
{
	if (cyclone.pending_interrupts & 0xff000000)
	{
		int level, mask = 0x80000000;
		for (level = 7; level; level--, mask >>= 1)
			if (cyclone.pending_interrupts & mask)
				break;
		cyclone.regs.irq = level;
	}
	else
	{
		cyclone.regs.irq = 0;
	}
}

static int MyIrqCallback(int irq)
{
	cyclone.pending_interrupts &= ~(1 << (24 + irq));
	if (cyclone.MAMEIrqCallback)
		cyclone.MAMEIrqCallback(irq);
	update_irq_line();
	return CYCLONE_INT_ACK_AUTOVECTOR;
}

static void cyclone_Cause_Interrupt(int level)
{
	if (level >= 1 && level <= 7)
		cyclone.pending_interrupts |= 1 << (24 + level);
	update_irq_line();
}

static void cyclone_Clear_Interrupt (int level)
{
	if (level >= 1 && level <= 7)
		cyclone.pending_interrupts &= ~(1 << (24 + level));
	update_irq_line();
}

static void cyclone_init(void)
{
   	CycloneInit();
}

static void cyclone_reset(void *param)
{
	memset(&cyclone, 0,sizeof(Cyclone_Regs));
	cyclone.regs.checkpc=MyCheckPc;
	cyclone.regs.read8  = (unsigned int (*)(unsigned int)) program_read_byte_16be;
	cyclone.regs.read16 = (unsigned int (*)(unsigned int)) program_read_word_16be;
	cyclone.regs.read32 = (unsigned int (*)(unsigned int)) program_read_dword_on_16be;
	cyclone.regs.write8 = (void (*)(unsigned int, unsigned char)) program_write_byte_16be;
	cyclone.regs.write16= (void (*)(unsigned int, unsigned short)) program_write_word_16be;
	cyclone.regs.write32= (void (*)(unsigned int, unsigned int)) program_write_dword_on_16be;
	cyclone.regs.fetch8  = (unsigned int (*)(unsigned int)) program_read_byte_16be;
	cyclone.regs.fetch16 = (unsigned int (*)(unsigned int)) program_read_word_16be;
	cyclone.regs.fetch32 = (unsigned int (*)(unsigned int)) program_read_dword_on_16be;
	cyclone.regs.IrqCallback=MyIrqCallback; /* 0 */
  	cyclone.regs.srh=0x27; /* Set supervisor mode */
  	cyclone.regs.a[7]=cyclone.regs.read32(0); /* Get Stack Pointer */
  	cyclone.regs.membase=0;
  	cyclone.regs.pc=cyclone.regs.checkpc(cyclone.regs.read32(4)); /* Get Program Counter */
	cyclone.regs.state_flags = 0; /* not stopped or tracing */
   	cyclone.pending_interrupts = 0;
	CycloneReset(&cyclone.regs);
}

unsigned int cyclone_get_pc(void)
{
	return (cyclone.regs.pc - cyclone.regs.membase) & 0xffffff;
}

static void cyclone_set_context(void *src)
{
	if (src)
	{
		memcpy(&cyclone,src,sizeof(Cyclone_Regs));
	}
	update_irq_line();
}

static void cyclone_get_context(void *dst)
{
	if (dst)
	{
		memcpy(dst,&cyclone,sizeof(Cyclone_Regs));
	}

}

static int cyclone_execute(int cycles)
{
	cyclone.regs.cycles = cycles;
	CycloneRun(&cyclone.regs);
   	return (cycles - cyclone.regs.cycles);
}

static void cyclone_exit(void)
{
}

void cyclone_set_pc(unsigned val)
{
	cyclone.regs.pc=MyCheckPc(val);
}
unsigned cyclone_get_sp(void)
{
	return cyclone.regs.a[7];
}

void cyclone_set_sp(unsigned val)
{
	cyclone.regs.a[7] = val;
}

static void cyclone_set_irq_line(int irqline, int state)
{
	if (irqline == INPUT_LINE_NMI)
		irqline = 7;
	switch(state)
	{
		case CLEAR_LINE:
			cyclone_Clear_Interrupt(irqline);
			return;
		case ASSERT_LINE:
			cyclone_Cause_Interrupt(irqline);
			return;
		default:
			cyclone_Cause_Interrupt(irqline);
			return;
	}
}

static offs_t cyclone_dasm(char *buffer, offs_t pc)
{
	change_pc(pc);
	sprintf(buffer, "$%04X", cpu_readop16(pc) );
	return 2;
}

/**************************************************************************
 * Generic set_info
 **************************************************************************/

static void cyclone_set_info(UINT32 state, union cpuinfo *info)
{
	if (state >= CPUINFO_INT_INPUT_STATE && state <= CPUINFO_INT_INPUT_STATE_LAST)
	{
		cyclone_set_irq_line(state - CPUINFO_INT_INPUT_STATE, info->i);
		return;
	}
	switch (state)
	{
		/* --- the following bits of info are set as 64-bit signed integers --- */
		case CPUINFO_INT_REGISTER + M68K_PC: cyclone_set_pc(info->i); break;
		case CPUINFO_INT_REGISTER + M68K_SP: cyclone_set_sp(info->i); break;
		case CPUINFO_INT_REGISTER + M68K_ISP: cyclone.regs.osp = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_USP: cyclone.regs.osp = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_SR: CycloneSetSr (&cyclone.regs,info->i); break;
		case CPUINFO_INT_REGISTER + M68K_D0: cyclone.regs.d[0] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_D1: cyclone.regs.d[1] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_D2: cyclone.regs.d[2] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_D3: cyclone.regs.d[3] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_D4: cyclone.regs.d[4] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_D5: cyclone.regs.d[5] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_D6: cyclone.regs.d[6] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_D7: cyclone.regs.d[7] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_A0: cyclone.regs.a[0] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_A1: cyclone.regs.a[1] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_A2: cyclone.regs.a[2] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_A3: cyclone.regs.a[3] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_A4: cyclone.regs.a[4] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_A5: cyclone.regs.a[5] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_A6: cyclone.regs.a[6] = info->i; break;
		case CPUINFO_INT_REGISTER + M68K_A7: cyclone.regs.a[7] = info->i; break;

		/* --- the following bits of info are set as pointers to data or functions --- */
		case CPUINFO_PTR_IRQ_CALLBACK:					cyclone.MAMEIrqCallback = info->irqcallback;	break;
		case CPUINFO_PTR_M68K_RESET_CALLBACK:		m68k_set_reset_instr_callback(info->f);	break;
	}
}



/**************************************************************************
 * Generic get_info
 **************************************************************************/

void cyclone_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		/* --- the following bits of info are returned as 64-bit signed integers --- */
		case CPUINFO_INT_CONTEXT_SIZE:					info->i = sizeof(Cyclone_Regs);	break;
		case CPUINFO_INT_INPUT_LINES:					info->i = 8;	break;
		case CPUINFO_INT_DEFAULT_IRQ_VECTOR:			info->i = -1;	break;
		case CPUINFO_INT_ENDIANNESS:					info->i = CPU_IS_BE;	break;
		case CPUINFO_INT_CLOCK_DIVIDER:					info->i = 1;	break;
		case CPUINFO_INT_MIN_INSTRUCTION_BYTES:			info->i = 2;	break;
		case CPUINFO_INT_MAX_INSTRUCTION_BYTES:			info->i = 10;	break;
		case CPUINFO_INT_MIN_CYCLES:					info->i = 4;	break;
		case CPUINFO_INT_MAX_CYCLES:					info->i = 158;	break;

		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_PROGRAM:	info->i = 16;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_PROGRAM:	info->i = 24;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_PROGRAM:	info->i = 0;	break;
		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_IO:		info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_IO:		info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_IO:		info->i = 0;	break;

		case CPUINFO_INT_REGISTER + M68K_PC: info->i = cyclone_get_pc(); break;
		case CPUINFO_INT_REGISTER + M68K_SP: info->i = cyclone_get_sp(); break;
		case CPUINFO_INT_REGISTER + M68K_ISP: info->i = cyclone.regs.osp; break;
		case CPUINFO_INT_REGISTER + M68K_USP: info->i = cyclone.regs.osp; break;
		case CPUINFO_INT_REGISTER + M68K_SR: info->i = CycloneGetSr(&cyclone.regs); break;
		case CPUINFO_INT_REGISTER + M68K_D0: info->i = cyclone.regs.d[0]; break;
		case CPUINFO_INT_REGISTER + M68K_D1: info->i = cyclone.regs.d[1]; break;
		case CPUINFO_INT_REGISTER + M68K_D2: info->i = cyclone.regs.d[2]; break;
		case CPUINFO_INT_REGISTER + M68K_D3: info->i = cyclone.regs.d[3]; break;
		case CPUINFO_INT_REGISTER + M68K_D4: info->i = cyclone.regs.d[4]; break;
		case CPUINFO_INT_REGISTER + M68K_D5: info->i = cyclone.regs.d[5]; break;
		case CPUINFO_INT_REGISTER + M68K_D6: info->i = cyclone.regs.d[6]; break;
		case CPUINFO_INT_REGISTER + M68K_D7: info->i = cyclone.regs.d[7]; break;
		case CPUINFO_INT_REGISTER + M68K_A0: info->i = cyclone.regs.a[0]; break;
		case CPUINFO_INT_REGISTER + M68K_A1: info->i = cyclone.regs.a[1]; break;
		case CPUINFO_INT_REGISTER + M68K_A2: info->i = cyclone.regs.a[2]; break;
		case CPUINFO_INT_REGISTER + M68K_A3: info->i = cyclone.regs.a[3]; break;
		case CPUINFO_INT_REGISTER + M68K_A4: info->i = cyclone.regs.a[4]; break;
		case CPUINFO_INT_REGISTER + M68K_A5: info->i = cyclone.regs.a[5]; break;
		case CPUINFO_INT_REGISTER + M68K_A6: info->i = cyclone.regs.a[6]; break;
		case CPUINFO_INT_REGISTER + M68K_A7: info->i = cyclone.regs.a[7]; break;
		case CPUINFO_INT_PREVIOUSPC: info->i = (cyclone.regs.prev_pc - cyclone.regs.membase - 2) & 0xffffff; break;

		/* --- the following bits of info are returned as pointers to data or functions --- */
		case CPUINFO_PTR_SET_INFO:						info->setinfo = cyclone_set_info;	break;
		case CPUINFO_PTR_GET_CONTEXT:					info->getcontext = cyclone_get_context;	break;
		case CPUINFO_PTR_SET_CONTEXT:					info->setcontext = cyclone_set_context;	break;
		case CPUINFO_PTR_INIT:							info->init = cyclone_init;	break;
		case CPUINFO_PTR_RESET:							info->reset = cyclone_reset;	break;
		case CPUINFO_PTR_EXIT:							info->exit = cyclone_exit;	break;
		case CPUINFO_PTR_EXECUTE:						info->execute = cyclone_execute;	break;
		case CPUINFO_PTR_BURN:							info->burn = NULL;	break;
		case CPUINFO_PTR_DISASSEMBLE:					info->disassemble = cyclone_dasm;	break;
		case CPUINFO_PTR_IRQ_CALLBACK:					info->irqcallback = cyclone.MAMEIrqCallback;	break;
		case CPUINFO_PTR_INSTRUCTION_COUNTER:			info->icount = &cyclone_ICount;	break;

		/* --- the following bits of info are returned as NULL-terminated strings --- */
		case CPUINFO_STR_NAME: strcpy(info->s = cpuintrf_temp_str(), "Cyclone 68000"); break;
		case CPUINFO_STR_CORE_FAMILY: strcpy(info->s = cpuintrf_temp_str(), "Motorola 68K"); break;
		case CPUINFO_STR_CORE_VERSION: strcpy(info->s = cpuintrf_temp_str(), "v0.0099"); break;
		case CPUINFO_STR_CORE_FILE: strcpy(info->s = cpuintrf_temp_str(), __FILE__); break;
		case CPUINFO_STR_CORE_CREDITS: strcpy(info->s = cpuintrf_temp_str(), "Copyright Copyright 2004-2007 Dave, Reesy and Notaz. All rights reserved"); break;
	
	}
}
