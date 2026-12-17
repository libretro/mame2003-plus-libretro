#include "driver.h"
#include "cpuintrf.h"
#include "state.h"
#include "drz80_z80.h"
#include "drz80.h"

drz80_regs DRZ80;

#define INT_IRQ 0x01
#define NMI_IRQ 0x02

#ifdef __cplusplus
extern "C" {
#endif
void Interrupt(void)
{
	if (DRZ80.regs.Z80_IRQ&NMI_IRQ)
	{
		DRZ80.previouspc=0xffffffff;
	}
	else if ((DRZ80.irq_state!=CLEAR_LINE) && (DRZ80.regs.Z80IF&1))
	{
		DRZ80.previouspc=0xffffffff;
		DRZ80.regs.Z80_IRQ=DRZ80.regs.Z80_IRQ|INT_IRQ;
		DRZ80.regs.z80irqvector=(*DRZ80.MAMEIrqCallback)(0);
	}
}
#ifdef __cplusplus
} /* End of extern "C" */
#endif

static unsigned int drz80_rebasePC(unsigned short address)
{
	change_pc(address);
	DRZ80.regs.Z80PC_BASE = (unsigned int) opcode_base;
	DRZ80.regs.Z80PC = DRZ80.regs.Z80PC_BASE + address;
	return (DRZ80.regs.Z80PC);
}

static unsigned int drz80_rebaseSP(unsigned short address)
{
	change_pc(address);	
	DRZ80.regs.Z80SP_BASE=(unsigned int) opcode_base;
	DRZ80.regs.Z80SP=DRZ80.regs.Z80SP_BASE + address;
	return (DRZ80.regs.Z80SP);
}

static void drz80_irq_callback(void)
{
	if (DRZ80.regs.Z80_IRQ&NMI_IRQ)
		DRZ80.regs.Z80_IRQ=DRZ80.regs.Z80_IRQ&(~NMI_IRQ);
	else
		DRZ80.regs.Z80_IRQ=DRZ80.regs.Z80_IRQ&(~INT_IRQ);
	DRZ80.previouspc=0;
}

static unsigned char drz80_read8(unsigned short Addr)
{
	return ((program_read_byte_8(Addr))&0xff);
}

static unsigned short drz80_read16(unsigned short Addr)
{
	return (((program_read_byte_8(Addr))&0xff)|((program_read_byte_8(Addr+1)&0xff)<<8));
}

static void drz80_write8(unsigned char Value,unsigned short Addr)
{
	program_write_byte_8(Addr,Value);
}

static void drz80_write16(unsigned short Value,unsigned short Addr)
{
	program_write_byte_8(Addr,(unsigned char)Value&0xff);
	program_write_byte_8(Addr+1,((unsigned char)(Value>>8))&0xff);
}

static unsigned char drz80_in(unsigned short Addr)
{
	return ((io_read_byte_8(Addr))&0xff);
}

static void drz80_out(unsigned short Addr,unsigned char Value)
{
	io_write_byte_8(Addr,Value);
}

static void drz80_init(void)
{

}

static void drz80_reset(void *param)
{
	memset (&DRZ80, 0, sizeof(drz80_regs));
  	DRZ80.regs.z80_rebasePC=drz80_rebasePC;
  	DRZ80.regs.z80_rebaseSP=drz80_rebaseSP;
  	DRZ80.regs.z80_read8   =drz80_read8;
  	DRZ80.regs.z80_read16  =drz80_read16;
  	DRZ80.regs.z80_write8  =drz80_write8;
  	DRZ80.regs.z80_write16 =drz80_write16;
  	DRZ80.regs.z80_in      =drz80_in;
  	DRZ80.regs.z80_out     =drz80_out;
  	DRZ80.regs.z80_irq_callback=drz80_irq_callback;
  	DRZ80.regs.Z80IX = 0xffff<<16;
  	DRZ80.regs.Z80IY = 0xffff<<16;
  	DRZ80.regs.Z80F = (1<<2); /* set ZFlag */
  	DRZ80.nmi_state=CLEAR_LINE;
  	DRZ80.irq_state=CLEAR_LINE;
	/*DRZ80.MAMEIrqCallback=NULL;*/
	DRZ80.previouspc=0;
  	DRZ80.regs.Z80SP=DRZ80.regs.z80_rebaseSP(0xf000);
  	DRZ80.regs.Z80PC=DRZ80.regs.z80_rebasePC(0);
}

static void drz80_exit(void)
{
}

