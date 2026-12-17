/********************************************************************

 F-E1-32 driver (F2 System), from MAME 0.264 (f32/f-32.cpp)

 Supported Games      PCB-ID
 ----------------------------------
 Mosaic               F-E1-32-009
 Royal Poker 2        F-E1-32N-COM9e

 driver by Pierpaolo Prazzoli

 Royal Poker 2 is marked non-working, as in MAME: the machine soft-locks
 when attempting to use either settings-save option in the service menu.
 Its lamps and hopper are not connected.

*********************************************************************/

#include "driver.h"
#include "state.h"
#include "cpu/e132xs/e132xs.h"
#include "machine/eeprom.h"

static data32_t *f32_videoram;
static data32_t *royalpk2_nvram;
static int royalpk2_protection_index;
static int royalpk2_protection_response_byte;
static int royalpk2_protection_response_bit;
static int royalpk2_okibank;


/***************************************************************************
    Video (RGB555 bitmap, two pixels per dword)
***************************************************************************/

static PALETTE_INIT( f32 )
{
	int i;
	for (i = 0; i < 0x8000; i++)
		palette_set_color(i, pal5bit(i >> 10), pal5bit(i >> 5), pal5bit(i));
}

static VIDEO_START( f32 )
{
	return 0;
}

static VIDEO_UPDATE( f32 )
{
	int offs;

	for (offs = 0; offs < 0x10000; offs++)
	{
		int y = offs >> 8;
		int x = offs & 0xff;

		if ((x < 0xa0) && (y < 0xe0) && y >= cliprect->min_y && y <= cliprect->max_y)
		{
			UINT16 *dest = (UINT16 *)bitmap->line[y];
			dest[(x * 2) + 0] = Machine->pens[(f32_videoram[offs] >> 16) & 0x7fff];
			dest[(x * 2) + 1] = Machine->pens[(f32_videoram[offs] >>  0) & 0x7fff];
		}
	}
}


/***************************************************************************
    EEPROM (93C46, 16-bit) and NVRAM
***************************************************************************/

static WRITE32_HANDLER( f32_eeprom_clk_w )
{
	EEPROM_set_clock_line((data & 1) ? ASSERT_LINE : CLEAR_LINE);
}

static WRITE32_HANDLER( f32_eeprom_cs_w )
{
	EEPROM_set_cs_line((data & 1) ? CLEAR_LINE : ASSERT_LINE);
}

static WRITE32_HANDLER( f32_eeprom_di_w )
{
	EEPROM_write_bit(data & 1);
}

static NVRAM_HANDLER( mosaicf2 )
{
	if (read_or_write)
		EEPROM_save(file);
	else
	{
		EEPROM_init(&eeprom_interface_93C46);
		if (file)
			EEPROM_load(file);
	}
}

static NVRAM_HANDLER( royalpk2 )
{
	if (read_or_write)
	{
		EEPROM_save(file);
		mame_fwrite(file, royalpk2_nvram, 0x200);
	}
	else
	{
		EEPROM_init(&eeprom_interface_93C46);
		memset(royalpk2_nvram, 0, 0x200);	/* DEFAULT_ALL_0 */
		if (file)
		{
			EEPROM_load(file);
			mame_fread(file, royalpk2_nvram, 0x200);
		}
	}
}


/***************************************************************************
    Sound
***************************************************************************/

static READ32_HANDLER( f32_oki_r )
{
	return OKIM6295_status_0_r(0);
}

static WRITE32_HANDLER( f32_oki_w )
{
	if (!(mem_mask & 0x000000ff))
		OKIM6295_data_0_w(0, data & 0xff);
}

static READ32_HANDLER( f32_ym_status_r )
{
	return YM2151_status_port_0_r(0);
}

static WRITE32_HANDLER( f32_ym_data_w )
{
	if (!(mem_mask & 0x000000ff))
		YM2151_data_port_0_w(0, data & 0xff);
}

static WRITE32_HANDLER( f32_ym_address_w )
{
	if (!(mem_mask & 0x000000ff))
		YM2151_register_port_0_w(0, data & 0xff);
}

/* Royal Poker 2: 0x00000-0x1ffff fixed, 0x20000-0x3ffff banked (TODO in MAME:
   double check). REGION_SOUND2 holds the four 0x40000 views of the samples */
