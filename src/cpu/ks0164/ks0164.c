/***************************************************************************

    Samsung KS0164 audio processor core

    Port of the MAME ks0164 CPU core (license BSD-3-Clause, copyright
    holders Olivier Galibert, David Carne) to the MAME 0.78 CPU interface.

***************************************************************************/

#include <stdio.h>
#include <string.h>
#include "driver.h"
#include "state.h"
#include "mamedbg.h"
#include "ks0164.h"

enum { R_SP = 4, R_PSW = 5, R_PC = 6, R_ZERO = 7 };

#define F_MASK	0xf0
#define F_Z		0x10
#define F_C		0x20
#define F_N		0x40
#define F_V		0x80
#define F_I		0x8000

typedef struct
{
	UINT16	r[8];
	UINT32	irq;
	int		(*irq_callback)(int irqline);
} ks0164_regs;

static ks0164_regs ks;
int ks0164_ICount;

/* program space: 16-bit big-endian bus, 16-bit addresses */
#define RW(a)		cpu_readmem16bew_word((a) & 0xfffe)

/* words fetched through the PC (opcodes and their operands): the driver can
   give a function that reads them directly in a range of addresses (its
   program ROM), instead of going through the memory handlers */
static UINT16 (*ks_fetch)(UINT32 address);
static UINT32 ks_fetch_start, ks_fetch_span;

static INLINE UINT16 ks_fetch_word(UINT32 address)
{
	address &= 0xfffe;
	if ((UINT32)(address - ks_fetch_start) <= ks_fetch_span && ks_fetch)
		return (*ks_fetch)(address);
	return cpu_readmem16bew_word(address);
}

void ks0164_set_fetch(UINT32 start, UINT32 end, UINT16 (*fetch)(UINT32 address))
{
	ks_fetch = fetch;
	ks_fetch_start = start;
	ks_fetch_span = end - start;
}
#define RWPC(a)		ks_fetch_word(a)
#define WW(a,d)		cpu_writemem16bew_word((a) & 0xfffe, (d))
#define RB(a)		cpu_readmem16bew((a) & 0xffff)
#define WB(a,d)		cpu_writemem16bew((a) & 0xffff, (d))

static INLINE INT16 sext10(UINT16 v)
{
	return (v & 0x200) ? (INT16)(v | 0xfc00) : (INT16)(v & 0x3ff);
}

static void handle_irq(void)
{
	UINT16 mask = ks.irq & ((2 << (ks.r[R_PSW] & 15)) - 1);
	if (mask)
	{
		int index;
		for (index = 0; !(mask & (1 << index)); index++)
			;
		if (index)
		{
			/* normal irq (not reset), save pc and psw */
			if (ks.r[R_PSW] & F_I)
				return;
			WW(ks.r[R_SP] - 2, ks.r[R_PC]);
			WW(ks.r[R_SP] - 4, ks.r[R_PSW]);
			ks.r[R_SP] -= 4;
			ks0164_ICount -= 2;
		}
		else
			ks.irq &= 0xfffe;
		ks.r[R_PSW] = (ks.r[R_PSW] & 0xfff0) | (index ? index - 1 : 0);
		ks.r[R_PC] = RW(index * 2);
		ks0164_ICount--;
	}
}

static UINT16 snz(UINT16 r)
{
	UINT16 f = 0;
	if (!r)
		f |= F_Z;
	if (r & 0x8000)
		f |= F_N;
	ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | f;
	return r;
}