static int drz80_execute(int cycles)
{
	DRZ80.regs.cycles = cycles;
	DrZ80Run(&DRZ80.regs, cycles);
	change_pc(DRZ80.regs.Z80PC - DRZ80.regs.Z80PC_BASE);
	return (cycles-DRZ80.regs.cycles);
}

void drz80_burn(int cycles)
{
	if( cycles > 0 )
	{
		/* NOP takes 4 cycles per instruction */
		int n = (cycles + 3) / 4;
		//DRZ80.regs.Z80R += n;
		DRZ80.regs.cycles -= 4 * n;
	}
}

static void drz80_get_context(void *dst)
{
	if (dst)
		memcpy (dst,&DRZ80,sizeof (drz80_regs));
}

static void drz80_set_context(void *src)
{
	if (src)
		memcpy (&DRZ80, src, sizeof (drz80_regs));
	change_pc(DRZ80.regs.Z80PC - DRZ80.regs.Z80PC_BASE);
}

unsigned drz80_get_pc (void)
{
    	return (DRZ80.regs.Z80PC - DRZ80.regs.Z80PC_BASE);
}

void drz80_set_pc (unsigned val)
{
	DRZ80.regs.Z80PC=drz80_rebasePC(val);
}

unsigned drz80_get_sp (void)
{
    	return (DRZ80.regs.Z80SP - DRZ80.regs.Z80SP_BASE);
}

void drz80_set_sp (unsigned val)
{
	DRZ80.regs.Z80SP=drz80_rebaseSP(val);
}

enum {
	Z80_PC=1, Z80_SP, Z80_AF, Z80_BC, Z80_DE, Z80_HL,
	Z80_IX, Z80_IY,	Z80_AF2, Z80_BC2, Z80_DE2, Z80_HL2,
	Z80_R, Z80_I, Z80_IM, Z80_IFF1, Z80_IFF2, Z80_HALT,
	Z80_NMI_STATE, Z80_IRQ_STATE, Z80_DC0, Z80_DC1, Z80_DC2, Z80_DC3
};

static void drz80_set_irq_line(int irqline, int state)
{
	if(irqline == INPUT_LINE_NMI){
		DRZ80.nmi_state=state;
		if (state!=CLEAR_LINE)
			DRZ80.regs.Z80_IRQ=DRZ80.regs.Z80_IRQ|NMI_IRQ;
	} else {
		DRZ80.irq_state=state;
	}
}

void drz80_state_save(void *file)
{
}

void drz80_state_load(void *file)
{
}

static offs_t drz80_dasm(char *buffer, offs_t pc)
{
	sprintf( buffer, "$%02X", cpu_readop(pc) );
	return 1;
}

/**************************************************************************
 * Generic set_info
 **************************************************************************/

