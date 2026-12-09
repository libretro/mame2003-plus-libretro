/***************************************************************************

	Taito TC0030CMD "C-Chip" (see taitocchip.h)

	MCU memory map:
	0x0000-0x0fff  uPD78C11 internal mask ROM
	0x1000-0x13ff  1K window into the 8K SRAM, bank selected at 0x1600
	0x1400-0x17ff  ASIC: 0x1400-0x15ff 4 bytes of RAM (mirrored),
	               0x1600 bank select of the MCU window
	0x2000-0x3fff  the game's EPROM
	0xff00-0xffff  uPD78C11 internal RAM

	68000 side (byte wide, on the low byte of each word):
	+0x000-+0x3ff  1K window into the 8K SRAM, bank selected at +0x600
	+0x400-+0x5ff  the 4 bytes of ASIC RAM (mirrored)
	+0x600         bank select of the 68000 window

***************************************************************************/

#include "driver.h"
#include "state.h"
#include "cpu/upd7810/upd7810.h"
#include "machine/taitocchip.h"

static UINT8 cchip_sram[0x2000];		/* the 8K SRAM (uPD4464) shared with the 68000 */
static UINT8 cchip_bank;				/* the bank seen by the MCU */
static UINT8 cchip_bank68;				/* the bank seen by the 68000 */
static UINT8 cchip_asic_ram[4];
static int cchip_cpu;


/*************************************
 *	MCU side
 *************************************/

static READ_HANDLER( cchip_mem_r )
{
	return cchip_sram[(cchip_bank << 10) | (offset & 0x3ff)];
}

static WRITE_HANDLER( cchip_mem_w )
{
	cchip_sram[(cchip_bank << 10) | (offset & 0x3ff)] = data;
}

static READ_HANDLER( cchip_asic_r )
{
	if (offset < 0x200)		/* 0x400-0x5ff: the ASIC RAM */
		return cchip_asic_ram[offset & 3];
	return 0x00;			/* 0x600-0x7ff: the bank register, write only */
}

static WRITE_HANDLER( cchip_asic_w )
{
	if (offset == 0x200)
		cchip_bank = data & 7;
	else
		cchip_asic_ram[offset & 3] = data;
}

MEMORY_READ_START( taitocchip_readmem )
	{ 0x0000, 0x0fff, MRA_ROM },		/* internal ROM */
	{ 0x1000, 0x13ff, cchip_mem_r },
	{ 0x1400, 0x17ff, cchip_asic_r },
	{ 0x2000, 0x3fff, MRA_ROM },		/* EPROM */
	{ 0xff00, 0xffff, MRA_RAM },		/* internal RAM */
MEMORY_END

MEMORY_WRITE_START( taitocchip_writemem )
	{ 0x0000, 0x0fff, MWA_ROM },
	{ 0x1000, 0x13ff, cchip_mem_w },
	{ 0x1400, 0x17ff, cchip_asic_w },
	{ 0x2000, 0x3fff, MWA_ROM },
	{ 0xff00, 0xffff, MWA_RAM },
MEMORY_END


/*************************************
 *	68000 side
 *************************************/

READ16_HANDLER( taitocchip_mem68_r )
{
	return cchip_sram[(cchip_bank68 << 10) | (offset & 0x3ff)];
}

WRITE16_HANDLER( taitocchip_mem68_w )
{
	if (ACCESSING_LSB)
		cchip_sram[(cchip_bank68 << 10) | (offset & 0x3ff)] = data & 0xff;
}

READ16_HANDLER( taitocchip_asic68_r )
{
	offset &= 0x3ff;
	if (offset < 0x200)
		return cchip_asic_ram[offset & 3];
	return 0x00;
}

WRITE16_HANDLER( taitocchip_asic68_w )
{
	if (!ACCESSING_LSB)
		return;
	offset &= 0x3ff;
	if (offset == 0x200)
		cchip_bank68 = data & 7;
	else
		cchip_asic_ram[offset & 3] = data & 0xff;
}


/*************************************
 *	Interrupt and init
 *************************************/

void taitocchip_ext_interrupt(void)
{
	/* INTF1 is latched by the uPD7810 core on the assert */
	cpu_set_irq_line(cchip_cpu, UPD7810_INTF1, ASSERT_LINE);
	cpu_set_irq_line(cchip_cpu, UPD7810_INTF1, CLEAR_LINE);
}

void taitocchip_init(int mcu_cpu)
{
	cchip_cpu = mcu_cpu;
	memset(cchip_sram, 0, sizeof(cchip_sram));
	memset(cchip_asic_ram, 0, sizeof(cchip_asic_ram));
	cchip_bank = cchip_bank68 = 0;

	state_save_register_UINT8("taitocchip", 0, "sram", cchip_sram, sizeof(cchip_sram));
	state_save_register_UINT8("taitocchip", 0, "asic_ram", cchip_asic_ram, sizeof(cchip_asic_ram));
	state_save_register_UINT8("taitocchip", 0, "bank", &cchip_bank, 1);
	state_save_register_UINT8("taitocchip", 0, "bank68", &cchip_bank68, 1);
}


/* the parent of the C-Chip games: the uPD78C11 internal ROM (cchip.zip, as in current MAME).
   It is not a game: the minimal machine below is never run. */

static UPD7810_CONFIG taitocchip_config =
{
	TYPE_7810,
	NULL
};

static MACHINE_DRIVER_START( cchip )
	MDRV_CPU_ADD(UPD7810, 12000000)
	MDRV_CPU_CONFIG(taitocchip_config)
	MDRV_CPU_MEMORY(taitocchip_readmem,taitocchip_writemem)
	MDRV_FRAMES_PER_SECOND(60)
MACHINE_DRIVER_END

INPUT_PORTS_START( cchip )
INPUT_PORTS_END

ROM_START( cchip )
	ROM_REGION( 0x10000, REGION_CPU1, 0 )
	ROM_LOAD( "cchip_upd78c11.bin", 0x0000, 0x1000, CRC(43021521) SHA1(73bc4b46cd2d6805ec926f39f22af00e38a3f822) )
ROM_END

GAMEX( 1987, cchip, 0, cchip, cchip, 0, ROT0, "Taito", "Taito C-Chip internal ROM", NOT_A_DRIVER )