static WRITE32_HANDLER( royalpk2_oki_bank_w )
{
	if (!(mem_mask & 0x000000ff))
	{
		royalpk2_okibank = data & 0x03;
		OKIM6295_set_bank_base(0, royalpk2_okibank * 0x40000);
	}
}


/***************************************************************************
    Inputs
***************************************************************************/

static READ32_HANDLER( f32_p1_r )
{
	return (readinputport(0) << 16) | 0xffff;
}

static UINT32 f32_system_p2(void)
{
	UINT32 res = (readinputport(2) << 16) | readinputport(1);
	if (cpu_getvblank())
		res &= ~0x8000;	/* vblank, active low */
	return res;
}

static READ32_HANDLER( mosaicf2_system_p2_r )
{
	UINT32 pc = activecpu_get_pc();
	if (pc == 0x000379de || pc == 0x000379cc)
		activecpu_adjust_icount(-100);
	return f32_system_p2();
}

static READ32_HANDLER( mosaicf2_eeprom_r )
{
	return EEPROM_read_bit();
}

static READ32_HANDLER( royalpk2_system_p2_r )
{
	UINT32 res = (readinputport(2) << 16) | readinputport(1);
	if (cpu_getvblank())
		res &= ~0x00800000;	/* vblank, active low */
	else if (activecpu_get_pc() == 0x3e190 && !(activecpu_get_reg(E132XS_FCR) & (1 << 29)))
	{
		/* idle loop waiting for the start of vblank, which is also when the
		   vblank interrupt (INT2) comes: sleep until then */
		cpu_spinuntil_int();
	}
	return res;
}

static READ32_HANDLER( royalpk2_eeprom_r )
{
	return EEPROM_read_bit() << 7;
}


/***************************************************************************
    Royal Poker 2 protection
***************************************************************************/

static WRITE32_HANDLER( royalpk2_protection_seed_w )
{
	if ((royalpk2_protection_index % 2) == 0)
		royalpk2_protection_response_byte = 0x85;
	else
		royalpk2_protection_response_byte = 0x81;

	royalpk2_protection_index++;
	royalpk2_protection_response_bit = 7;
}

static READ32_HANDLER( royalpk2_protection_response_r )
{
	UINT32 data = ((royalpk2_protection_response_byte >> royalpk2_protection_response_bit) & 1) << 6;

	if (royalpk2_protection_response_bit > 0)
		royalpk2_protection_response_bit--;

	return data;
}

static READ32_HANDLER( royalpk2_nvram_r )
{
	return royalpk2_nvram[offset];
}

static WRITE32_HANDLER( royalpk2_nvram_w )
{
	COMBINE_DATA(&royalpk2_nvram[offset]);
}


/***************************************************************************
    Memory maps
***************************************************************************/

static ADDRESS_MAP_START( mosaicf2_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x001fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM)
	AM_RANGE(0x40000000, 0x4003ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&f32_videoram)
	AM_RANGE(0x80000000, 0x80ffffff) AM_READWRITE(MRA32_BANK2, MWA32_ROM)
	AM_RANGE(0xfff00000, 0xffffffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)
ADDRESS_MAP_END

static ADDRESS_MAP_START( mosaicf2_portmap, ADDRESS_SPACE_IO, 32 )
	AM_RANGE(0x4000, 0x4003) AM_READ(f32_oki_r)
	AM_RANGE(0x4810, 0x4813) AM_READ(f32_ym_status_r)
	AM_RANGE(0x5000, 0x5003) AM_READ(f32_p1_r)
	AM_RANGE(0x5200, 0x5203) AM_READ(mosaicf2_system_p2_r)
	AM_RANGE(0x5400, 0x5403) AM_READ(mosaicf2_eeprom_r)
	AM_RANGE(0x6000, 0x6003) AM_WRITE(f32_oki_w)
	AM_RANGE(0x6800, 0x6803) AM_WRITE(f32_ym_data_w)
	AM_RANGE(0x6810, 0x6813) AM_WRITE(f32_ym_address_w)
	AM_RANGE(0x7000, 0x7003) AM_WRITE(f32_eeprom_clk_w)
	AM_RANGE(0x7200, 0x7203) AM_WRITE(f32_eeprom_cs_w)
	AM_RANGE(0x7400, 0x7403) AM_WRITE(f32_eeprom_di_w)