static void drz80_set_info(UINT32 state, union cpuinfo *info)
{
	if (state >= CPUINFO_INT_INPUT_STATE && state <= CPUINFO_INT_INPUT_STATE_LAST)
	{
		drz80_set_irq_line(state - CPUINFO_INT_INPUT_STATE, info->i);
		return;
	}
	switch (state)
	{
		/* --- the following bits of info are set as 64-bit signed integers --- */
		case CPUINFO_INT_REGISTER + Z80_PC: drz80_set_pc(info->i); break;
		case CPUINFO_INT_REGISTER + Z80_SP: drz80_set_sp(info->i); break;
		case CPUINFO_INT_REGISTER + Z80_AF: DRZ80.regs.Z80A=((info->i&0xff00)<<16); DRZ80.regs.Z80F=((info->i&0x00ff)<<24); break;
		case CPUINFO_INT_REGISTER + Z80_BC: DRZ80.regs.Z80BC=(info->i<<16); break;
		case CPUINFO_INT_REGISTER + Z80_DE: DRZ80.regs.Z80DE=(info->i<<16); break;
		case CPUINFO_INT_REGISTER + Z80_HL: DRZ80.regs.Z80HL=(info->i<<16); break;
		case CPUINFO_INT_REGISTER + Z80_IX: DRZ80.regs.Z80IX=(info->i<<16); break;
		case CPUINFO_INT_REGISTER + Z80_IY: DRZ80.regs.Z80IY=(info->i<<16); break;
        case CPUINFO_INT_REGISTER + Z80_R: DRZ80.regs.Z80R=info->i; break; /*???*/
		case CPUINFO_INT_REGISTER + Z80_I: DRZ80.regs.Z80I = info->i; break;
		case CPUINFO_INT_REGISTER + Z80_AF2: DRZ80.regs.Z80A2=((info->i&0xff00)<<16); DRZ80.regs.Z80F2=((info->i&0x00ff)<<24); break;
		case CPUINFO_INT_REGISTER + Z80_BC2: DRZ80.regs.Z80BC2=(info->i<<16); break;
		case CPUINFO_INT_REGISTER + Z80_DE2: DRZ80.regs.Z80DE2=(info->i<<16); break;
		case CPUINFO_INT_REGISTER + Z80_HL2: DRZ80.regs.Z80HL2=(info->i<<16); break;
		case CPUINFO_INT_REGISTER + Z80_IM: DRZ80.regs.Z80IM = info->i; break;
		case CPUINFO_INT_REGISTER + Z80_IFF1: DRZ80.regs.Z80IF=(DRZ80.regs.Z80IF)&(~(info->i==0)); break;
		case CPUINFO_INT_REGISTER + Z80_IFF2: DRZ80.regs.Z80IF=(DRZ80.regs.Z80IF)&(~((info->i==0)<<1)); break;
		case CPUINFO_INT_REGISTER + Z80_HALT: DRZ80.regs.Z80IF=(DRZ80.regs.Z80IF)&(~((info->i==0)<<2)); break;
		case CPUINFO_INT_REGISTER + Z80_NMI_STATE: drz80_set_irq_line(INPUT_LINE_NMI,info->i); break;
		case CPUINFO_INT_REGISTER + Z80_IRQ_STATE: drz80_set_irq_line(0,info->i); break;
		case CPUINFO_INT_REGISTER + Z80_DC0: break; /* daisy chain */
		case CPUINFO_INT_REGISTER + Z80_DC1: break; /* daisy chain */
		case CPUINFO_INT_REGISTER + Z80_DC2: break; /* daisy chain */
		case CPUINFO_INT_REGISTER + Z80_DC3: break; /* daisy chain */

		/* --- the following bits of info are set as pointers to data or functions --- */
		case CPUINFO_PTR_IRQ_CALLBACK:					DRZ80.MAMEIrqCallback = info->irqcallback;	break;
	}
}



/**************************************************************************
 * Generic get_info
 **************************************************************************/