static void do_alu(UINT16 opcode, UINT16 v2)
{
	int r = (opcode >> 8) & 7;
	switch ((opcode >> 11) & 7)
	{
		case 0:	/* add */
		{
			UINT16 v1 = ks.r[r];
			UINT16 res = v1 + v2;
			UINT16 f = 0;
			if (!res) f |= F_Z;
			if (res & 0x8000) f |= F_N;
			if (((v1 & v2) | ((~res) & (v1 | v2))) & 0x8000) f |= F_C;
			if (((v1 ^ res) & (v2 ^ res)) & 0x8000) f |= F_V;
			ks.r[r] = res;
			ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | f;
			break;
		}
		case 1:	/* sub */
		case 2:	/* cmp */
		{
			UINT16 v1 = ks.r[r];
			UINT16 res = v1 - v2;
			UINT16 f = 0;
			if (!res) f |= F_Z;
			if (res & 0x8000) f |= F_N;
			if (((v2 & res) | ((~v1) & (v2 | res))) & 0x8000) f |= F_C;
			if (((v1 ^ v2) & (v1 ^ res)) & 0x8000) f |= F_V;
			if (((opcode >> 11) & 7) == 1)
				ks.r[r] = res;
			ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | f;
			break;
		}
		case 3: ks.r[r] = snz(ks.r[r] & v2); break;	/* and */
		case 4: ks.r[r] = snz(ks.r[r] | v2); break;	/* or */
		case 5: ks.r[r] = snz(ks.r[r] ^ v2); break;	/* xor */
		case 6: ks.r[r] = snz(v2); break;			/* set */
		case 7:	/* mul */
		{
			UINT32 res;
			UINT16 f = 0;
			if (opcode & 0x0080)
				res = (UINT32)((INT32)(INT16)ks.r[r] * (INT32)(INT16)v2);
			else
				res = (UINT32)ks.r[r] * (UINT32)v2;
			if (!res) f |= F_Z;
			if (res & 0x8000) f |= F_N;
			if (res & 0xffff0000) f |= F_C;
			if (res >= 0x00008000 && res < 0xffff8000) f |= F_V;
			ks.r[r] = res;
			ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | f;
			break;
		}
	}
}

static void unk(UINT16 opcode)
{
	logerror("KS0164: unknown opcode %04x at address %04x\n", opcode, ks.r[R_PC] - 2);
}

/* rotate/shift helpers sharing the flag rules of the MAME core */
static UINT16 nz_flags(UINT16 res)
{
	return res ? ((res & 0x8000) ? F_N : 0) : F_Z;
}

