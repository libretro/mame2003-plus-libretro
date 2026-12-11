/********************************************************************

 Mahjong Senpu, from MAME 0.264 (misc/mjsenpu.cpp)

 Oriental Soft, 2002

 CPU:   Hyperstone E1-32XT
 Sound: OKI M6295
 Other: 93C46 EEPROM (unused), hopper

 The control panel (mahjong panel or joystick) follows DIP switch
 "Control Type", as the port conditions of MAME.

*********************************************************************/

#include "driver.h"
#include "state.h"
#include "cpu/e132xs/e132xs.h"
#include "machine/ticket.h"

static data32_t *mjsenpu_mainram;
static UINT8 mjsenpu_pal[0x200];
static data32_t mjsenpu_vram0[0x20000 / 4];
static data32_t mjsenpu_vram1[0x20000 / 4];
static data32_t mjsenpu_nvram[0x800 / 4];
static int mjsenpu_control;
static int mjsenpu_mux;


/***************************************************************************
    Palette and video
***************************************************************************/

static void mjsenpu_set_palette(int offset)
{
	UINT16 paldata = (mjsenpu_pal[(offset * 2) + 0] << 8) | (mjsenpu_pal[(offset * 2) + 1]);
	palette_set_color(offset, pal5bit(paldata >> 0), pal5bit(paldata >> 5), pal6bit(paldata >> 10));
}

/* 8-bit handlers on the 32-bit big endian bus: one entry per byte address */
static data32_t mjsenpu_pal_r(offs_t offset, data32_t mem_mask, int high)
{
	data32_t res = 0;
	int i;
	for (i = 0; i < 4; i++)
	{
		int shift = 24 - 8 * i;
		if (!(mem_mask & (0xff << shift)))
			res |= mjsenpu_pal[((offset * 4 + i) * 2) + high] << shift;
	}
	return res;
}

static void mjsenpu_pal_w(offs_t offset, data32_t data, data32_t mem_mask, int high)
{
	int i;
	for (i = 0; i < 4; i++)
	{
		int shift = 24 - 8 * i;
		if (!(mem_mask & (0xff << shift)))
		{
			int entry = offset * 4 + i;
			mjsenpu_pal[(entry * 2) + high] = (data >> shift) & 0xff;
			mjsenpu_set_palette(entry);
		}
	}
}

static READ32_HANDLER( mjsenpu_palette_low_r )   { return mjsenpu_pal_r(offset, mem_mask, 0); }
static READ32_HANDLER( mjsenpu_palette_high_r )  { return mjsenpu_pal_r(offset, mem_mask, 1); }
static WRITE32_HANDLER( mjsenpu_palette_low_w )  { mjsenpu_pal_w(offset, data, mem_mask, 0); }
static WRITE32_HANDLER( mjsenpu_palette_high_w ) { mjsenpu_pal_w(offset, data, mem_mask, 1); }

static READ32_HANDLER( mjsenpu_vram_r )
{
	if (mjsenpu_control & 0x01) return mjsenpu_vram1[offset];
	else return mjsenpu_vram0[offset];
}

static WRITE32_HANDLER( mjsenpu_vram_w )
{
	if (mjsenpu_control & 0x01) COMBINE_DATA(&mjsenpu_vram1[offset]);
	else COMBINE_DATA(&mjsenpu_vram0[offset]);
}

static VIDEO_START( mjsenpu )
{
	return 0;
}

static VIDEO_UPDATE( mjsenpu )
{
	const data32_t *vram = (mjsenpu_control & 0x01) ? mjsenpu_vram0 : mjsenpu_vram1;
	int x, y;

	for (y = cliprect->min_y; y <= cliprect->max_y && y < 256; y++)
	{
		const data32_t *src = &vram[y * (512 / 4)];
		UINT16 *dest = (UINT16 *)bitmap->line[y];
		for (x = 0; x < 512 / 4; x++)
		{
			data32_t d = src[x];
			dest[x*4 + 2] = Machine->pens[(d & 0x000000ff)];
			dest[x*4 + 3] = Machine->pens[(d & 0x0000ff00) >> 8];
			dest[x*4 + 0] = Machine->pens[(d & 0x00ff0000) >> 16];
			dest[x*4 + 1] = Machine->pens[(d & 0xff000000) >> 24];
		}
	}
}


