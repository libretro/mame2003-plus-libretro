/***************************************************************************

	Taito TC0030CMD "C-Chip"

	A NEC uPD78C11 (with its 4K internal mask ROM), an 8K EPROM with the
	game's program, 8K of SRAM shared with the 68000 through a 1K banked
	window, and a small ASIC. Backport of MAME's taitocchip.cpp.

	The MCU runs on the uPD7810 core of this emulator (the 78C11 is a
	7810 with its ROM and 256 bytes of RAM inside); its program region
	holds the internal ROM at 0x0000 and the EPROM at 0x2000.

***************************************************************************/

#ifndef TAITOCCHIP_H
#define TAITOCCHIP_H

/* the MCU's memory map, for MDRV_CPU_MEMORY */
extern const struct Memory_ReadAddress taitocchip_readmem[];
extern const struct Memory_WriteAddress taitocchip_writemem[];

/* reset the banks and the ASIC registers, register the save state */
void taitocchip_init(int mcu_cpu);

/* the external interrupt (INTF1) of the MCU, raised once per frame by the games */
void taitocchip_ext_interrupt(void);

/* 68000 side: the 1K RAM window (byte wide, on the low byte) and the ASIC */
READ16_HANDLER( taitocchip_mem68_r );
WRITE16_HANDLER( taitocchip_mem68_w );
READ16_HANDLER( taitocchip_asic68_r );
WRITE16_HANDLER( taitocchip_asic68_w );

/* ROM region of the C-Chip MCU (REGION_CPU3): the uPD78C11 internal ROM (cchip.zip, as in current MAME) at 0x0000
   and the game's EPROM at 0x2000 of the MCU's program space */
#define TAITO_CCHIP( eprom, hash ) \
	ROM_REGION( 0x10000, REGION_CPU3, 0 ) \
	ROM_LOAD( "cchip_upd78c11.bin", 0x0000, 0x1000, CRC(43021521) SHA1(73bc4b46cd2d6805ec926f39f22af00e38a3f822) ) \
	ROM_LOAD( eprom, 0x2000, 0x2000, hash )

#endif