int ks0164_execute(int cycles)
{
	ks0164_ICount = cycles;

	while (ks0164_ICount > 0)
	{
		UINT16 opcode;

		if (ks.irq)
			handle_irq();

		CALL_MAME_DEBUG;

		opcode = RWPC(ks.r[R_PC]);
		ks.r[R_PC] += 2;

		/* first switch level on bits 15-14 and 2-0 */
		switch (((opcode >> 11) & 0x18) | (opcode & 0x7))
		{
			case 0x00: case 0x01: case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07:
			{
				/* conditional branches: 00cc ccoo oooo oooo */
				UINT16 p = ks.r[R_PSW];
				int z = (p & F_Z) != 0, c = (p & F_C) != 0, n = (p & F_N) != 0, v = (p & F_V) != 0;
				int cond;
				switch ((opcode >> 10) & 0xf)
				{
					case 0x0: cond = !z; break;
					case 0x1: cond =  z; break;
					case 0x2: cond = !c; break;
					case 0x3: cond =  c; break;
					case 0x4: cond = !n; break;
					case 0x5: cond =  n; break;
					case 0x6: cond = !v; break;
					case 0x7: cond =  v; break;
					case 0x8: cond = 0; break;
					case 0x9: cond = !z && !c; break;
					case 0xa: cond = z || c; break;
					case 0xb: cond = (!z && n && v) || (!z && !v && !n); break;
					case 0xc: cond = (n && v) || (!v && !n); break;
					case 0xd: cond = z || (n && !v) || (v && !n); break;
					case 0xe: cond = (n && !v) || (v && !n); break;
					default:  cond = 1; break;
				}
				if (cond)
					ks.r[R_PC] += sext10(opcode);
				break;
			}

			case 0x08: case 0x09: case 0x0a: case 0x0b: case 0x0c: case 0x0d: case 0x0e: case 0x0f:
				/* ALU functions with 8-bit immediate: 01ff frrr iiii iiii */
				do_alu(opcode, (UINT16)(INT16)(INT8)(opcode & 0xff));
				break;

			case 0x14:
			{
				/* ALU functions with other register: 10ff frrr Ssss w100 */
				UINT16 rv = ks.r[(opcode >> 4) & 7];
				UINT16 v = (opcode & 0x0008) ? rv : (opcode & 0x0080) ? (UINT16)(INT16)(INT8)rv : (UINT16)(rv & 0xff);
				do_alu(opcode, v);
				break;
			}

			case 0x15:
			{
				/* ALU functions with immediate: 10ff frrr S... w101 */
				UINT16 rv = RWPC(ks.r[R_PC]);
				UINT16 v;
				ks.r[R_PC] += 2;
				v = (opcode & 0x0008) ? rv : (opcode & 0x0080) ? (UINT16)(INT16)(INT8)rv : (UINT16)(rv & 0xff);
				do_alu(opcode, v);
				break;
			}

			case 0x16:
			case 0x17:
			{
				/* ALU functions from memory indexed (and offset): 10ff frrr Ssss w11x */
				UINT16 a = ks.r[(opcode >> 4) & 7];
				UINT16 v;
				if (opcode & 1)
				{
					a += RWPC(ks.r[R_PC]);
					ks.r[R_PC] += 2;
				}
				v = (opcode & 0x0008) ? RW(a) : (opcode & 0x0080) ? (UINT16)(INT16)(INT8)RB(a) : (UINT16)RB(a);
				ks0164_ICount -= 2;
				do_alu(opcode, v);
				break;
			}

			case 0x18:
				switch ((opcode >> 12) & 3)
				{
					case 0:
					{
						/* data move with pre/post incrementation: 1100 arrr bsss c000 */
						int r1 = (opcode >> 8) & 7;
						int r2 = (opcode >> 4) & 7;
						switch (((opcode >> 9) & 4) | ((opcode >> 6) & 2) | ((opcode >> 3) & 1))
						{
							case 1: WW(ks.r[r1], ks.r[r2]); ks.r[r1] += 2; break;
							case 4: ks.r[r1] -= 2; WW(ks.r[r1], ks.r[r2]); break;
							default: unk(opcode); break;
						}
						ks0164_ICount--;
						break;
					}
					case 1:
					{
						/* min/max with immediate: 1101 Mrrr S000 1000 */
						UINT16 v1 = ks.r[(opcode >> 8) & 7];
						UINT16 v2 = RWPC(ks.r[R_PC]);
						UINT16 res;
						ks.r[R_PC] += 2;
						switch (((opcode >> 10) & 2) | ((opcode >> 7) & 1))
						{
							case 0: res = v1 > v2 ? v1 : v2; break;
							case 1: res = (INT16)v1 > (INT16)v2 ? v1 : v2; break;
							case 2: res = v1 < v2 ? v1 : v2; break;
							default: res = (INT16)v1 < (INT16)v2 ? v1 : v2; break;
						}
						ks.r[(opcode >> 8) & 7] = res;
						break;
					}
					case 2:
						/* bit test in register: 1110 .rrr bbbb .000 */
						if (ks.r[(opcode >> 8) & 7] & (1 << ((opcode >> 4) & 0xf)))
							ks.r[R_PSW] &= ~F_Z;
						else
							ks.r[R_PSW] |= F_Z;
						break;
					default:
						unk(opcode);
						break;
				}
				break;

			case 0x19:
				switch ((opcode >> 12) & 3)
				{
					case 0:
						/* push all registers */
						WW(ks.r[R_SP] - 2, ks.r[0]);
						WW(ks.r[R_SP] - 4, ks.r[1]);
						WW(ks.r[R_SP] - 6, ks.r[2]);
						WW(ks.r[R_SP] - 8, ks.r[3]);
						ks.r[R_SP] -= 8;
						break;
					case 1:
						/* absolute jump */
						ks.r[R_PC] = RWPC(ks.r[R_PC]);
						break;
					case 2:
						/* bit set in register */
						if (ks.r[(opcode >> 8) & 7] & (1 << ((opcode >> 4) & 0xf)))
							ks.r[R_PSW] &= ~F_Z;
						else
						{
							ks.r[R_PSW] |= F_Z;
							ks.r[(opcode >> 8) & 7] |= 1 << ((opcode >> 4) & 0xf);
						}
						break;
					default:
						unk(opcode);
						break;
				}
				break;

			case 0x1a:
				switch ((opcode >> 12) & 3)
				{
					case 0:
					{
						/* data move with pre/post incrementation: 1100 arrr bsss c010 */
						int r1 = (opcode >> 8) & 7;
						int r2 = (opcode >> 4) & 7;
						switch (((opcode >> 9) & 4) | ((opcode >> 6) & 2) | ((opcode >> 3) & 1))
						{
							case 1: ks.r[r1] = RW(ks.r[r2]); ks.r[r2] += 2; break;
							default: unk(opcode); break;
						}
						ks0164_ICount--;
						break;
					}
					case 1:
					{
						/* absolute subroutine call */
						UINT16 a = RWPC(ks.r[R_PC]);
						WW(ks.r[R_SP] - 2, ks.r[R_PC] + 2);
						ks.r[R_SP] -= 2;
						ks.r[R_PC] = a;
						ks0164_ICount -= 2;
						break;
					}
					case 2:
					{
						/* bit test from memory indexed */
						UINT16 a = ks.r[(opcode >> 8) & 7];
						UINT16 v = (opcode & 0x0008) ? RW(a) : RB(a);
						if (v & (1 << ((opcode >> 4) & 0xf)))
							ks.r[R_PSW] &= ~F_Z;
						else
							ks.r[R_PSW] |= F_Z;
						ks0164_ICount -= 2;
						break;
					}
					default:
						unk(opcode);
						break;
				}
				break;

			case 0x1b:
				switch ((opcode >> 12) & 3)
				{
					case 0:
						/* pop all registers */
						ks.r[0] = RW(ks.r[R_SP] + 6);
						ks.r[1] = RW(ks.r[R_SP] + 4);
						ks.r[2] = RW(ks.r[R_SP] + 2);
						ks.r[3] = RW(ks.r[R_SP] + 0);
						ks.r[R_SP] += 8;
						break;
					case 1:
						/* return from subroutine */
						ks.r[R_PC] = RW(ks.r[R_SP]);
						ks.r[R_SP] += 2;
						ks0164_ICount--;
						break;
					case 2:
					{
						/* bit test from memory indexed and offset */
						UINT16 a = ks.r[(opcode >> 8) & 7] + RWPC(ks.r[R_PC]);
						UINT16 v;
						ks.r[R_PC] += 2;
						v = (opcode & 0x0008) ? RW(a) : RB(a);
						if (v & (1 << ((opcode >> 4) & 0xf)))
							ks.r[R_PSW] &= ~F_Z;
						else
							ks.r[R_PSW] |= F_Z;
						ks0164_ICount -= 2;
						break;
					}
					default:
						unk(opcode);
						break;
				}
				break;

			case 0x1c:
				switch ((opcode >> 12) & 3)
				{
					case 0:
					{
						/* unsigned shifts: 1100 drrr nnnn .100 */
						int r = (opcode >> 8) & 7;
						int shift = (opcode >> 4) & 0xf;
						UINT16 v1 = ks.r[r];
						UINT16 res;
						if (!shift)
						{
							ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | nz_flags(v1);
							res = v1;
						}
						else if (opcode & 0x0800)
						{
							UINT16 f;
							res = v1 >> shift;
							f = res ? 0 : F_Z;
							if (v1 & (1 << (shift - 1)))
								f |= F_C;
							ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | f;
						}
						else
						{
							UINT16 f;
							res = v1 << shift;
							f = nz_flags(res);
							if (v1 & (1 << (16 - shift)))
								f |= F_C;
							ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | f;
						}
						ks.r[r] = res;
						break;
					}
					case 1:
						/* return from interrupt */
						ks.r[R_PSW] = RW(ks.r[R_SP] + 0);
						ks.r[R_PC]  = RW(ks.r[R_SP] + 2);
						ks.r[R_SP] += 4;
						ks0164_ICount -= 2;
						break;
					case 2:
						/* bit clear in register */
						if (ks.r[(opcode >> 8) & 7] & (1 << ((opcode >> 4) & 0xf)))
						{
							ks.r[(opcode >> 8) & 7] &= ~(1 << ((opcode >> 4) & 0xf));
							ks.r[R_PSW] &= ~F_Z;
						}
						else
							ks.r[R_PSW] |= F_Z;
						break;
					default:
					{
						/* decrement and branch: 1111 .rrr .... .100 */
						int r = (opcode >> 8) & 7;
						UINT16 a = RWPC(ks.r[R_PC]);
						ks.r[R_PC] += 2;
						ks.r[r]--;
						if (ks.r[r] != 0)
							ks.r[R_PC] = a;
						break;
					}
				}
				break;

			case 0x1d:
				switch ((opcode >> 12) & 3)
				{
					case 0:
					{
						/* signed shifts: 1100 drrr nnnn .101 */
						int r = (opcode >> 8) & 7;
						int shift = (opcode >> 4) & 0xf;
						UINT16 v1 = ks.r[r];
						UINT16 res;
						if (!shift)
						{
							ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | nz_flags(v1);
							res = v1;
						}
						else
						{
							UINT16 f;
							if (opcode & 0x0800)
							{
								res = (UINT16)((INT16)v1 >> shift);
								f = nz_flags(res);
								if (v1 & (1 << (shift - 1)))
									f |= F_C;
							}
							else
							{
								res = v1 << shift;
								f = nz_flags(res);
								if (v1 & (1 << (16 - shift)))
									f |= F_C;
							}
							ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | f;
						}
						ks.r[r] = res;
						break;
					}
					case 1:
					{
						/* neg/not: 1101 .rrr S... .101 */
						UINT16 v = ks.r[(opcode >> 8) & 7];
						if (opcode & 0x0080)
							v = (UINT16)(-(INT16)v);
						else
							v = ~v;
						ks.r[(opcode >> 8) & 7] = v;
						ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | nz_flags(v);
						break;
					}
					case 2:
						unk(opcode);
						break;
					default:
					{
						/* compare with immediate and branch if equal: 1111 .rrr .... .101 */
						UINT16 v = RWPC(ks.r[R_PC]);
						UINT16 a = RWPC(ks.r[R_PC] + 2);
						ks.r[R_PC] += 4;
						do_alu((opcode & 0x07ff) | 0x1000, v);
						if (ks.r[R_PSW] & F_Z)
							ks.r[R_PC] = a;
						break;
					}
				}
				break;

			case 0x1e:
				switch ((opcode >> 12) & 3)
				{
					case 0:
					{
						/* rotate without carry?: 1100 drrr nnnn .110 */
						int r = (opcode >> 8) & 7;
						int shift = (opcode >> 4) & 0xf;
						UINT16 v1 = ks.r[r];
						UINT16 res;
						if (!shift)
						{
							ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | nz_flags(v1);
							res = v1;
						}
						else if (opcode & 0x0800)
						{
							UINT16 f;
							res = (v1 >> shift) | (v1 << (16 - shift));
							f = res ? 0 : F_Z;
							if (v1 & (1 << (shift - 1)))
								f |= F_C;
							ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | f;
						}
						else
						{
							UINT16 f;
							res = (v1 << shift) | (v1 >> (16 - shift));
							f = nz_flags(res);
							if (v1 & (1 << (16 - shift)))
								f |= F_C;
							ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | f;
						}
						ks.r[r] = res;
						break;
					}
					case 2:
					{
						/* write memory indexed: 1110 .rrr .sss w110 */
						UINT16 a = ks.r[(opcode >> 8) & 7];
						if (opcode & 0x0008)
							WW(a, ks.r[(opcode >> 4) & 7]);
						else
							WB(a, ks.r[(opcode >> 4) & 7] & 0xff);
						break;
					}
					default:
						unk(opcode);
						break;
				}
				break;

			case 0x1f:
				switch ((opcode >> 12) & 3)
				{
					case 0:
					{
						/* rotate through carry: 1100 drrr nnnn .111 */
						int r = (opcode >> 8) & 7;
						int shift = (opcode >> 4) & 0xf;
						UINT32 v1 = ks.r[r] | ((ks.r[R_PSW] & F_C) ? 0x10000 : 0);
						UINT16 res;
						if (!shift)
						{
							ks.r[R_PSW] = (ks.r[R_PSW] & ~(F_N|F_Z|F_V)) | ((v1 & 0xffff) ? ((v1 & 0x8000) ? F_N : 0) : F_Z);
							res = v1;
						}
						else
						{
							UINT16 f;
							if (opcode & 0x0800)
							{
								res = (v1 >> shift) | (v1 << (17 - shift));
								f = nz_flags(res);
								if (v1 & (1 << (shift - 1)))
									f |= F_C;
							}
							else
							{
								res = (v1 << shift) | (v1 >> (17 - shift));
								f = nz_flags(res);
								if (v1 & (1 << (16 - shift)))
									f |= F_C;
							}
							ks.r[R_PSW] = (ks.r[R_PSW] & ~F_MASK) | f;
						}
						ks.r[r] = res;
						break;
					}
					case 2:
					{
						/* write memory indexed and offset: 1110 .rrr .sss w111 */
						UINT16 a = ks.r[(opcode >> 8) & 7] + RWPC(ks.r[R_PC]);
						ks.r[R_PC] += 2;
						if (opcode & 0x0008)
							WW(a, ks.r[(opcode >> 4) & 7]);
						else
							WB(a, ks.r[(opcode >> 4) & 7] & 0xff);
						break;
					}
					default:
						unk(opcode);
						break;
				}
				break;

			default:
				unk(opcode);
				break;
		}

		ks.r[R_ZERO] = 0;
	}

	return cycles - ks0164_ICount;
}