/***************************************************************************
    I/O
***************************************************************************/

#define MJSENPU_JOYSTICK_MODE	(!(readinputport(8) & 0x08))	/* DSW3 "Control Type" */

static WRITE32_HANDLER( mjsenpu_control_w )
{
	if (mem_mask & 0x000000ff)
		return;
	data &= 0xff;
	OKIM6295_set_bank_base(0, ((data & 0x10) >> 4) * 0x40000);
	ticket_dispenser_w(0, (data & 0x04) ? 0x80 : 0);
	coin_counter_w(0, data & 0x02);
	mjsenpu_control = data;
}

static WRITE32_HANDLER( mjsenpu_mux_w )
{
	if (!(mem_mask & 0x000000ff))
		mjsenpu_mux = data & 0xff;
}

static READ32_HANDLER( mjsenpu_muxed_inputs_r )
{
	switch (mjsenpu_mux)
	{
		case 0x80:	/* not read */
			break;
		case 0x8f:	/* in joystick mode? */
			if (MJSENPU_JOYSTICK_MODE)
				return readinputport(0) | 0xffffff00;
			return 0xffffffff;
		case 0x9e:
		case 0x9d:
		case 0x9b:
		case 0x97:
		{
			int port = (mjsenpu_mux == 0x9e) ? 1 : (mjsenpu_mux == 0x9d) ? 2 : (mjsenpu_mux == 0x9b) ? 3 : 4;
			if (!MJSENPU_JOYSTICK_MODE)
				return (readinputport(port) & 0x3f) | 0xffffffc0;
			return 0xffffffff;
		}
	}
	return 0x00000000;
}

static READ32_HANDLER( mjsenpu_in1_r )
{
	data32_t res = (readinputport(5) & 0xbb) | 0xffffff00;
	if (ticket_dispenser_0_r(0))	/* might be coin out (active high) */
		res |= 0x04;
	if (MJSENPU_JOYSTICK_MODE)
		res |= readinputport(5) & 0x40;	/* mahjong bet */
	else
		res |= 0x40;	/* unused */
	return res;
}

static READ32_HANDLER( mjsenpu_dsw1_r ) { return readinputport(6) | 0xffffff00; }
static READ32_HANDLER( mjsenpu_dsw2_r ) { return readinputport(7) | 0xffffff00; }
static READ32_HANDLER( mjsenpu_dsw3_r ) { return readinputport(8) | 0xffffff00; }

static READ32_HANDLER( mjsenpu_oki_r )
{
	return OKIM6295_status_0_r(0);
}

static WRITE32_HANDLER( mjsenpu_oki_w )
{
	if (!(mem_mask & 0x000000ff))
		OKIM6295_data_0_w(0, data & 0xff);
}

static READ32_HANDLER( mjsenpu_nvram_r ) { return mjsenpu_nvram[offset]; }
static WRITE32_HANDLER( mjsenpu_nvram_w ) { COMBINE_DATA(&mjsenpu_nvram[offset]); }


/***************************************************************************
    Memory maps
***************************************************************************/

static MEMORY_READ32_START( mjsenpu_readmem )
	{ 0x00000000, 0x001fffff, MRA32_RAM },
	{ 0x40000000, 0x401fffff, MRA32_BANK2 },	/* main game rom */
	{ 0x80000000, 0x8001ffff, mjsenpu_vram_r },
	{ 0xffc00000, 0xffc000ff, mjsenpu_palette_low_r },
	{ 0xffd00000, 0xffd000ff, mjsenpu_palette_high_r },
	{ 0xffe00000, 0xffe007ff, mjsenpu_nvram_r },
	{ 0xfff80000, 0xffffffff, MRA32_BANK1 },	/* boot rom */
MEMORY_END

