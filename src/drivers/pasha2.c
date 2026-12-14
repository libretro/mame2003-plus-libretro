/********************************************************************

 Pasha Pasha 2, from MAME 0.264 (misc/pasha2.cpp)

 Dong Sung, 1998

 driver by Pierpaolo Prazzoli and Tomasz Slanina

 CPU:   Hyperstone E1-16XT (20MHz x 4)
 Sound: AT89C52 (music player), ATMEL DREAM SAM9773, 2 x OKI M6295

 As in MAME, the AT89C52 ports and the SAM9773 are not emulated (no
 music: imperfect sound), and the cabinet lamps are not shown.

 Zooty Drum (zdrum) is not included: its hard disk was never dumped.

*********************************************************************/

#include "driver.h"
#include "state.h"
#include "cpu/e132xs/e132xs.h"
#include "cpu/i8051/i8051.h"

static data16_t *pasha2_wram;
static UINT16 *pasha2_bg_bitmap[2];	/* 512 x 256, palette 0x100-0x1ff */
static UINT16 *pasha2_fg_bitmap[2];	/* 512 x 256, palette 0x000-0x0ff, 0 = transparent */
static int pasha2_vbuffer;
static int pasha2_mainbank;
static int pasha2_okibank[2];
static UINT8 pasha2_palram[0x400];	/* 0x000-0x1ff: low bytes, 0x200-0x3ff: high bytes */


/***************************************************************************
    Video
***************************************************************************/

static void pasha2_set_color(int i)
{
	int c = pasha2_palram[i] | (pasha2_palram[0x200 + i] << 8);	/* xBGR_555 */
	palette_set_color(i, pal5bit(c), pal5bit(c >> 5), pal5bit(c >> 10));
}

static READ16_HANDLER( pasha2_palette_r )
{
	return (pasha2_palram[offset * 2] << 8) | pasha2_palram[offset * 2 + 1];
}

static WRITE16_HANDLER( pasha2_palette_w )
{
	/* read8/write8 on a 16-bit big endian bus: one entry per byte */
	if (!(mem_mask & 0xff00))
	{
		pasha2_palram[offset * 2] = data >> 8;
		pasha2_set_color((offset * 2) & 0x1ff);
	}
	if (!(mem_mask & 0x00ff))
	{
		pasha2_palram[offset * 2 + 1] = data & 0xff;
		pasha2_set_color((offset * 2 + 1) & 0x1ff);
	}
}

static data16_t *pasha2_bitmap_ram;	/* the RAM behind 0x40000000-0x4003ffff */

static READ16_HANDLER( pasha2_bitmap_r )
{
	return pasha2_bitmap_ram[offset];
}

static void pasha2_bg_pixel(offs_t offset, UINT8 data)
{
	pasha2_bg_bitmap[pasha2_vbuffer][((offset >> 9) & 0xff) * 512 + (offset & 0x1ff)] = data | 0x100;
}

static void pasha2_fg_pixel(offs_t offset, UINT8 data)
{
	if (data == 0xff)
		return;
	pasha2_fg_bitmap[pasha2_vbuffer][((offset >> 9) & 0xff) * 512 + (offset & 0x1ff)] = data;
}

static WRITE16_HANDLER( pasha2_bg_bitmap_w )
{
	COMBINE_DATA(&pasha2_bitmap_ram[offset]);
	if (!(mem_mask & 0xff00))
		pasha2_bg_pixel(offset * 2, data >> 8);
	if (!(mem_mask & 0x00ff))
		pasha2_bg_pixel(offset * 2 + 1, data & 0xff);
}

static WRITE16_HANDLER( pasha2_fg_bitmap_w )
{
	COMBINE_DATA(&pasha2_bitmap_ram[0x10000 + offset]);
	if (!(mem_mask & 0xff00))
		pasha2_fg_pixel(offset * 2, data >> 8);
	if (!(mem_mask & 0x00ff))
		pasha2_fg_pixel(offset * 2 + 1, data & 0xff);
}

static WRITE16_HANDLER( pasha2_vbuffer_clear_w )
{
	pasha2_vbuffer = 0;
}

static WRITE16_HANDLER( pasha2_vbuffer_set_w )
{
	pasha2_vbuffer = 1;
}