/***************************************************************************
    CPU interface
***************************************************************************/

static UINT8 ks0164_reg_layout[] = { KS0164_PC, KS0164_PSW, KS0164_SP, -1, KS0164_R0, KS0164_R1, KS0164_R2, KS0164_R3, 0 };
static UINT8 ks0164_win_layout[] = { 0,0,80,2, 0,3,24,19, 25,3,55,9, 25,13,55,9, 0,23,80,1 };

static int default_irq_callback(int irqline)
{
	return 0;
}

void ks0164_init(void)
{
	int cpu = cpu_getactivecpu();
	state_save_register_UINT16("ks0164", cpu, "R", ks.r, 8);
	state_save_register_UINT32("ks0164", cpu, "IRQ", &ks.irq, 1);
}

void ks0164_reset(void *param)
{
	int (*cb)(int) = ks.irq_callback;
	memset(&ks, 0, sizeof(ks));
	ks.irq_callback = cb ? cb : default_irq_callback;
	ks.irq = 1;		/* reset vector */
	ks.r[R_PSW] = F_I;
}

void ks0164_exit(void)
{
}

unsigned ks0164_get_context(void *dst)
{
	if (dst)
		*(ks0164_regs *)dst = ks;
	return sizeof(ks0164_regs);
}

void ks0164_set_context(void *src)
{
	if (src)
		ks = *(ks0164_regs *)src;
}