static MEMORY_WRITE32_START( mjsenpu_writemem )
	{ 0x00000000, 0x001fffff, MWA32_RAM, &mjsenpu_mainram },
	{ 0x40000000, 0x401fffff, MWA32_ROM },
	{ 0x80000000, 0x8001ffff, mjsenpu_vram_w },
	{ 0xffc00000, 0xffc000ff, mjsenpu_palette_low_w },
	{ 0xffd00000, 0xffd000ff, mjsenpu_palette_high_w },
	{ 0xffe00000, 0xffe007ff, mjsenpu_nvram_w },
	{ 0xfff80000, 0xffffffff, MWA32_ROM },
MEMORY_END

static PORT_READ32_START( mjsenpu_readport )
	{ 0x4000, 0x4003, mjsenpu_muxed_inputs_r },
	{ 0x4010, 0x4013, mjsenpu_in1_r },
	{ 0x4030, 0x4033, mjsenpu_dsw1_r },
	{ 0x4040, 0x4043, mjsenpu_dsw2_r },
	{ 0x4050, 0x4053, mjsenpu_dsw3_r },
	{ 0x4070, 0x4073, mjsenpu_oki_r },
PORT_END

static PORT_WRITE32_START( mjsenpu_writeport )
	{ 0x4020, 0x4023, mjsenpu_control_w },
	{ 0x4060, 0x4063, mjsenpu_mux_w },
	{ 0x4070, 0x4073, mjsenpu_oki_w },
PORT_END


/***************************************************************************
    Input ports
    0 = MUX_8F (joystick), 1-4 = MUX_9E/9D/9B/97 (mahjong panel),
    5 = IN1, 6-8 = DSW1-3
***************************************************************************/