static VIDEO_START( pasha2 )
{
	int i, j;

	pasha2_bitmap_ram = auto_malloc(0x40000);
	memset(pasha2_bitmap_ram, 0, 0x40000);
	for (i = 0; i < 2; i++)
	{
		pasha2_bg_bitmap[i] = auto_malloc(512 * 256 * sizeof(UINT16));
		pasha2_fg_bitmap[i] = auto_malloc(512 * 256 * sizeof(UINT16));
		for (j = 0; j < 512 * 256; j++)
		{
			pasha2_bg_bitmap[i][j] = 0x100;	/* palette space 0x100-0x1ff */
			pasha2_fg_bitmap[i][j] = 0;	/* palette space 0x000-0x0ff */
		}
	}

	state_save_register_UINT16("pasha2", 0, "bitmap_ram", pasha2_bitmap_ram, 0x20000);
	state_save_register_UINT16("pasha2", 0, "bg_bitmap0", pasha2_bg_bitmap[0], 512 * 256);
	state_save_register_UINT16("pasha2", 1, "bg_bitmap1", pasha2_bg_bitmap[1], 512 * 256);
	state_save_register_UINT16("pasha2", 0, "fg_bitmap0", pasha2_fg_bitmap[0], 512 * 256);
	state_save_register_UINT16("pasha2", 1, "fg_bitmap1", pasha2_fg_bitmap[1], 512 * 256);
	return 0;
}

static VIDEO_UPDATE( pasha2 )
{
	int x, y;
	int buf = pasha2_vbuffer ^ 1;

	for (y = cliprect->min_y; y <= cliprect->max_y && y < 256; y++)
	{
		const UINT16 *bg = &pasha2_bg_bitmap[buf][y * 512];
		const UINT16 *fg = &pasha2_fg_bitmap[buf][y * 512];
		UINT16 *dest = (UINT16 *)bitmap->line[y];
		for (x = cliprect->min_x; x <= cliprect->max_x && x < 512; x++)
			dest[x] = Machine->pens[fg[x] ? fg[x] : bg[x]];
	}
}


/***************************************************************************
    I/O
***************************************************************************/

static WRITE16_HANDLER( pasha2_misc_w )
{
	if (offset)
	{
		if (data & 0x0800)
		{
			int bank = data & 0xf000;
			switch (bank)
			{
				case 0x8000:
				case 0x9000:
				case 0xa000:
				case 0xb000:
				case 0xc000:
				case 0xd000:
					pasha2_mainbank = (bank >> 12) & 7;
					cpu_setbank(1, memory_region(REGION_USER1) + pasha2_mainbank * 0x400000);
					break;
			}
		}
	}
}

static READ16_HANDLER( pasha2_oki0_r ) { return OKIM6295_status_0_r(0); }
static READ16_HANDLER( pasha2_oki1_r ) { return OKIM6295_status_1_r(0); }

static WRITE16_HANDLER( pasha2_oki0_w )
{
	if (!(mem_mask & 0x00ff))
		OKIM6295_data_0_w(0, data & 0xff);
}

static WRITE16_HANDLER( pasha2_oki1_w )
{
	if (!(mem_mask & 0x00ff))
		OKIM6295_data_1_w(0, data & 0xff);
}

static WRITE16_HANDLER( pasha2_oki0_bank_w )
{
	if (offset)
	{
		pasha2_okibank[0] = data & 1;
		OKIM6295_set_bank_base(0, pasha2_okibank[0] * 0x40000);
	}
}

static WRITE16_HANDLER( pasha2_oki1_bank_w )
{
	if (offset)
	{
		pasha2_okibank[1] = data & 1;
		OKIM6295_set_bank_base(1, pasha2_okibank[1] * 0x40000);
	}
}

static READ16_HANDLER( pasha2_coins_r )  { return readinputport(0); }
static READ16_HANDLER( pasha2_dsw_r )    { return readinputport(1); }
static READ16_HANDLER( pasha2_inputs_r ) { return readinputport(2); }

static READ16_HANDLER( pasha2_speedup_r )
{
	if (activecpu_get_pc() == 0x8302)
		cpu_spinuntil_int();

	return pasha2_wram[(0x95744 / 2) + offset];
}


/***************************************************************************
    Memory maps
***************************************************************************/

static MEMORY_READ16_START( pasha2_readmem )
	{ 0x00000000, 0x001fffff, MRA16_RAM },
	{ 0x40000000, 0x4003ffff, pasha2_bitmap_r },
	{ 0x80000000, 0x803fffff, MRA16_BANK1 },
	{ 0xe0000000, 0xe00003ff, pasha2_palette_r },
	{ 0xfff80000, 0xffffffff, MRA16_BANK2 },
MEMORY_END