ADDRESS_MAP_END

static ADDRESS_MAP_START( royalpk2_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x003fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM)
	AM_RANGE(0x40000000, 0x4003ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&f32_videoram)
	AM_RANGE(0x80000000, 0x807fffff) AM_READWRITE(MRA32_BANK2, MWA32_ROM)
	AM_RANGE(0xfff00000, 0xffffffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)
ADDRESS_MAP_END

static ADDRESS_MAP_START( royalpk2_portmap, ADDRESS_SPACE_IO, 32 )
	AM_RANGE(0x4600, 0x4603) AM_READ(f32_oki_r)
	AM_RANGE(0x4800, 0x4803) AM_READ(f32_p1_r)
	AM_RANGE(0x4900, 0x4903) AM_READ(royalpk2_system_p2_r)
	AM_RANGE(0x4a00, 0x4a03) AM_READ(royalpk2_eeprom_r)
	AM_RANGE(0x4b00, 0x4b03) AM_READ(royalpk2_protection_response_r)
	AM_RANGE(0x6000, 0x61ff) AM_READWRITE(royalpk2_nvram_r, royalpk2_nvram_w)
	AM_RANGE(0x6600, 0x6603) AM_WRITE(f32_oki_w)
	AM_RANGE(0x6800, 0x6803) AM_WRITE(f32_eeprom_clk_w)
	AM_RANGE(0x6900, 0x6903) AM_WRITE(f32_eeprom_cs_w)
	AM_RANGE(0x6a00, 0x6a03) AM_WRITE(f32_eeprom_di_w)
	AM_RANGE(0x6c00, 0x6c03) AM_WRITE(royalpk2_oki_bank_w)
	AM_RANGE(0x6d00, 0x6d03) AM_WRITE(royalpk2_protection_seed_w)
	AM_RANGE(0x7000, 0x7403) AM_WRITE(MWA32_NOP)	/* lamps */
ADDRESS_MAP_END


/***************************************************************************
    Input ports (16-bit halves of the 32-bit ports)
    0 = P1 bits 16-31, 1 = SYSTEM_P2 bits 0-15, 2 = SYSTEM_P2 bits 16-31
***************************************************************************/

INPUT_PORTS_START( mosaicf2 )
	PORT_START	/* P1 (bits 16-31) */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* SYSTEM_P2 (bits 0-15) */
	PORT_BIT( 0x00ff, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_SERVICE_NO_TOGGLE( 0x0400, IP_ACTIVE_LOW )
	PORT_BIT( 0x7800, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_SPECIAL )	/* vblank */

	PORT_START	/* SYSTEM_P2 (bits 16-31) */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER2 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER2 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_UNUSED )
INPUT_PORTS_END