unsigned ks0164_get_reg(int regnum)
{
	switch (regnum)
	{
		case REG_PC:
		case KS0164_PC:			return ks.r[R_PC];
		case REG_SP:
		case KS0164_SP:			return ks.r[R_SP];
		case REG_PREVIOUSPC:	return ks.r[R_PC];
		case KS0164_PSW:		return ks.r[R_PSW];
		case KS0164_R0:			return ks.r[0];
		case KS0164_R1:			return ks.r[1];
		case KS0164_R2:			return ks.r[2];
		case KS0164_R3:			return ks.r[3];
	}
	return 0;
}

void ks0164_set_reg(int regnum, unsigned val)
{
	switch (regnum)
	{
		case REG_PC:
		case KS0164_PC:			ks.r[R_PC] = val; break;
		case REG_SP:
		case KS0164_SP:			ks.r[R_SP] = val; break;
		case KS0164_PSW:		ks.r[R_PSW] = val; break;
		case KS0164_R0:			ks.r[0] = val; break;
		case KS0164_R1:			ks.r[1] = val; break;
		case KS0164_R2:			ks.r[2] = val; break;
		case KS0164_R3:			ks.r[3] = val; break;
	}
}

void ks0164_set_irq_line(int irqline, int state)
{
	if (irqline < 0 || irqline >= KS0164_INPUT_LINES)
		return;
	if (state != CLEAR_LINE)
		ks.irq |= 1 << irqline;
	else
		ks.irq &= ~(1 << irqline);
}