static MEMORY_WRITE16_START( pasha2_writemem )
	{ 0x00000000, 0x001fffff, MWA16_RAM, &pasha2_wram },
	{ 0x40000000, 0x4001ffff, pasha2_bg_bitmap_w },
	{ 0x40020000, 0x4003ffff, pasha2_fg_bitmap_w },
	{ 0x40060000, 0x40060001, MWA16_NOP },
	{ 0x40064000, 0x40064001, MWA16_NOP },
	{ 0x40068000, 0x40068001, MWA16_NOP },
	{ 0x4006c000, 0x4006c001, MWA16_NOP },
	{ 0x40070000, 0x40070001, pasha2_vbuffer_clear_w },
	{ 0x40074000, 0x40074001, pasha2_vbuffer_set_w },
	{ 0x40078000, 0x40078001, MWA16_NOP },	/* once at startup -> to disable the eeprom? */
	{ 0x80000000, 0x803fffff, MWA16_ROM },
	{ 0xe0000000, 0xe00003ff, pasha2_palette_w },
	{ 0xfff80000, 0xffffffff, MWA16_ROM },
MEMORY_END

static PORT_READ16_START( pasha2_readport )
	{ 0x08, 0x0b, MRA16_NOP },	/* sound status? */
	{ 0x18, 0x1b, MRA16_NOP },	/* sound status? */
	{ 0x40, 0x43, pasha2_coins_r },
	{ 0x60, 0x63, pasha2_dsw_r },
	{ 0x80, 0x83, pasha2_inputs_r },
	{ 0xe2, 0xe3, pasha2_oki0_r },
	{ 0xe6, 0xe7, pasha2_oki1_r },
PORT_END

static PORT_WRITE16_START( pasha2_writeport )
	{ 0x20, 0x23, MWA16_NOP },	/* lamps */
	{ 0xa0, 0xa3, MWA16_NOP },	/* soundlatch? */
	{ 0xc0, 0xc3, pasha2_misc_w },
	{ 0xe2, 0xe3, pasha2_oki0_w },
	{ 0xe6, 0xe7, pasha2_oki1_w },
	{ 0xe8, 0xeb, pasha2_oki0_bank_w },
	{ 0xec, 0xef, pasha2_oki1_bank_w },
PORT_END

/* AT89C52: ports are unimplemented in MAME too */
static MEMORY_READ_START( pasha2_audio_readmem )
	{ 0x0000, 0x1fff, MRA_ROM },
MEMORY_END

static MEMORY_WRITE_START( pasha2_audio_writemem )
	{ 0x0000, 0x1fff, MWA_ROM },
MEMORY_END


/***************************************************************************
    Input ports
***************************************************************************/