INPUT_PORTS_START( royalpk2 )
	PORT_START	/* P1 (bits 16-31) */
	PORT_BITX(0x0001, IP_ACTIVE_LOW, IPT_BUTTON1, "High", KEYCODE_A, IP_JOY_DEFAULT )
	PORT_BITX(0x0002, IP_ACTIVE_LOW, IPT_BUTTON2, "Low", KEYCODE_S, IP_JOY_DEFAULT )
	PORT_BITX(0x0004, IP_ACTIVE_LOW, IPT_BUTTON3, "Payout", KEYCODE_Q, IP_JOY_DEFAULT )
	PORT_BITX(0x0008, IP_ACTIVE_LOW, IPT_BUTTON4, "Double Up", KEYCODE_D, IP_JOY_DEFAULT )
	PORT_BITX(0x0010, IP_ACTIVE_LOW, IPT_BUTTON5, "Bet", KEYCODE_M, IP_JOY_DEFAULT )
	PORT_BITX(0x0020, IP_ACTIVE_LOW, IPT_BUTTON6, "Max Bet", KEYCODE_N, IP_JOY_DEFAULT )
	PORT_BITX(0x0040, IP_ACTIVE_LOW, IPT_BUTTON7, "Change", KEYCODE_B, IP_JOY_DEFAULT )
	PORT_BITX(0x0080, IP_ACTIVE_LOW, IPT_BUTTON8, "Gift", KEYCODE_G, IP_JOY_DEFAULT )
	PORT_BITX(0x0100, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2, "Hold 1", KEYCODE_Z, IP_JOY_DEFAULT )
	PORT_BITX(0x0200, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2, "Hold 2", KEYCODE_X, IP_JOY_DEFAULT )
	PORT_BITX(0x0400, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2, "Hold 3", KEYCODE_C, IP_JOY_DEFAULT )
	PORT_BITX(0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2, "Hold 4", KEYCODE_V, IP_JOY_DEFAULT )
	PORT_BITX(0x1000, IP_ACTIVE_LOW, IPT_BUTTON5 | IPF_PLAYER2, "Hold 5", KEYCODE_B, IP_JOY_DEFAULT )
	PORT_BITX(0x2000, IP_ACTIVE_LOW, IPT_BUTTON6 | IPF_PLAYER2, "Cancel", KEYCODE_N, IP_JOY_DEFAULT )
	PORT_BITX(0x4000, IP_ACTIVE_LOW, IPT_BUTTON9, "Staff Call", KEYCODE_W, IP_JOY_DEFAULT )
	PORT_BITX(0x8000, IP_ACTIVE_LOW, IPT_START1, "Start/Deal/Draw", KEYCODE_1, IP_JOY_DEFAULT )

	PORT_START	/* SYSTEM_P2 (bits 0-15) */
	PORT_BIT( 0xffff, IP_ACTIVE_LOW, IPT_UNKNOWN )

	PORT_START	/* SYSTEM_P2 (bits 16-31) */
	PORT_BITX(0x0001, IP_ACTIVE_LOW, IPT_BUTTON7 | IPF_PLAYER2, "Half Double", KEYCODE_H, IP_JOY_DEFAULT )
	PORT_BITX(0x0002, IP_ACTIVE_LOW, IPT_BUTTON8 | IPF_PLAYER2, "2x Double", KEYCODE_4, IP_JOY_DEFAULT )
	PORT_BITX(0x0004, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER3, "Credit Clear", KEYCODE_E, IP_JOY_DEFAULT )
	PORT_BITX(0x0008, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER3, "Credit Pay Out", KEYCODE_R, IP_JOY_DEFAULT )
	PORT_BITX(0x0010, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER3, "Income", KEYCODE_T, IP_JOY_DEFAULT )
	PORT_BITX(0x0020, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER3, "Income Clear", KEYCODE_Y, IP_JOY_DEFAULT )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_SPECIAL )	/* vblank */
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BITX(0x0800, IP_ACTIVE_LOW, IPT_BUTTON5 | IPF_PLAYER3, "Medal Clear", KEYCODE_U, IP_JOY_DEFAULT )
	PORT_BITX(0x1000, IP_ACTIVE_LOW, IPT_BUTTON6 | IPF_PLAYER3, "Operator Gift", KEYCODE_I, IP_JOY_DEFAULT )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_SPECIAL )	/* hopper status (not connected, as in MAME) */
	PORT_BITX(0x4000, IP_ACTIVE_LOW, IPT_BUTTON7 | IPF_PLAYER3, "Over Flow", KEYCODE_O, IP_JOY_DEFAULT )
	PORT_BITX(0x8000, IP_ACTIVE_LOW, IPT_BUTTON8 | IPF_PLAYER3, "Medal Empty", KEYCODE_L, IP_JOY_DEFAULT )
INPUT_PORTS_END


/***************************************************************************
    Machine drivers
***************************************************************************/

static MACHINE_INIT( royalpk2 )
{
	royalpk2_protection_index = 0;
	royalpk2_protection_response_byte = 0;
	royalpk2_protection_response_bit = 0;
}

static struct YM2151interface mosaicf2_ym2151_interface =
{
	1,
	14318181/4,		/* 3.579545 MHz */
	{ YM3012_VOL(100,MIXER_PAN_LEFT,100,MIXER_PAN_RIGHT) },
	{ 0 }
};

static struct OKIM6295interface mosaicf2_okim6295_interface =
{
	1,
	{ 14318181/8/132 },	/* 1.7897725 MHz, pin 7 high */
	{ REGION_SOUND1 },
	{ 100 }
};