void drz80_get_info(UINT32 state, union cpuinfo *info)
{
	switch (state)
	{
		/* --- the following bits of info are returned as 64-bit signed integers --- */
		case CPUINFO_INT_CONTEXT_SIZE:					info->i = sizeof(drz80_regs);	break;
		case CPUINFO_INT_INPUT_LINES:					info->i = 1;	break;
		case CPUINFO_INT_DEFAULT_IRQ_VECTOR:			info->i = 255;	break;
		case CPUINFO_INT_ENDIANNESS:					info->i = CPU_IS_LE;	break;
		case CPUINFO_INT_CLOCK_DIVIDER:					info->i = 1;	break;
		case CPUINFO_INT_MIN_INSTRUCTION_BYTES:			info->i = 1;	break;
		case CPUINFO_INT_MAX_INSTRUCTION_BYTES:			info->i = 4;	break;
		case CPUINFO_INT_MIN_CYCLES:					info->i = 1;	break;
		case CPUINFO_INT_MAX_CYCLES:					info->i = 23;	break;

		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_PROGRAM:	info->i = 8;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_PROGRAM:	info->i = 16;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_PROGRAM:	info->i = 0;	break;
		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_DATA:	info->i = 0;	break;
		case CPUINFO_INT_DATABUS_WIDTH + ADDRESS_SPACE_IO:		info->i = 8;	break;
		case CPUINFO_INT_ADDRBUS_WIDTH + ADDRESS_SPACE_IO:		info->i = 16;	break;
		case CPUINFO_INT_ADDRBUS_SHIFT + ADDRESS_SPACE_IO:		info->i = 0;	break;

		case CPUINFO_INT_REGISTER + Z80_PC: info->i = drz80_get_pc(); break;
		case CPUINFO_INT_REGISTER + Z80_SP: info->i = drz80_get_sp(); break;
		case CPUINFO_INT_REGISTER + Z80_AF: info->i = ((DRZ80.regs.Z80A>>16) | (DRZ80.regs.Z80F>>24)); break;
		case CPUINFO_INT_REGISTER + Z80_BC: info->i = (DRZ80.regs.Z80BC>>16); break;
		case CPUINFO_INT_REGISTER + Z80_DE: info->i = (DRZ80.regs.Z80DE>>16); break;
		case CPUINFO_INT_REGISTER + Z80_HL: info->i = (DRZ80.regs.Z80HL>>16); break;
		case CPUINFO_INT_REGISTER + Z80_IX: info->i = (DRZ80.regs.Z80IX>>16); break;
		case CPUINFO_INT_REGISTER + Z80_IY: info->i = (DRZ80.regs.Z80IY>>16); break;
        case CPUINFO_INT_REGISTER + Z80_R: info->i = DRZ80.regs.Z80R; break; /*???*/
		case CPUINFO_INT_REGISTER + Z80_I: info->i = DRZ80.regs.Z80I; break;
		case CPUINFO_INT_REGISTER + Z80_AF2: info->i = ((DRZ80.regs.Z80A2>>16) | (DRZ80.regs.Z80F2>>24)); break;
		case CPUINFO_INT_REGISTER + Z80_BC2: info->i = (DRZ80.regs.Z80BC2>>16); break;
		case CPUINFO_INT_REGISTER + Z80_DE2: info->i = (DRZ80.regs.Z80DE2>>16); break;
		case CPUINFO_INT_REGISTER + Z80_HL2: info->i = (DRZ80.regs.Z80HL2>>16); break;
		case CPUINFO_INT_REGISTER + Z80_IM: info->i = DRZ80.regs.Z80IM; break;
		case CPUINFO_INT_REGISTER + Z80_IFF1: info->i = ((DRZ80.regs.Z80IF&1)!=0); break;
		case CPUINFO_INT_REGISTER + Z80_IFF2: info->i = ((DRZ80.regs.Z80IF&2)!=0); break;
		case CPUINFO_INT_REGISTER + Z80_HALT: info->i = ((DRZ80.regs.Z80IF&4)!=0); break;
		case CPUINFO_INT_REGISTER + Z80_NMI_STATE: info->i = DRZ80.nmi_state; break;
		case CPUINFO_INT_REGISTER + Z80_IRQ_STATE: info->i = DRZ80.irq_state; break;
		case CPUINFO_INT_REGISTER + Z80_DC0: info->i = 0; break; /* daisy chain */
		case CPUINFO_INT_REGISTER + Z80_DC1: info->i = 0; break; /* daisy chain */
		case CPUINFO_INT_REGISTER + Z80_DC2: info->i = 0; break; /* daisy chain */
		case CPUINFO_INT_REGISTER + Z80_DC3: info->i = 0; break; /* daisy chain */
        case CPUINFO_INT_PREVIOUSPC: info->i = (DRZ80.previouspc==0xffffffff?0xffffffff:drz80_get_pc()); break;

		/* --- the following bits of info are returned as pointers to data or functions --- */
		case CPUINFO_PTR_SET_INFO:						info->setinfo = drz80_set_info;	break;
		case CPUINFO_PTR_GET_CONTEXT:					info->getcontext = drz80_get_context;	break;
		case CPUINFO_PTR_SET_CONTEXT:					info->setcontext = drz80_set_context;	break;
		case CPUINFO_PTR_INIT:							info->init = drz80_init;	break;
		case CPUINFO_PTR_RESET:							info->reset = drz80_reset;	break;
		case CPUINFO_PTR_EXIT:							info->exit = drz80_exit;	break;
		case CPUINFO_PTR_EXECUTE:						info->execute = drz80_execute;	break;
		case CPUINFO_PTR_BURN:	info->burn = drz80_burn;	break;
		case CPUINFO_PTR_DISASSEMBLE:					info->disassemble = drz80_dasm;	break;
		case CPUINFO_PTR_IRQ_CALLBACK:					info->irqcallback = DRZ80.MAMEIrqCallback;	break;
		case CPUINFO_PTR_INSTRUCTION_COUNTER:			info->icount = &drz80_ICount;	break;


		/* --- the following bits of info are returned as NULL-terminated strings --- */
		case CPUINFO_STR_NAME: strcpy(info->s = cpuintrf_temp_str(), "DRZ80 Z80"); break;
        case CPUINFO_STR_CORE_FAMILY: strcpy(info->s = cpuintrf_temp_str(), "Zilog Z80"); break;
		case CPUINFO_STR_CORE_VERSION: strcpy(info->s = cpuintrf_temp_str(), "1.0"); break;
		case CPUINFO_STR_CORE_FILE: strcpy(info->s = cpuintrf_temp_str(), __FILE__); break;
		case CPUINFO_STR_CORE_CREDITS: strcpy(info->s = cpuintrf_temp_str(), "Copyright 2005 Reesy, all rights reserved."); break;
	
	}
}