INPUT_PORTS_START( mjsenpu )
	PORT_START	/* MUX_8F: in joystick mode? */
	PORT_BIT( 0x01, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x02, IP_ACTIVE_LOW, IPT_JOYSTICK_UP )
	PORT_BIT( 0x04, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN )
	PORT_BIT( 0x08, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT )
	PORT_BIT( 0x10, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT )
	PORT_BIT( 0x20, IP_ACTIVE_LOW, IPT_BUTTON1 )
	PORT_BIT( 0x40, IP_ACTIVE_LOW, IPT_BUTTON2 )
	PORT_BIT( 0x80, IP_ACTIVE_LOW, IPT_BUTTON3 )

	PORT_START	/* MUX_9E */
	PORT_BITX(0x01, IP_ACTIVE_LOW, 0, "A",   KEYCODE_A,        IP_JOY_NONE )
	PORT_BITX(0x02, IP_ACTIVE_LOW, 0, "E",   KEYCODE_E,        IP_JOY_NONE )
	PORT_BITX(0x04, IP_ACTIVE_LOW, 0, "I",   KEYCODE_I,        IP_JOY_NONE )
	PORT_BITX(0x08, IP_ACTIVE_LOW, 0, "M",   KEYCODE_M,        IP_JOY_NONE )
	PORT_BITX(0x10, IP_ACTIVE_LOW, 0, "Kan", KEYCODE_LCONTROL, IP_JOY_NONE )
	PORT_BIT( 0x20, IP_ACTIVE_LOW, IPT_START1 )

	PORT_START	/* MUX_9D */
	PORT_BITX(0x01, IP_ACTIVE_LOW, 0, "B",     KEYCODE_B,        IP_JOY_NONE )
	PORT_BITX(0x02, IP_ACTIVE_LOW, 0, "F",     KEYCODE_F,        IP_JOY_NONE )
	PORT_BITX(0x04, IP_ACTIVE_LOW, 0, "J",     KEYCODE_J,        IP_JOY_NONE )
	PORT_BITX(0x08, IP_ACTIVE_LOW, 0, "N",     KEYCODE_N,        IP_JOY_NONE )
	PORT_BITX(0x10, IP_ACTIVE_LOW, 0, "Reach", KEYCODE_LSHIFT,   IP_JOY_NONE )
	PORT_BITX(0x20, IP_ACTIVE_LOW, 0, "Bet",   KEYCODE_RCONTROL, IP_JOY_NONE )

	PORT_START	/* MUX_9B */
	PORT_BITX(0x01, IP_ACTIVE_LOW, 0, "C",   KEYCODE_C,     IP_JOY_NONE )
	PORT_BITX(0x02, IP_ACTIVE_LOW, 0, "G",   KEYCODE_G,     IP_JOY_NONE )
	PORT_BITX(0x04, IP_ACTIVE_LOW, 0, "K",   KEYCODE_K,     IP_JOY_NONE )
	PORT_BITX(0x08, IP_ACTIVE_LOW, 0, "Chi", KEYCODE_SPACE, IP_JOY_NONE )
	PORT_BITX(0x10, IP_ACTIVE_LOW, 0, "Ron", KEYCODE_Z,     IP_JOY_NONE )
	PORT_BIT( 0x20, IP_ACTIVE_LOW, IPT_UNKNOWN )

	PORT_START	/* MUX_97 */
	PORT_BITX(0x01, IP_ACTIVE_LOW, 0, "D",   KEYCODE_D,    IP_JOY_NONE )
	PORT_BITX(0x02, IP_ACTIVE_LOW, 0, "H",   KEYCODE_H,    IP_JOY_NONE )
	PORT_BITX(0x04, IP_ACTIVE_LOW, 0, "L",   KEYCODE_L,    IP_JOY_NONE )
	PORT_BITX(0x08, IP_ACTIVE_LOW, 0, "Pon", KEYCODE_LALT, IP_JOY_NONE )
	PORT_BIT( 0x30, IP_ACTIVE_LOW, IPT_UNKNOWN )

	PORT_START	/* IN1 */
	PORT_BIT( 0x01, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BITX(0x02, IP_ACTIVE_LOW, 0, "Payout", KEYCODE_Q, IP_JOY_NONE )
	PORT_BIT( 0x04, IP_ACTIVE_HIGH, IPT_SPECIAL )	/* hopper, might be coin out */
	PORT_BITX(0x08, IP_ACTIVE_LOW, 0, "Book", KEYCODE_0, IP_JOY_NONE )
	PORT_SERVICE_NO_TOGGLE( 0x10, IP_ACTIVE_LOW )
	PORT_BITX(0x20, IP_ACTIVE_LOW, 0, "Memory Reset", KEYCODE_F1, IP_JOY_NONE )	/* clears stats in bookkeeping */
	PORT_BITX(0x40, IP_ACTIVE_LOW, 0, "Bet (Joystick mode)", KEYCODE_RCONTROL, IP_JOY_NONE )
	PORT_DIPNAME( 0x80, 0x80, DEF_STR( Unknown ) )	/* unused?? */
	PORT_DIPSETTING(    0x80, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )

	PORT_START	/* DSW1 */
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Coin_A ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x03, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x02, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x01, DEF_STR( 1C_3C ) )
	PORT_DIPNAME( 0x0c, 0x0c, "Note Value" )	/* used if DSW3 bit 0x02 is changed */
	PORT_DIPSETTING(    0x00, "100" )
	PORT_DIPSETTING(    0x04, "50" )
	PORT_DIPSETTING(    0x08, "10" )
	PORT_DIPSETTING(    0x0c, "5" )
	PORT_DIPNAME( 0x30, 0x30, "Ratio 2" )
	PORT_DIPSETTING(    0x00, "1:10" )
	PORT_DIPSETTING(    0x10, "1:5" )
	PORT_DIPSETTING(    0x20, "1:2" )
	PORT_DIPSETTING(    0x30, "1:1" )
	PORT_DIPNAME( 0xc0, 0xc0, "Percentage 1" )
	PORT_DIPSETTING(    0x00, "96" )
	PORT_DIPSETTING(    0x40, "92" )
	PORT_DIPSETTING(    0x80, "88" )
	PORT_DIPSETTING(    0xc0, "84" )

	PORT_START	/* DSW2 */
	PORT_DIPNAME( 0x03, 0x03, "Value 2" )
	PORT_DIPSETTING(    0x00, "5" )
	PORT_DIPSETTING(    0x01, "3" )
	PORT_DIPSETTING(    0x02, "2" )
	PORT_DIPSETTING(    0x03, "1" )
	PORT_DIPNAME( 0x04, 0x04, "Value 3" )
	PORT_DIPSETTING(    0x04, "10" )
	PORT_DIPSETTING(    0x00, "20" )
	PORT_DIPNAME( 0x08, 0x00, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(    0x08, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x10, 0x10, DEF_STR( Flip_Screen ) )
	PORT_DIPSETTING(    0x10, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0xe0, 0xe0, "Percentage 2" )
	PORT_DIPSETTING(    0x00, "60" )
	PORT_DIPSETTING(    0x20, "65" )
	PORT_DIPSETTING(    0x40, "70" )
	PORT_DIPSETTING(    0x60, "75" )
	PORT_DIPSETTING(    0x80, "80" )
	PORT_DIPSETTING(    0xa0, "85" )
	PORT_DIPSETTING(    0xc0, "90" )
	PORT_DIPSETTING(    0xe0, "95" )

	PORT_START	/* DSW3 */
	PORT_DIPNAME( 0x01, 0x01, "Credit Limit" )
	PORT_DIPSETTING(    0x01, "100" )
	PORT_DIPSETTING(    0x00, "500" )
	PORT_DIPNAME( 0x02, 0x02, "Coin Type?" )	/* uses different coinage */
	PORT_DIPSETTING(    0x02, "Coins?" )
	PORT_DIPSETTING(    0x00, "Notes?" )
	PORT_DIPNAME( 0x04, 0x04, "Hopper Type?" )
	PORT_DIPSETTING(    0x04, "Normal?" )
	PORT_DIPSETTING(    0x00, "Other?" )
	PORT_DIPNAME( 0x08, 0x08, "Control Type" )
	PORT_DIPSETTING(    0x08, "Mahjong Panel" )
	PORT_DIPSETTING(    0x00, "Joystick" )
	PORT_DIPNAME( 0x10, 0x10, "Symbol 5" )
	PORT_DIPSETTING(    0x10, "0" )
	PORT_DIPSETTING(    0x00, "1" )
	PORT_DIPNAME( 0x60, 0x60, "Percentage 3" )
	PORT_DIPSETTING(    0x00, "92" )
	PORT_DIPSETTING(    0x20, "88" )
	PORT_DIPSETTING(    0x40, "84" )
	PORT_DIPSETTING(    0x60, "80" )
	PORT_DIPNAME( 0x80, 0x80, "Symbol 6" )
	PORT_DIPSETTING(    0x80, "0" )
	PORT_DIPSETTING(    0x00, "1" )
INPUT_PORTS_END


/***************************************************************************
    Machine driver
***************************************************************************/

static NVRAM_HANDLER( mjsenpu )
{
	if (read_or_write)
		mame_fwrite(file, mjsenpu_nvram, sizeof(mjsenpu_nvram));
	else
	{
		memset(mjsenpu_nvram, 0xff, sizeof(mjsenpu_nvram));	/* DEFAULT_ALL_1 */
		if (file)
			mame_fread(file, mjsenpu_nvram, sizeof(mjsenpu_nvram));
	}
}

static MACHINE_INIT( mjsenpu )
{
	ticket_dispenser_init(50, TICKET_MOTOR_ACTIVE_LOW, TICKET_STATUS_ACTIVE_HIGH);
}

static struct OKIM6295interface mjsenpu_okim6295_interface =
{
	1,
	{ 1000000/132 },	/* 1 MHz?, pin 7 high */
	{ REGION_SOUND1 },
	{ 100 }
};

static MACHINE_DRIVER_START( mjsenpu )
	MDRV_CPU_ADD_TAG("main", E132XT, 27000000*2)	/* ?? Mhz */
	MDRV_CPU_MEMORY(mjsenpu_readmem,mjsenpu_writemem)
	MDRV_CPU_PORTS(mjsenpu_readport,mjsenpu_writeport)
	MDRV_CPU_VBLANK_INT(irq0_line_hold,1)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(0)

	MDRV_MACHINE_INIT(mjsenpu)
	MDRV_NVRAM_HANDLER(mjsenpu)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(512, 256)
	MDRV_VISIBLE_AREA(0, 512-1, 0, 256-16-1)
	MDRV_PALETTE_LENGTH(0x100)

	MDRV_VIDEO_START(mjsenpu)
	MDRV_VIDEO_UPDATE(mjsenpu)

	/* sound hardware */
	MDRV_SOUND_ADD(OKIM6295, mjsenpu_okim6295_interface)
MACHINE_DRIVER_END


/***************************************************************************
    ROMs
***************************************************************************/

ROM_START( mjsenpu )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "u1", 0x000000, 0x080000, CRC(ebfb1079) SHA1(9d676c635d5ee464df5730518399e141ebc515ed) )

	ROM_REGION32_BE( 0x200000, REGION_USER2, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD16_WORD_SWAP( "u13", 0x000000, 0x200000, CRC(a803c5a5) SHA1(61c7386a1bb6224b788de01293697d0e896839a8) )

	ROM_REGION( 0x080000, REGION_SOUND1, 0 )
	ROM_LOAD( "su2", 0x000000, 0x080000, CRC(848045d5) SHA1(4d32e1a5bd0937069dd8d50dfd8b63d4a45e40e6) )
ROM_END


/***************************************************************************
    Driver init
***************************************************************************/

/*
0000ADAE: LDHU.D L42, L38, $0
0000ADB2: LDW.A 0, L39, $23468
0000ADB8: ADDI L38, $1
0000ADBA: STHU.D L42, L38, $0
0000ADBE: CMPI L39, $0
0000ADC0: BNE $adae
   (loops for 744256 instructions)
*/
static READ32_HANDLER( mjsenpu_speedup_r )
{
	if (activecpu_get_pc() == 0xadb8)
		cpu_spinuntil_int();

	return mjsenpu_mainram[0x23468 / 4];
}

static void mjsenpu_postload(void)
{
	int i;
	OKIM6295_set_bank_base(0, ((mjsenpu_control & 0x10) >> 4) * 0x40000);
	for (i = 0; i < 0x100; i++)
		mjsenpu_set_palette(i);
}

static DRIVER_INIT( mjsenpu )
{
	cpu_setbank(1, memory_region(REGION_USER1));
	cpu_setbank(2, memory_region(REGION_USER2));
	install_mem_read32_handler(0, 0x23468, 0x2346b, mjsenpu_speedup_r);

	memset(mjsenpu_pal, 0, sizeof(mjsenpu_pal));
	memset(mjsenpu_vram0, 0, sizeof(mjsenpu_vram0));
	memset(mjsenpu_vram1, 0, sizeof(mjsenpu_vram1));
	mjsenpu_control = 0;
	mjsenpu_mux = 0;

	state_save_register_UINT8 ("mjsenpu", 0, "pal", mjsenpu_pal, sizeof(mjsenpu_pal));
	state_save_register_UINT32("mjsenpu", 0, "vram0", mjsenpu_vram0, 0x20000 / 4);
	state_save_register_UINT32("mjsenpu", 0, "vram1", mjsenpu_vram1, 0x20000 / 4);
	state_save_register_UINT32("mjsenpu", 0, "nvram", mjsenpu_nvram, 0x800 / 4);
	state_save_register_int   ("mjsenpu", 0, "control", &mjsenpu_control);
	state_save_register_int   ("mjsenpu", 0, "mux", &mjsenpu_mux);
	state_save_register_func_postload(mjsenpu_postload);
}


/***************************************************************************
    Game drivers
***************************************************************************/

GAME( 2002, mjsenpu, 0, mjsenpu, mjsenpu, mjsenpu, ROT0, "Oriental Soft", "Mahjong Senpu" )