static struct OKIM6295interface royalpk2_okim6295_interface =
{
	1,
	{ 14318181/8/132 },	/* 1.7897725 MHz, pin 7 high */
	{ REGION_SOUND2 },
	{ 100 }
};

static MACHINE_DRIVER_START( mosaicf2 )
	MDRV_CPU_ADD_TAG("main", E132XN, 20000000*4)	/* 4x internal multiplier */
	MDRV_CPU_PROGRAM_MAP(mosaicf2_map, 0)
	MDRV_CPU_IO_MAP(mosaicf2_portmap, 0)
	MDRV_CPU_VBLANK_INT(irq0_line_hold,1)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(2500)	/* not accurate */

	MDRV_NVRAM_HANDLER(mosaicf2)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(512, 512)
	MDRV_VISIBLE_AREA(0, 319, 0, 223)
	MDRV_PALETTE_LENGTH(0x8000)

	MDRV_PALETTE_INIT(f32)
	MDRV_VIDEO_START(f32)
	MDRV_VIDEO_UPDATE(f32)

	/* sound hardware */
	MDRV_SOUND_ATTRIBUTES(SOUND_SUPPORTS_STEREO)
	MDRV_SOUND_ADD(YM2151, mosaicf2_ym2151_interface)
	MDRV_SOUND_ADD(OKIM6295, mosaicf2_okim6295_interface)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( royalpk2 )
	MDRV_CPU_ADD_TAG("main", GMS30C2132, 50000000)	/* 50 MHz */
	MDRV_CPU_PROGRAM_MAP(royalpk2_map, 0)
	MDRV_CPU_IO_MAP(royalpk2_portmap, 0)
	MDRV_CPU_VBLANK_INT(irq1_line_hold,1)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(2500)	/* not accurate */

	MDRV_MACHINE_INIT(royalpk2)
	MDRV_NVRAM_HANDLER(royalpk2)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(512, 512)
	MDRV_VISIBLE_AREA(0, 319, 0, 223)
	MDRV_PALETTE_LENGTH(0x8000)

	MDRV_PALETTE_INIT(f32)
	MDRV_VIDEO_START(f32)
	MDRV_VIDEO_UPDATE(f32)

	/* sound hardware */
	MDRV_SOUND_ADD(OKIM6295, royalpk2_okim6295_interface)
MACHINE_DRIVER_END


/***************************************************************************
    ROMs
***************************************************************************/

ROM_START( mosaicf2 ) /* Released October 1999 */
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x100000, REGION_USER1, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* 0 - 0x80000 empty */
	ROM_LOAD( "rom1.bin",            0x80000, 0x080000, CRC(fceb6f83) SHA1(b98afb477627c3b2d584c0f0fb26c4dd5b1a31e2) )

	ROM_REGION32_BE( 0x1000000, REGION_USER2, 0 )  /* gfx data */
	ROM_LOAD32_WORD_SWAP( "u00.bin", 0x000000, 0x200000, CRC(a2329675) SHA1(bff8974fab9120274821c9c9646744317f47c79c) )
	ROM_LOAD32_WORD_SWAP( "l00.bin", 0x000002, 0x200000, CRC(d96fe93b) SHA1(005d9889077825fc0e308d2981f6fca5e6b51fe8) )
	ROM_LOAD32_WORD_SWAP( "u01.bin", 0x400000, 0x200000, CRC(6379e73f) SHA1(fe5abafbcbd828795cb06a08763fae1bbe2a75ad) )
	ROM_LOAD32_WORD_SWAP( "l01.bin", 0x400002, 0x200000, CRC(a269ea82) SHA1(d962a8b3293c6f46dbefa49859b2b3e594e7a386) )
	ROM_LOAD32_WORD_SWAP( "u02.bin", 0x800000, 0x200000, CRC(c17f95cd) SHA1(1c701185be138b615d2851866288647f40809c28) )
	ROM_LOAD32_WORD_SWAP( "l02.bin", 0x800002, 0x200000, CRC(69cd9c5c) SHA1(6b4d204a6ab5f36dfba9053bb3be2d094fcfdd00) )
	ROM_LOAD32_WORD_SWAP( "u03.bin", 0xc00000, 0x200000, CRC(0e47df20) SHA1(6f6c3e7fc8c99db7ddc73d8d10a661373bb72a1a) )
	ROM_LOAD32_WORD_SWAP( "l03.bin", 0xc00002, 0x200000, CRC(d79f6ca8) SHA1(4735dda9269aa05ba1251d335dc73914f5cb43b0) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "snd.bin",             0x000000, 0x040000, CRC(4584589c) SHA1(5f9824724f840767c3dc1dc04b203ddf3d78b84c) )