INPUT_PORTS_START( pasha2 )
	PORT_START	/* COINS */
	PORT_BIT( 0x00ff, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BIT( 0xf800, IP_ACTIVE_LOW, IPT_UNKNOWN )

	PORT_START	/* DSW */
	PORT_DIPNAME( 0x0001, 0x0001, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0001, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0002, 0x0002, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0002, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0004, 0x0004, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0004, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0018, 0x0008, DEF_STR( Lives ) )
	PORT_DIPSETTING(      0x0018, "1" )
	PORT_DIPSETTING(      0x0010, "2" )
	PORT_DIPSETTING(      0x0008, "3" )
	PORT_DIPSETTING(      0x0000, "5" )
	PORT_DIPNAME( 0x0060, 0x0060, DEF_STR( Coinage ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( 5C_1C ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(      0x0060, DEF_STR( 1C_1C ) )
	PORT_DIPNAME( 0x0080, 0x0080, DEF_STR( Free_Play ) )
	PORT_DIPSETTING(      0x0080, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0100, 0x0100, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0100, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0200, 0x0200, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0200, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0400, 0x0400, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0400, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0800, 0x0800, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0800, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x1000, 0x1000, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x1000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x2000, 0x2000, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x2000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x4000, 0x4000, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x4000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x8000, 0x8000, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x8000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )

	PORT_START	/* INPUTS */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0x0f00, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER3 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER3 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER3 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_START3 )
INPUT_PORTS_END


/***************************************************************************
    Machine driver
***************************************************************************/

static struct OKIM6295interface pasha2_okim6295_interface =
{
	2,
	{ 1000000/132, 1000000/132 },	/* 1 MHz, pin 7 high */
	{ REGION_SOUND2, REGION_SOUND3 },
	{ 100, 100 }
};

static MACHINE_INIT( pasha2 )
{
	pasha2_vbuffer = 0;
}

static MACHINE_DRIVER_START( pasha2 )
	MDRV_CPU_ADD_TAG("main", E116XT, 20000000*4)	/* 4x internal multiplier */
	MDRV_CPU_MEMORY(pasha2_readmem,pasha2_writemem)
	MDRV_CPU_PORTS(pasha2_readport,pasha2_writeport)
	MDRV_CPU_VBLANK_INT(irq0_line_hold,1)

	MDRV_CPU_ADD_TAG("audio", I8052, 12000000 / I8051_CLOCK_DIVIDER)	/* AT89C52, clock from docs */
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU)
	MDRV_CPU_MEMORY(pasha2_audio_readmem,pasha2_audio_writemem)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(0)

	MDRV_MACHINE_INIT(pasha2)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(512, 512)
	MDRV_VISIBLE_AREA(0, 383, 0, 239)
	MDRV_PALETTE_LENGTH(0x200)

	MDRV_VIDEO_START(pasha2)
	MDRV_VIDEO_UPDATE(pasha2)

	/* sound hardware */
	MDRV_SOUND_ADD(OKIM6295, pasha2_okim6295_interface)
	/* and ATMEL DREAM SAM9773 */
MACHINE_DRIVER_END


/***************************************************************************
    ROMs
***************************************************************************/

ROM_START( pasha2 )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x80000, REGION_USER2, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "pp2.u3",       0x00000, 0x80000, CRC(1c701273) SHA1(f465323a1d3f2fd752c51c178fafe4cc866e28d6) )

	ROM_REGION16_BE( 0x400000*6, REGION_USER1, ROMREGION_ERASEFF ) /* data roms */
	ROM_LOAD16_BYTE( "pp2-u2.u101",  0x000000, 0x200000, CRC(85c4a2d0) SHA1(452b24b74bd0b65d2d6852486e2917f94e21ecc8) )
	ROM_LOAD16_BYTE( "pp2-u1.u101",  0x000001, 0x200000, CRC(96cbd04e) SHA1(a4e7dd61194584b3c4217674d78ab2fd96b7b2e0) )
	ROM_LOAD16_BYTE( "pp2-u2.u102",  0x400000, 0x200000, CRC(2097d88c) SHA1(7597578e6ddca00909feac35d9d7331f783b2bd6) )
	ROM_LOAD16_BYTE( "pp2-u1.u102",  0x400001, 0x200000, CRC(7a3492fb) SHA1(de72c4d10e17eaf2b7531f637b42cbb3d07819b5) )
	/* empty space, but no empty sockets on the pcb */

	ROM_REGION( 0x2000, REGION_CPU2, 0 ) /* AT89C52 */
	ROM_LOAD( "89c52.bin",  0x0000, 0x2000, CRC(9ce43ce4) SHA1(8027a3549b38e9a2e7bb8f518a0defcaf9743371) ) /* music play 1.0 */

	ROM_REGION( 0x80000, REGION_SOUND1, 0 ) /* SAM9773 sound data */
	ROM_LOAD( "pp2.um2",      0x00000, 0x80000, CRC(86814b37) SHA1(70f8a94410e362669570c39e00492c0d69de6b17) )

	ROM_REGION( 0x80000, REGION_SOUND2, 0 ) /* Oki Samples */
	ROM_LOAD( "pp2.um51",     0x00000, 0x80000, CRC(3b1b1a30) SHA1(1ea1266d280a2b96ac4ef9fe8ee7b1a5f7861672) )

	ROM_REGION( 0x80000, REGION_SOUND3, 0 ) /* Oki Samples */
	ROM_LOAD( "pp2.um53",     0x00000, 0x80000, CRC(8a29ad03) SHA1(3e9b0c86d8e3bb0b7691f68ad45431f6f9e8edbd) )
ROM_END


/***************************************************************************
    Driver init
***************************************************************************/

static void pasha2_postload(void)
{
	int i;
	cpu_setbank(1, memory_region(REGION_USER1) + pasha2_mainbank * 0x400000);
	OKIM6295_set_bank_base(0, pasha2_okibank[0] * 0x40000);
	OKIM6295_set_bank_base(1, pasha2_okibank[1] * 0x40000);
	for (i = 0; i < 0x200; i++)
		pasha2_set_color(i);
}

static DRIVER_INIT( pasha2 )
{
	pasha2_mainbank = 0;
	pasha2_okibank[0] = pasha2_okibank[1] = 0;
	pasha2_vbuffer = 0;
	memset(pasha2_palram, 0, sizeof(pasha2_palram));

	cpu_setbank(1, memory_region(REGION_USER1));
	cpu_setbank(2, memory_region(REGION_USER2));
	install_mem_read16_handler(0, 0x95744, 0x95747, pasha2_speedup_r);

	state_save_register_int  ("pasha2", 0, "vbuffer", &pasha2_vbuffer);
	state_save_register_int  ("pasha2", 0, "mainbank", &pasha2_mainbank);
	state_save_register_INT32("pasha2", 0, "okibank", pasha2_okibank, 2);
	state_save_register_UINT8("pasha2", 0, "palette", pasha2_palram, sizeof(pasha2_palram));
	state_save_register_func_postload(pasha2_postload);
}


/***************************************************************************
    Game drivers
***************************************************************************/

GAMEX( 1998, pasha2, 0, pasha2, pasha2, pasha2, ROT0, "Dong Sung", "Pasha Pasha 2", GAME_IMPERFECT_SOUND )