void ks0164_set_irq_callback(int (*callback)(int irqline))
{
	ks.irq_callback = callback ? callback : default_irq_callback;
}

const char *ks0164_info(void *context, int regnum)
{
	static char buffer[8][32];
	static int which = 0;
	ks0164_regs *r = context ? (ks0164_regs *)context : &ks;

	which = (which + 1) % 8;
	buffer[which][0] = '\0';

	switch (regnum)
	{
		case CPU_INFO_REG+KS0164_PC:	sprintf(buffer[which], "PC:%04X", r->r[R_PC]); break;
		case CPU_INFO_REG+KS0164_PSW:	sprintf(buffer[which], "PSW:%04X", r->r[R_PSW]); break;
		case CPU_INFO_REG+KS0164_SP:	sprintf(buffer[which], "SP:%04X", r->r[R_SP]); break;
		case CPU_INFO_REG+KS0164_R0:	sprintf(buffer[which], "R0:%04X", r->r[0]); break;
		case CPU_INFO_REG+KS0164_R1:	sprintf(buffer[which], "R1:%04X", r->r[1]); break;
		case CPU_INFO_REG+KS0164_R2:	sprintf(buffer[which], "R2:%04X", r->r[2]); break;
		case CPU_INFO_REG+KS0164_R3:	sprintf(buffer[which], "R3:%04X", r->r[3]); break;
		case CPU_INFO_FLAGS:
			sprintf(buffer[which], "%c %c%c%c%c %x",
				r->r[R_PSW] & F_I ? 'I' : '-',
				r->r[R_PSW] & F_V ? 'V' : '-',
				r->r[R_PSW] & F_C ? 'C' : '-',
				r->r[R_PSW] & F_N ? 'N' : '-',
				r->r[R_PSW] & F_Z ? 'Z' : '-',
				r->r[R_PSW] & 0xf);
			break;
		case CPU_INFO_NAME:			return "KS0164";
		case CPU_INFO_FAMILY:		return "Samsung KS0164";
		case CPU_INFO_VERSION:		return "1.0 (MAME 0.264)";
		case CPU_INFO_FILE:			return __FILE__;
		case CPU_INFO_CREDITS:		return "Olivier Galibert, David Carne";
		case CPU_INFO_REG_LAYOUT:	return (const char *)ks0164_reg_layout;
		case CPU_INFO_WIN_LAYOUT:	return (const char *)ks0164_win_layout;
	}
	return buffer[which];
}

unsigned ks0164_dasm(char *buffer, unsigned pc)
{
	sprintf(buffer, "$%04X", cpu_readop16(pc & 0xfffe));
	return 2;
}