ROM_END

ROM_START( royalpk2 )
	ROM_REGION32_BE( 0x400000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x100000, REGION_USER1, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* 0 - 0x80000 empty */
	ROM_LOAD( "prog1",            0x80000, 0x080000, CRC(e1546304) SHA1(b628b347ba7fbbae948e98e72aa5ea190c5d0f2b) )

	ROM_REGION32_BE( 0x800000, REGION_USER2, 0 )  /* gfx data */
	ROM_LOAD32_WORD_SWAP( "1.u00", 0x000000, 0x200000, CRC(b397a805) SHA1(3fafa8533c793f41d0567b76667d3f3478eb9c1d) )
	ROM_LOAD32_WORD_SWAP( "2.l00", 0x000002, 0x200000, CRC(83a67d20) SHA1(9bf4c3da0cd1aab2488f260f694493d8ee25883e) )
	ROM_LOAD32_WORD_SWAP( "3.u01", 0x400000, 0x200000, CRC(f7b9d508) SHA1(5d98687c6cf158df8134d88d3726778d3762b411) )
	ROM_LOAD32_WORD_SWAP( "4.l01", 0x400002, 0x200000, CRC(dcff4960) SHA1(f742c7a3b62262c4b0210db9df03f51b3f600bf2) )

	ROM_REGION( 0x80000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "snd2",             0x000000, 0x080000, CRC(f25e3315) SHA1(ce5350ecba6769b17bb01d82b55f26ded4d51773) )

	ROM_REGION( 0x100000, REGION_SOUND2, ROMREGION_ERASE00 ) /* the four banked views, built at init */
ROM_END


/***************************************************************************
    Driver init
***************************************************************************/

static DRIVER_INIT( mosaicf2 )
{
	memory_set_bankptr(1, memory_region(REGION_USER1));
	memory_set_bankptr(2, memory_region(REGION_USER2));
}

static void royalpk2_postload(void)
{
	OKIM6295_set_bank_base(0, royalpk2_okibank * 0x40000);
}

static DRIVER_INIT( royalpk2 )
{
	UINT8 *src = memory_region(REGION_SOUND1);
	UINT8 *dst = memory_region(REGION_SOUND2);
	int bank;

	memory_set_bankptr(1, memory_region(REGION_USER1));
	memory_set_bankptr(2, memory_region(REGION_USER2));

	/* OKI space: 0x00000-0x1ffff fixed, 0x20000-0x3ffff = bank (0x20000 each) */
	for (bank = 0; bank < 4; bank++)
	{
		memcpy(dst + bank * 0x40000, src, 0x20000);
		memcpy(dst + bank * 0x40000 + 0x20000, src + bank * 0x20000, 0x20000);
	}

	royalpk2_nvram = auto_malloc(0x200);
	memset(royalpk2_nvram, 0, 0x200);
	state_save_register_UINT32("royalpk2", 0, "nvram", royalpk2_nvram, 0x200 / 4);
	state_save_register_int   ("royalpk2", 0, "protection_index", &royalpk2_protection_index);
	state_save_register_int   ("royalpk2", 0, "protection_response_byte", &royalpk2_protection_response_byte);
	state_save_register_int   ("royalpk2", 0, "protection_response_bit", &royalpk2_protection_response_bit);
	royalpk2_okibank = 0;
	state_save_register_int   ("royalpk2", 0, "okibank", &royalpk2_okibank);
	state_save_register_func_postload(royalpk2_postload);
}


/***************************************************************************
    Game drivers
***************************************************************************/

GAME ( 1999, mosaicf2, 0, mosaicf2, mosaicf2, mosaicf2, ROT0, "F2 System", "Mosaic (F2 System)" )
GAMEX( 1999, royalpk2, 0, royalpk2, royalpk2, royalpk2, ROT0, "F2 System", "Royal Poker 2 (Network version 3.12)", GAME_NOT_WORKING )
