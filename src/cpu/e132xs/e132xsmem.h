/***************************************************************************

    Hyperstone memory access for this core (MAME 0.78 memory system)

    - The internal RAM (IRAM) answers at 0xc0000000-0xdfffffff, mirrored
      over its size; it is kept here, big-endian, instead of in a device map.
    - E1-16 / GMS30C2116 have a 16-bit external data bus (32bew handlers),
      the E1-32 variants a 32-bit one (32bedw handlers); a 32-bit access on
      the 16-bit bus is two 16-bit accesses, high word first.
    - The I/O space is addressed with ((addr >> 11) & 0x7ffc), through the
      16-bit (E1-16) or 32-bit (E1-32) port handlers of the driver.

***************************************************************************/

#define IS_IRAM(a)	(((a) & 0xe0000000) == 0xc0000000)

INLINE UINT8 hs_read_byte(hyperstone_state *cpustate, UINT32 addr)
{
	if (IS_IRAM(addr))
		return hyperstone_iram[addr & cpustate->iram_mask];
	return cpustate->bus16 ? program_read_byte_16be(addr) : program_read_byte_32be(addr);
}

INLINE UINT16 hs_read_word(hyperstone_state *cpustate, UINT32 addr)
{
	addr &= ~1;
	if (IS_IRAM(addr))
	{
		UINT8 *p = &hyperstone_iram[addr & cpustate->iram_mask];
		return (p[0] << 8) | p[1];
	}
	return cpustate->bus16 ? program_read_word_16be(addr) : program_read_word_32be(addr);
}

INLINE UINT32 hs_read_dword(hyperstone_state *cpustate, UINT32 addr)
{
	addr &= ~3;
	if (IS_IRAM(addr))
	{
		UINT8 *p = &hyperstone_iram[addr & cpustate->iram_mask];
		return (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
	}
	if (cpustate->bus16)
		return (program_read_word_16be(addr) << 16) | program_read_word_16be(addr + 2);
	return program_read_dword_32be(addr);
}

INLINE void hs_write_byte(hyperstone_state *cpustate, UINT32 addr, UINT8 data)
{
	if (IS_IRAM(addr))
		hyperstone_iram[addr & cpustate->iram_mask] = data;
	else if (cpustate->bus16)
		program_write_byte_16be(addr, data);
	else
		program_write_byte_32be(addr, data);
}

INLINE void hs_write_word(hyperstone_state *cpustate, UINT32 addr, UINT16 data)
{
	addr &= ~1;
	if (IS_IRAM(addr))
	{
		UINT8 *p = &hyperstone_iram[addr & cpustate->iram_mask];
		p[0] = data >> 8;
		p[1] = data;
	}
	else if (cpustate->bus16)
		program_write_word_16be(addr, data);
	else
		program_write_word_32be(addr, data);
}

INLINE void hs_write_dword(hyperstone_state *cpustate, UINT32 addr, UINT32 data)
{
	addr &= ~3;
	if (IS_IRAM(addr))
	{
		UINT8 *p = &hyperstone_iram[addr & cpustate->iram_mask];
		p[0] = data >> 24;
		p[1] = data >> 16;
		p[2] = data >> 8;
		p[3] = data;
	}
	else if (cpustate->bus16)
	{
		program_write_word_16be(addr, data >> 16);
		program_write_word_16be(addr + 2, data);
	}
	else
		program_write_dword_32be(addr, data);
}

INLINE UINT32 hs_io_read(hyperstone_state *cpustate, UINT32 addr)
{
	UINT32 port = (addr >> 11) & 0x7ffc;
	if (cpustate->bus16)
		return (io_read_word_16be(port) << 16) | io_read_word_16be(port + 2);
	return io_read_dword_32be(port);
}

INLINE void hs_io_write(hyperstone_state *cpustate, UINT32 addr, UINT32 data)
{
	UINT32 port = (addr >> 11) & 0x7ffc;
	if (cpustate->bus16)
	{
		io_write_word_16be(port, data >> 16);
		io_write_word_16be(port + 2, data);
	}
	else
		io_write_dword_32be(port, data);
}

/* opcodes: through the opcode base of the memory system (ROM and RAM), the IRAM directly.
   The current opcode range of the memory system is remembered as a window
   of addresses that can be fetched straight away; it holds as long as the
   opcode base does not change. */
static UINT16 hs_read_op_slow(hyperstone_state *cpustate, UINT32 addr)
{
	/* PC can jump anywhere (calls, returns, traps, MOV to PC), and the
	   core's partial opcode-range check only catches addresses above the
	   current range: check both ends here */
	if (addr < opcode_memory_min || addr > opcode_memory_max)
		memory_set_opbase(addr);
	if (opcode_mask == 0xffffffff && opcode_memory_max >= opcode_memory_min)
	{
		cpustate->op_lo = opcode_memory_min;
		cpustate->op_span = opcode_memory_max - opcode_memory_min;
		cpustate->op_key = opcode_base;
	}
	else
		cpustate->op_key = NULL;
	return cpu_readop16_unsafe(addr ^ cpustate->opcodexor);
}

INLINE UINT16 hs_read_op(hyperstone_state *cpustate, UINT32 addr)
{
	UINT8 *rom = opcode_base;
	if ((UINT32)(addr - cpustate->op_lo) <= cpustate->op_span && rom == cpustate->op_key)
		return *(data16_t *)(void *)&rom[addr ^ cpustate->opcodexor];
	if (IS_IRAM(addr))
	{
		/* the IRAM holds big-endian bytes */
		UINT16 w = *(data16_t *)(void *)&hyperstone_iram[addr & cpustate->iram_mask & ~1];
#ifndef MSB_FIRST
		w = (w << 8) | (w >> 8);
#endif
		return w;
	}
	return hs_read_op_slow(cpustate, addr);
}

#define READ_B(H,addr)			hs_read_byte((H), (addr))
#define READ_HW(H,addr)			hs_read_word((H), (addr))
#define READ_W(H,addr)			hs_read_dword((H), (addr))
#define WRITE_B(H,addr,data)	hs_write_byte((H), (addr), (data))
#define WRITE_HW(H,addr,data)	hs_write_word((H), (addr), (data))
#define WRITE_W(H,addr,data)	hs_write_dword((H), (addr), (data))
#define IO_READ_W(H,addr)		hs_io_read((H), (addr))
#define IO_WRITE_W(H,addr,data)	hs_io_write((H), (addr), (data))
#define READ_OP(H,addr)			hs_read_op((H), (addr))
