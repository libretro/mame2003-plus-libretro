/********************************************************************

 Eolith 32 bits hardware: Gradation 2D system

 Ported from current MAME (eolith.cpp, driver by Tomasz Slanina and
 Pierpaolo Prazzoli).

 Main CPU:  Hyperstone E1-32N @ 45 or 50 MHz
 Sound CPU: 80c301 / AT89c52 (8032), with banked music data
 Sound:     QS1000 (General MIDI player, with its own 8052) fed by the
            sound CPU through its serial port
 Video:     16 bit true colour, two 320x240 (stride 336) frame buffers
 EEPROM:    93C66 (8-bit)

 The serial link between the sound CPU and the QS1000 is passed byte by
 byte here (the 8051 core of this emulator works at the byte level),
 where MAME passes it bit by bit with a perfect CPU quantum.

 Games whose sound MCU (AT89c52) is protected use, as in MAME, the first
 2K of the program of an unprotected set, and the main program is patched
 to skip the extra MCU check.

*********************************************************************/

#include "driver.h"
#include "state.h"
#include "cpu/e132xs/e132xs.h"
#include "cpu/i8051/i8051.h"
#include "machine/eeprom.h"
#include "sndhrdw/qs1000.h"

static data16_t *eolith_vram;
static int eolith_buffer;
static int eolith_coin_counter_bit;

static UINT32 eolith_speedup_address;
static UINT32 eolith_speedup_address2;
static int eolith_speedup_resume_scanline;
static int eolith_stealsee;

static int eolith_soundlatch;
static int eolith_sndbank;
static int eolith_sound_txd;

/* serial bytes from the sound CPU to the QS1000 */
#define EOLITH_SERIAL_FIFO	64
static UINT8 eolith_serial_fifo[EOLITH_SERIAL_FIFO];
static int eolith_serial_head, eolith_serial_count;

/***************************************************************************
    EEPROM (93C66, 8-bit)
***************************************************************************/

static struct EEPROM_interface eeprom_interface_93C66_8bit =
{
	9,				/* address bits */
	8,				/* data bits */
	"*110",			/* read         1 10 aaaaaaaaa */
	"*101",			/* write        1 01 aaaaaaaaa dddddddd */
	"*111",			/* erase        1 11 aaaaaaaaa */
	"*10000xxxxxxx",	/* lock         1 00 00xxxxxxx */
	"*10011xxxxxxx",	/* unlock       1 00 11xxxxxxx */
};

static NVRAM_HANDLER( eolith )
{
	if (read_or_write)
		EEPROM_save(file);
	else
	{
		EEPROM_init(&eeprom_interface_93C66_8bit);
		if (file)
			EEPROM_load(file);
	}
}

/***************************************************************************
    Speedup (as in MAME's eolith_speedup.cpp)
***************************************************************************/

static const struct
{
	const char *name;
	UINT32 speedup_address;
	UINT32 speedup_address2;
	int speedup_resume_scanline;
} eolith_speedup_table[] =
{
	{ "linkypip", 0x4000825c, 0xffffffff, 240 },
	{ "ironfort", 0x40020854, 0xffffffff, 240 },
	{ "ironfortc",0x40020234, 0xffffffff, 240 },
	{ "hidnctch", 0x4000bba0, 0xffffffff, 240 },
	{ "hidnctcha",0x4000bba0, 0xffffffff, 240 },
	{ "raccoon",  0x40008204, 0xffffffff, 240 },
	{ "puzzlekg", 0x40029458, 0xffffffff, 240 },
	{ "hidctch2", 0x40009524, 0xffffffff, 240 },
	{ "hidctch2a",0x40029b58, 0xffffffff, 240 },
	{ "landbrk",  0x40023574, 0xffffffff, 240 },
	{ "landbrka", 0x4002446c, 0xffffffff, 240 },
	{ "landbrkb", 0x40023b28, 0xffffffff, 240 },
	{ "nhidctch", 0x40012778, 0xffffffff, 240 },
	{ "hidctch3", 0x4001f6a0, 0xffffffff, 240 },
	{ "fort2b",   0x000081e0, 0xffffffff, 240 },
	{ "fort2ba",  0x000081e0, 0xffffffff, 240 },
	{ "penfan",   0x4001fa66, 0xffffffff, 240 },
	{ "penfana",  0x4001fab6, 0xffffffff, 240 },
	{ "candy",    0x4001990c, 0xffffffff, 240 },
	{ "hidnc2k",  0x40016824, 0xffffffff, 240 },
	/* eolith16.cpp */
	{ "klondkp",  0x0001a046, 0xffffffff, 240 },
	/* vegaeo.cpp */
	{ "crazywar", 0x00008cf8, 0xffffffff, 240 },
	{ 0 }
};

static void eolith_init_speedup(void)
{
	int i;

	eolith_speedup_address = 0xffffffff;
	eolith_speedup_address2 = 0xffffffff;
	eolith_speedup_resume_scanline = 0;

	for (i = 0; eolith_speedup_table[i].name; i++)
		if (strcmp(Machine->gamedrv->name, eolith_speedup_table[i].name) == 0)
		{
			eolith_speedup_address = eolith_speedup_table[i].speedup_address;
			eolith_speedup_address2 = eolith_speedup_table[i].speedup_address2;
			eolith_speedup_resume_scanline = eolith_speedup_table[i].speedup_resume_scanline;
			break;
		}
}

static int eolith_vblank(void)
{
	return cpu_getscanline() >= 240;
}

static void eolith_speedup_read(void)
{
	/* idle until the resume scanline, outside vblank */
	if (!eolith_vblank() && cpu_getscanline() < eolith_speedup_resume_scanline)
	{
		UINT32 pc = activecpu_get_pc();
		if (pc == eolith_speedup_address || pc == eolith_speedup_address2)
			cpu_spinuntil_trigger(1000);
	}
}

static void eolith_resume_cb(int param)
{
	cpu_trigger(1000);
}

static INTERRUPT_GEN( eolith_vblank_start )
{
	/* MAME's scanline timer fires the trigger at the resume scanline (240);
	   on the boards whose visible area ends earlier (KlonDike+), wait for it */
	if (Machine->visible_area.max_y >= 239)
		cpu_trigger(1000);
	else
		timer_set(cpu_getscanlinetime(240), 0, eolith_resume_cb);
}

/***************************************************************************
    Main CPU
***************************************************************************/

static READ32_HANDLER( eolith_custom_r )
{
	/*
	    bit 3 = eeprom bit
	    bit 6 = vblank flag
	    bits 8 and 9 = random (as in MAME)
	*/
	UINT32 in0;
	int vbl;

	if (eolith_stealsee)
	{
		/* stealsee_speedup_vblank_r */
		if (activecpu_get_pc() == 0x400081ec && !eolith_vblank())
			activecpu_adjust_icount(-500);
	}
	else
		eolith_speedup_read();

	vbl = eolith_vblank();
	in0 = readinputport(0) | (readinputport(1) << 16);
	in0 &= ~(0x08 | 0x40);
	in0 |= EEPROM_read_bit() << 3;
	if (!vbl)
		in0 |= 0x40;	/* active low */

	return (in0 & ~0x300) | (mame_rand() & 0x300);
}

static WRITE32_HANDLER( systemcontrol_w )
{
	eolith_buffer = (data & 0x80) >> 7;
	coin_counter_w(0, data & eolith_coin_counter_bit);
	set_led_status(0, data & 1);

	/* EEPROMOUT: same order as the MAME port fields (cs, clk, di) */
	EEPROM_set_cs_line((data & 0x02) ? CLEAR_LINE : ASSERT_LINE);
	EEPROM_set_clock_line((data & 0x04) ? ASSERT_LINE : CLEAR_LINE);
	EEPROM_write_bit((data & 0x08) ? 1 : 0);
}

static void eolith_soundlatch_cb(int data)
{
	eolith_soundlatch = data;
	cpunum_set_input_line(1, I8051_INT0_LINE, ASSERT_LINE);
}

static WRITE32_HANDLER( eolith_soundlatch_w )
{
	if (!(mem_mask & 0xff))
		timer_set(TIME_NOW, data & 0xff, eolith_soundlatch_cb);
}

static READ32_HANDLER( eolith_dsw_r )
{
	return readinputport(2);
}

static void eolith_vram_word_w(offs_t offset, data16_t data)
{
	/* only full 16-bit writes, and bit 15 clear (transparent pixels skipped) */
	if (~data & 0x8000)
		eolith_vram[offset + (0x40000/2) * eolith_buffer] = data;
}

static READ32_HANDLER( eolith_vram_r )
{
	data16_t *v = &eolith_vram[offset * 2 + (0x40000/2) * eolith_buffer];
	return (v[0] << 16) | v[1];
}

static WRITE32_HANDLER( eolith_vram_w )
{
	if (!(mem_mask & 0xffff0000))
		eolith_vram_word_w(offset * 2, data >> 16);
	if (!(mem_mask & 0x0000ffff))
		eolith_vram_word_w(offset * 2 + 1, data & 0xffff);
}

/* Hidden Catch 3 pens */
static READ32_HANDLER( hidctch3_pen1_r )
{
	return readinputport(3) + readinputport(4) * 168 * 2;
}

static READ32_HANDLER( hidctch3_pen2_r )
{
	return readinputport(5) + readinputport(6) * 168 * 2;
}

static ADDRESS_MAP_START( eolith_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x001fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM)	/* fort2b wants ram here */
	AM_RANGE(0x40000000, 0x401fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM)
	AM_RANGE(0x90000000, 0x9003ffff) AM_READWRITE(eolith_vram_r, eolith_vram_w)
	AM_RANGE(0xfc000000, 0xfc000003) AM_READ(eolith_custom_r)
	AM_RANGE(0xfc400000, 0xfc400003) AM_WRITE(systemcontrol_w)
	AM_RANGE(0xfc800000, 0xfc800003) AM_WRITE(eolith_soundlatch_w)
	AM_RANGE(0xfca00000, 0xfca00003) AM_READ(eolith_dsw_r)
	AM_RANGE(0xfcc00000, 0xfcc0005b) AM_WRITE(MWA32_NOP)	/* crt registers ? */
	AM_RANGE(0xfd000000, 0xfeffffff) AM_READWRITE(MRA32_BANK2, MWA32_ROM)
	AM_RANGE(0xfff80000, 0xffffffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)
ADDRESS_MAP_END

/***************************************************************************
    Sound CPU (8032)
***************************************************************************/

static READ8_HANDLER( eolith_sound_movx_r )
{
	if (offset < 0x8000)
		return memory_region(REGION_SOUND2)[(eolith_sndbank * 0x8000 + offset) % memory_region_length(REGION_SOUND2)];

	if (offset == 0x8000)
	{
		/* reading the latch acknowledges it */
		cpunum_set_input_line(1, I8051_INT0_LINE, CLEAR_LINE);
		return eolith_soundlatch;
	}
	return 0;
}

static WRITE8_HANDLER( eolith_sound_movx_w )
{
}

static WRITE8_HANDLER( eolith_sound_p1_w )
{
	eolith_sndbank = data & 0x0f;
}

static WRITE8_HANDLER( eolith_sound_p3_w )
{
	eolith_sound_txd = (data >> 1) & 1;
}

static READ8_HANDLER( eolith_port_ff_r )
{
	return 0xff;
}

static void eolith_serial_tx(int data)
{
	/* a byte sent by the sound CPU: queue it and start the QS1000 receiver */
	if (eolith_serial_count < EOLITH_SERIAL_FIFO)
	{
		eolith_serial_fifo[(eolith_serial_head + eolith_serial_count) % EOLITH_SERIAL_FIFO] = data;
		eolith_serial_count++;
	}
	cpunum_set_input_line(2, I8051_RX_LINE, ASSERT_LINE);
	cpunum_set_input_line(2, I8051_RX_LINE, CLEAR_LINE);
}

static int eolith_serial_rx(void)
{
	int data = 0;

	if (eolith_serial_count)
	{
		data = eolith_serial_fifo[eolith_serial_head];
		eolith_serial_head = (eolith_serial_head + 1) % EOLITH_SERIAL_FIFO;
		eolith_serial_count--;
		/* more bytes waiting: start the next reception */
		if (eolith_serial_count)
		{
			cpunum_set_input_line(2, I8051_RX_LINE, ASSERT_LINE);
			cpunum_set_input_line(2, I8051_RX_LINE, CLEAR_LINE);
		}
	}
	return data;
}

static ADDRESS_MAP_START( sound_map, ADDRESS_SPACE_PROGRAM, 8 )
	AM_RANGE(0x0000, 0x7fff) AM_READWRITE(MRA8_ROM, MWA8_ROM)
ADDRESS_MAP_END

static ADDRESS_MAP_START( sound_data_map, ADDRESS_SPACE_DATA, 8 )
	AM_RANGE(0x0000, 0xffff) AM_READWRITE(eolith_sound_movx_r, eolith_sound_movx_w)
ADDRESS_MAP_END

static ADDRESS_MAP_START( sound_portmap, ADDRESS_SPACE_IO, 8 )
	AM_RANGE(I8051_P0, I8051_P3) AM_READ(eolith_port_ff_r)
	AM_RANGE(I8051_P0, I8051_P0) AM_WRITE(MWA8_NOP)
	AM_RANGE(I8051_P1, I8051_P1) AM_WRITE(eolith_sound_p1_w)
	AM_RANGE(I8051_P2, I8051_P2) AM_WRITE(MWA8_NOP)
	AM_RANGE(I8051_P3, I8051_P3) AM_WRITE(eolith_sound_p3_w)
ADDRESS_MAP_END

/***************************************************************************
    QS1000 (8052)
***************************************************************************/

static READ8_HANDLER( qs1000_p0_r ) { return 0; }
static READ8_HANDLER( qs1000_p1_r ) { return 1; }
static READ8_HANDLER( qs1000_p3_r ) { return eolith_sound_txd; }

static ADDRESS_MAP_START( qs1000_map, ADDRESS_SPACE_PROGRAM, 8 )
	AM_RANGE(0x0000, 0x7fff) AM_READWRITE(MRA8_ROM, MWA8_ROM)
ADDRESS_MAP_END

static ADDRESS_MAP_START( qs1000_portmap, ADDRESS_SPACE_IO, 8 )
	AM_RANGE(I8051_P0, I8051_P0) AM_READ(qs1000_p0_r)
	AM_RANGE(I8051_P1, I8051_P1) AM_READ(qs1000_p1_r)
	AM_RANGE(I8051_P2, I8051_P2) AM_READ(qs1000_p0_r)
	AM_RANGE(I8051_P3, I8051_P3) AM_READ(qs1000_p3_r)
	AM_RANGE(I8051_P0, I8051_P3) AM_WRITE(MWA8_NOP)
ADDRESS_MAP_END

/***************************************************************************
    Video
***************************************************************************/

static PALETTE_INIT( eolith )
{
	int i;
	for (i = 0; i < 0x8000; i++)
		palette_set_color(i, pal5bit(i >> 10), pal5bit(i >> 5), pal5bit(i));
}

static VIDEO_START( eolith )
{
	eolith_vram = auto_malloc(0x40000 * sizeof(data16_t));
	memset(eolith_vram, 0, 0x40000 * sizeof(data16_t));
	state_save_register_UINT16("eolith", 0, "vram", eolith_vram, 0x40000);
	state_save_register_int("eolith", 0, "buffer", &eolith_buffer);
	eolith_buffer = 0;
	return 0;
}

static VIDEO_UPDATE( eolith )
{
	int x, y;
	int maxy = cliprect->max_y < 239 ? cliprect->max_y : 239;

	for (y = cliprect->min_y; y <= maxy; y++)
	{
		const data16_t *src = &eolith_vram[(0x40000/2) * (eolith_buffer ^ 1) + y * 336];
		UINT16 *dest = (UINT16 *)bitmap->line[y];
		for (x = 0; x < 320; x++)
			dest[x] = Machine->pens[src[x] & 0x7fff];
	}
}

/***************************************************************************
    Input ports
    0 = IN0 bits 0-15, 1 = IN0 bits 16-31, 2 = DSW1
***************************************************************************/

#define EOLITH_IN0_LO(svc1,svc,coin2) \
	PORT_START	/* IN0 low */ \
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1 ) \
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_START2 ) \
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_UNUSED ) \
	PORT_BIT( 0x0008, IP_ACTIVE_HIGH, IPT_SPECIAL )	/* EEPROM data */ \
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_COIN1 ) \
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, coin2 ) \
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_SPECIAL )	/* vblank */ \
	PORT_BIT( 0x3f80, IP_ACTIVE_LOW, IPT_UNUSED ) \
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, svc1 ) \
	PORT_BITX(0x8000, IP_ACTIVE_LOW, svc, DEF_STR( Service_Mode ), KEYCODE_F2, IP_JOY_NONE )

#define EOLITH_IN0_HI(b3) \
	PORT_START	/* IN0 high */ \
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER1 ) \
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER1 ) \
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER1 ) \
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER1 ) \
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 ) \
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 ) \
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, (b3) | IPF_PLAYER1 ) \
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_UNUSED ) \
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER2 ) \
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER2 ) \
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER2 ) \
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER2 ) \
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 ) \
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 ) \
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, (b3) | IPF_PLAYER2 ) \
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNUSED )

#define EOLITH_DIP_UNUSED(mask) \
	PORT_DIPNAME( mask, mask, DEF_STR( Unused ) ) \
	PORT_DIPSETTING(    mask, DEF_STR( Off ) ) \
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )

#define EOLITH_DIP_UNKNOWN(mask) \
	PORT_DIPNAME( mask, mask, DEF_STR( Unknown ) ) \
	PORT_DIPSETTING(    mask, DEF_STR( Off ) ) \
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )

#define EOLITH_SHOW_COUNTERS \
	PORT_SERVICE( 0x01, IP_ACTIVE_LOW ) \
	PORT_DIPNAME( 0x02, 0x02, "Show Counters" ) \
	PORT_DIPSETTING(    0x02, DEF_STR( Off ) ) \
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )

INPUT_PORTS_START( eolith )
	EOLITH_IN0_LO(IPT_SERVICE1, IPT_SERVICE, IPT_UNUSED)
	EOLITH_IN0_HI(IPT_UNUSED)
	PORT_START	/* DSW1 */
	EOLITH_DIP_UNUSED(0x01)
	EOLITH_DIP_UNUSED(0x02)
	EOLITH_DIP_UNUSED(0x04)
	EOLITH_DIP_UNUSED(0x08)
	EOLITH_DIP_UNUSED(0x10)
	EOLITH_DIP_UNUSED(0x20)
	EOLITH_DIP_UNUSED(0x40)
	EOLITH_DIP_UNUSED(0x80)
INPUT_PORTS_END

INPUT_PORTS_START( linkypip )
	EOLITH_IN0_LO(IPT_UNUSED, IPT_UNUSED, IPT_UNUSED)
	EOLITH_IN0_HI(IPT_BUTTON3)
	PORT_START	/* DSW1 */
	PORT_DIPNAME( 0x03, 0x03, "Don't Touch" )	/* see notes in MAME */
	PORT_DIPSETTING(    0x00, "Fail (0)" )
	PORT_DIPSETTING(    0x01, "Fail (1)" )
	PORT_DIPSETTING(    0x02, "Fail (2)" )
	PORT_DIPSETTING(    0x03, "Working (3)" )
	PORT_DIPNAME( 0x0c, 0x0c, DEF_STR( Coinage ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x04, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x08, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x0c, DEF_STR( 1C_1C ) )
	EOLITH_DIP_UNKNOWN(0x10)
	EOLITH_DIP_UNKNOWN(0x20)
	EOLITH_DIP_UNKNOWN(0x40)
	EOLITH_DIP_UNKNOWN(0x80)
INPUT_PORTS_END

#define IRONFORT_DIPS(free_or_demo) \
	PORT_START	/* DSW1 */ \
	PORT_DIPNAME( 0x01, 0x01, "Show Dip-switch Information" ) \
	PORT_DIPSETTING(    0x01, DEF_STR( Off ) ) \
	PORT_DIPSETTING(    0x00, DEF_STR( On ) ) \
	free_or_demo \
	PORT_DIPNAME( 0x0c, 0x0c, DEF_STR( Lives ) ) \
	PORT_DIPSETTING(    0x08, "1" ) \
	PORT_DIPSETTING(    0x04, "2" ) \
	PORT_DIPSETTING(    0x0c, "3" ) \
	PORT_DIPSETTING(    0x00, "4" )

#define IRONFORT_DIFFICULTY \
	PORT_DIPNAME( 0xc0, 0xc0, DEF_STR( Difficulty ) ) \
	PORT_DIPSETTING(    0x00, "Very Hard" ) \
	PORT_DIPSETTING(    0x40, DEF_STR( Hard ) ) \
	PORT_DIPSETTING(    0xc0, DEF_STR( Normal ) ) \
	PORT_DIPSETTING(    0x80, DEF_STR( Easy ) )

INPUT_PORTS_START( ironfort )
	EOLITH_IN0_LO(IPT_UNUSED, IPT_UNUSED, IPT_UNUSED)
	EOLITH_IN0_HI(IPT_UNUSED)
	IRONFORT_DIPS(
	PORT_DIPNAME( 0x02, 0x02, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x02, DEF_STR( On ) ) )
	PORT_DIPNAME( 0x30, 0x30, DEF_STR( Coinage ) )
	PORT_DIPSETTING(    0x10, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x20, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x30, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Free_Play ) )
	IRONFORT_DIFFICULTY
INPUT_PORTS_END

INPUT_PORTS_START( ironfortc )
	EOLITH_IN0_LO(IPT_UNUSED, IPT_UNUSED, IPT_UNUSED)
	EOLITH_IN0_HI(IPT_UNUSED)
	IRONFORT_DIPS(
	PORT_DIPNAME( 0x02, 0x02, DEF_STR( Free_Play ) )
	PORT_DIPSETTING(    0x02, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) ) )
	PORT_DIPNAME( 0x30, 0x30, DEF_STR( Coinage ) )
	PORT_DIPSETTING(    0x00, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x10, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x20, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x30, DEF_STR( 1C_1C ) )
	IRONFORT_DIFFICULTY
INPUT_PORTS_END

INPUT_PORTS_START( hidnctch )
	EOLITH_IN0_LO(IPT_SERVICE1, IPT_SERVICE, IPT_COIN2)
	EOLITH_IN0_HI(IPT_UNUSED)
	PORT_START	/* DSW1 */
	EOLITH_SHOW_COUNTERS
	EOLITH_DIP_UNUSED(0x04)
	EOLITH_DIP_UNUSED(0x08)
	EOLITH_DIP_UNUSED(0x10)
	EOLITH_DIP_UNUSED(0x20)
	EOLITH_DIP_UNUSED(0x40)
	EOLITH_DIP_UNUSED(0x80)
INPUT_PORTS_END

INPUT_PORTS_START( hidctch2 )
	EOLITH_IN0_LO(IPT_SERVICE1, IPT_SERVICE, IPT_COIN2)
	EOLITH_IN0_HI(IPT_UNUSED)
	PORT_START	/* DSW1 */
	EOLITH_SHOW_COUNTERS
	EOLITH_DIP_UNUSED(0x04)
	PORT_DIPNAME( 0x08, 0x08, "Skip ROM DATA Check" )
	PORT_DIPSETTING(    0x08, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	EOLITH_DIP_UNUSED(0x10)
	EOLITH_DIP_UNUSED(0x20)
	EOLITH_DIP_UNUSED(0x40)
	EOLITH_DIP_UNUSED(0x80)
INPUT_PORTS_END

INPUT_PORTS_START( candy )
	EOLITH_IN0_LO(IPT_SERVICE1, IPT_SERVICE, IPT_COIN2)
	EOLITH_IN0_HI(IPT_UNUSED)
	PORT_START	/* DSW1 */
	PORT_DIPNAME( 0x01, 0x01, DEF_STR( Free_Play ) )	/* always has 1 credit */
	PORT_DIPSETTING(    0x01, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	EOLITH_DIP_UNKNOWN(0x02)
	EOLITH_DIP_UNKNOWN(0x04)
	EOLITH_DIP_UNKNOWN(0x08)
	EOLITH_DIP_UNKNOWN(0x10)
	EOLITH_DIP_UNKNOWN(0x20)
	EOLITH_DIP_UNKNOWN(0x40)
	EOLITH_DIP_UNKNOWN(0x80)
INPUT_PORTS_END

INPUT_PORTS_START( hidctch3 )
	EOLITH_IN0_LO(IPT_SERVICE1, IPT_SERVICE, IPT_UNUSED)
	PORT_START	/* IN0 high: the pen buttons */
	PORT_BIT( 0x00ff, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_START	/* DSW1 */
	PORT_SERVICE( 0x01, IP_ACTIVE_LOW )	/* use Service (F2) to navigate and Service1 (9) to select */
	EOLITH_DIP_UNUSED(0x02)
	EOLITH_DIP_UNUSED(0x04)
	EOLITH_DIP_UNUSED(0x08)
	EOLITH_DIP_UNUSED(0x10)
	EOLITH_DIP_UNUSED(0x20)
	EOLITH_DIP_UNUSED(0x40)
	EOLITH_DIP_UNUSED(0x80)

	PORT_START	/* PEN_X_P1 */
	PORT_ANALOG( 0xffff, 0, IPT_LIGHTGUN_X | IPF_PLAYER1, 25, 1, 0, 159 )
	PORT_START	/* PEN_Y_P1 */
	PORT_ANALOG( 0xffff, 0, IPT_LIGHTGUN_Y | IPF_PLAYER1, 25, 1, 0, 119 )
	PORT_START	/* PEN_X_P2 */
	PORT_ANALOG( 0xffff, 0, IPT_LIGHTGUN_X | IPF_PLAYER2, 25, 1, 0, 159 )
	PORT_START	/* PEN_Y_P2 */
	PORT_ANALOG( 0xffff, 0, IPT_LIGHTGUN_Y | IPF_PLAYER2, 25, 1, 0, 119 )
INPUT_PORTS_END

INPUT_PORTS_START( raccoon )
	EOLITH_IN0_LO(IPT_SERVICE1, IPT_UNUSED, IPT_UNUSED)
	EOLITH_IN0_HI(IPT_UNUSED)
	PORT_START	/* DSW1 */
	PORT_DIPNAME( 0x0f, 0x0f, DEF_STR( Coinage ) )	/* other values are just mirrors */
	PORT_DIPSETTING(    0x0d, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x0e, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x0c, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x0f, DEF_STR( 1C_1C ) )
	EOLITH_DIP_UNUSED(0x10)
	EOLITH_DIP_UNUSED(0x20)
	EOLITH_DIP_UNUSED(0x40)
	EOLITH_DIP_UNUSED(0x80)
INPUT_PORTS_END

INPUT_PORTS_START( landbrk )
	EOLITH_IN0_LO(IPT_SERVICE1, IPT_SERVICE, IPT_UNUSED)
	EOLITH_IN0_HI(IPT_UNUSED)
	PORT_START	/* DSW1 */
	EOLITH_SHOW_COUNTERS
	EOLITH_DIP_UNUSED(0x04)
	EOLITH_DIP_UNUSED(0x08)
	EOLITH_DIP_UNUSED(0x10)
	EOLITH_DIP_UNUSED(0x20)
	EOLITH_DIP_UNUSED(0x40)
	EOLITH_DIP_UNUSED(0x80)
INPUT_PORTS_END

INPUT_PORTS_START( penfan )
	EOLITH_IN0_LO(IPT_SERVICE1, IPT_SERVICE, IPT_UNUSED)
	EOLITH_IN0_HI(IPT_UNUSED)
	PORT_START	/* DSW1 */
	EOLITH_DIP_UNUSED(0x01)
	EOLITH_DIP_UNUSED(0x02)
	EOLITH_DIP_UNUSED(0x04)
	PORT_SERVICE( 0x08, IP_ACTIVE_LOW )
	EOLITH_DIP_UNUSED(0x10)
	EOLITH_DIP_UNUSED(0x20)
	EOLITH_DIP_UNUSED(0x40)
	EOLITH_DIP_UNUSED(0x80)
INPUT_PORTS_END

INPUT_PORTS_START( puzzlekg )
	EOLITH_IN0_LO(IPT_UNUSED, IPT_UNUSED, IPT_UNUSED)
	EOLITH_IN0_HI(IPT_UNUSED)
	PORT_START	/* DSW1 */
	PORT_SERVICE( 0x0f, IP_ACTIVE_LOW )	/* every bit enables it */
	EOLITH_DIP_UNUSED(0x10)
	EOLITH_DIP_UNUSED(0x20)
	EOLITH_DIP_UNUSED(0x40)
	EOLITH_DIP_UNUSED(0x80)
INPUT_PORTS_END

/***************************************************************************
    Machine drivers
***************************************************************************/

static void eolith_sound_int1_assert(int param)
{
	/* the sound CPU INT1 line is held asserted: it gates timer 1, the baud
	   rate generator of its serial port (TMOD GATE bit) */
	cpunum_set_input_line(1, I8051_INT1_LINE, ASSERT_LINE);
}

static MACHINE_INIT( eolith )
{
	/* after the CPU reset */
	timer_set(TIME_NOW, 0, eolith_sound_int1_assert);
	eolith_serial_head = eolith_serial_count = 0;
}

static MACHINE_DRIVER_START( eolith45 )
	MDRV_CPU_ADD_TAG("main", E132N, 45000000)	/* 45 MHz */
	MDRV_CPU_PROGRAM_MAP(eolith_map, 0)
	MDRV_CPU_VBLANK_INT(eolith_vblank_start,1)

	MDRV_CPU_ADD_TAG("sound", I8052, 12000000 / I8051_CLOCK_DIVIDER)	/* 80c301 / AT89c52, 12 MHz */
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU)
	MDRV_CPU_PROGRAM_MAP(sound_map, 0)
	MDRV_CPU_DATA_MAP(sound_data_map, 0)
	MDRV_CPU_IO_MAP(sound_portmap, 0)

	MDRV_CPU_ADD_TAG("qs1000", I8052, 24000000 / I8051_CLOCK_DIVIDER)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU)
	MDRV_CPU_PROGRAM_MAP(qs1000_map, 0)
	MDRV_CPU_DATA_MAP(qs1000_data_map, 0)
	MDRV_CPU_IO_MAP(qs1000_portmap, 0)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(1400)	/* 22 of 262 lines */
	MDRV_INTERLEAVE(20)

	MDRV_MACHINE_INIT(eolith)
	MDRV_NVRAM_HANDLER(eolith)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(512, 262)
	MDRV_VISIBLE_AREA(0, 319, 0, 239)
	MDRV_PALETTE_LENGTH(0x8000)

	MDRV_PALETTE_INIT(eolith)
	MDRV_VIDEO_START(eolith)
	MDRV_VIDEO_UPDATE(eolith)

	/* sound hardware */
	MDRV_SOUND_ATTRIBUTES(SOUND_SUPPORTS_STEREO)
	MDRV_SOUND_ADD(CUSTOM, qs1000_custom_interface)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( eolith50 )
	MDRV_IMPORT_FROM(eolith45)
	MDRV_CPU_REPLACE("main", E132N, 50000000)	/* 50 MHz */
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( ironfort )
	MDRV_IMPORT_FROM(eolith45)
	MDRV_CPU_REPLACE("main", E132N, 44900000)	/* the PCB has a 44.9MHz oscillator */
MACHINE_DRIVER_END

/***************************************************************************
    ROMs
***************************************************************************/

ROM_START( ironfort )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "u43", 0x00000, 0x80000, CRC(29f55825) SHA1(e048ec0f5d83d4b64aa48d706fa0947afcdc1a3d) ) /* 27C040 eprom with no label */

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "if00-00.u39", 0x0000000, 0x400000, CRC(63b74601) SHA1(c111ecf55359e9005a3ec1fe1202a34624f8b242) )
	ROM_LOAD32_WORD_SWAP( "if00-01.u34", 0x0000002, 0x400000, CRC(890470b3) SHA1(57df122ab01744b47ebd38554eb6a7d780977be2) )
	ROM_LOAD32_WORD_SWAP( "if00-02.u40", 0x0800000, 0x400000, CRC(63b5cca5) SHA1(4ec8b813c7e465f659a4a2361ddfbad763bf6e6a) )
	ROM_LOAD32_WORD_SWAP( "if00-03.u35", 0x0800002, 0x400000, CRC(54a76cb5) SHA1(21fb3bedf065079d59f642b19487f76590f97558) )

	ROM_REGION( 0x08000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "u111", 0x0000, 0x8000, CRC(5d1d1387) SHA1(91c8aa4c7472b91c149bef9da64569a97df35298) ) /* 27C256 eprom with no label */

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "u108", 0x00000, 0x80000, CRC(89233144) SHA1(74e87679a7559450934b80fcfcb667d9845977a7) ) /* 27C040 eprom with no label */

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u107", 0x0000, 0x8000, CRC(89450a2f) SHA1(d58efa805f497bec179fdbfb8c5860ac5438b4ec) ) /* 27C256 eprom with no label */

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "u97",         0x00000, 0x80000, CRC(47b9d43a) SHA1(e0bc42892480cb563dc694fcefa8ca0b984749dd) ) /* 27C040 eprom with no label */
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( ironfortc )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "u43.bin", 0x00000, 0x80000, CRC(f1f19c9a) SHA1(98531ecedd1277e6d10395794a66d615df7ddbd6) ) /* 27C040 eprom with no label */

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "if00-00.u39", 0x0000000, 0x400000, CRC(63b74601) SHA1(c111ecf55359e9005a3ec1fe1202a34624f8b242) )
	ROM_LOAD32_WORD_SWAP( "if00-01.u34", 0x0000002, 0x400000, CRC(890470b3) SHA1(57df122ab01744b47ebd38554eb6a7d780977be2) )
	ROM_LOAD32_WORD_SWAP( "if00-02.u40", 0x0800000, 0x400000, CRC(63b5cca5) SHA1(4ec8b813c7e465f659a4a2361ddfbad763bf6e6a) )
	ROM_LOAD32_WORD_SWAP( "if00-03.u35", 0x0800002, 0x400000, CRC(54a76cb5) SHA1(21fb3bedf065079d59f642b19487f76590f97558) )

	ROM_REGION( 0x08000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "u111", 0x0000, 0x8000, CRC(5d1d1387) SHA1(91c8aa4c7472b91c149bef9da64569a97df35298) ) /* 27C256 eprom with no label */

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "u108", 0x00000, 0x80000, CRC(89233144) SHA1(74e87679a7559450934b80fcfcb667d9845977a7) ) /* 27C040 eprom with no label */

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u107", 0x0000, 0x8000, CRC(89450a2f) SHA1(d58efa805f497bec179fdbfb8c5860ac5438b4ec) ) /* 27C256 eprom with no label */

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "u97",         0x00000, 0x80000, CRC(47b9d43a) SHA1(e0bc42892480cb563dc694fcefa8ca0b984749dd) ) /* 27C040 eprom with no label */
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( linkypip )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "u43.bin", 0x00000, 0x80000, CRC(9ef937de) SHA1(b121d683898311baaa1e2aba199dec0c1d59f55a) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "lp00.u39", 0x0000000, 0x400000, CRC(c1e71bbc) SHA1(f54b374b05ce6044944ba10ba8a634eb661b092d) )
	ROM_LOAD32_WORD_SWAP( "lp01.u34", 0x0000002, 0x400000, CRC(30780c08) SHA1(15d7bf1397c25eb813c79fc9cea88ac427b1d9c7) )
	ROM_LOAD32_WORD_SWAP( "lp02.u40", 0x0800000, 0x400000, CRC(3381bd2c) SHA1(78b30f3940e5c9887ab4ad398bde356671deabb5) )
	ROM_LOAD32_WORD_SWAP( "lp03.u35", 0x0800002, 0x400000, CRC(459008f3) SHA1(c59e58c3afc1b7466df306c1b57110a6b644cdf4) )

	ROM_REGION( 0x08000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "u111.bin", 0x0000, 0x8000, CRC(52f419ea) SHA1(79c9f135b0cf8b1928411faed9b447cd98a83287) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "u108.bin", 0x00000, 0x80000, CRC(ca65856f) SHA1(f45868552389ccd637b5ccb1067b94e1226001ce) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u107.bin", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "u97.bin",     0x00000, 0x80000, CRC(4465fe8d) SHA1(4d77169fff2fee5424e8da833088a544318b2981) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( hidnctch )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "hc_u43.bin", 0x00000, 0x80000, CRC(635b4478) SHA1(31ea4a9725e0c329447c7d221c22494c905f6940) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "hc0_u39.bin", 0x0000000, 0x400000, CRC(eefb6add) SHA1(a0f6f2cf86699a666be0647274d8c9381782640d) )
	ROM_LOAD32_WORD_SWAP( "hc1_u34.bin", 0x0000002, 0x400000, CRC(482f3e52) SHA1(7a527c6af4c80e10cc25219a04ccf7c7ea1b23af) )
	ROM_LOAD32_WORD_SWAP( "hc2_u40.bin", 0x0800000, 0x400000, CRC(914a1544) SHA1(683cb007ace50d1ba88253da6ad71dc3a395299d) )
	ROM_LOAD32_WORD_SWAP( "hc3_u35.bin", 0x0800002, 0x400000, CRC(80c59133) SHA1(66ca4c2c014c4a1c87c46a3971732f0a2be95408) )
	ROM_LOAD32_WORD_SWAP( "hc4_u41.bin", 0x1000000, 0x400000, CRC(9a9e2203) SHA1(a90f5842b63696753e6c16114b1893bbeb91e45c) )
	ROM_LOAD32_WORD_SWAP( "hc5_u36.bin", 0x1000002, 0x400000, CRC(74b1719d) SHA1(fe2325259117598ad7c23217426ac9c28440e3a0) )
	/* 0x1800000 - 0x1ffffff empty */

	ROM_REGION( 0x008000, REGION_CPU2, 0 )  /* Sound (80c301) CPU Code */
	ROM_LOAD( "hc_u111.bin", 0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "hc_u108.bin", 0x00000, 0x80000, CRC(2bae46cb) SHA1(7c43f1002dfc20b9c1bb1647f7261dfa7ed2b4f9) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "hc_u107.bin", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "hc_u97.bin",  0x00000, 0x80000, CRC(ebf9f77b) SHA1(5d472aeb84fc011e19b9e61d34aeddfe7d6ac216) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( hidnctcha )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "3.02.u43", 0x00000, 0x80000, CRC(9bb260a8) SHA1(d58982ca0cf4cbb064e10c144ac6098d6567b880) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "hc0_u39.bin", 0x0000000, 0x400000, CRC(eefb6add) SHA1(a0f6f2cf86699a666be0647274d8c9381782640d) )
	ROM_LOAD32_WORD_SWAP( "hc1_u34.bin", 0x0000002, 0x400000, CRC(482f3e52) SHA1(7a527c6af4c80e10cc25219a04ccf7c7ea1b23af) )
	ROM_LOAD32_WORD_SWAP( "hc2_u40.bin", 0x0800000, 0x400000, CRC(914a1544) SHA1(683cb007ace50d1ba88253da6ad71dc3a395299d) )
	ROM_LOAD32_WORD_SWAP( "hc3_u35.bin", 0x0800002, 0x400000, CRC(80c59133) SHA1(66ca4c2c014c4a1c87c46a3971732f0a2be95408) )
	ROM_LOAD32_WORD_SWAP( "hc4_u41.bin", 0x1000000, 0x400000, CRC(9a9e2203) SHA1(a90f5842b63696753e6c16114b1893bbeb91e45c) )
	ROM_LOAD32_WORD_SWAP( "hc5_u36.bin", 0x1000002, 0x400000, CRC(74b1719d) SHA1(fe2325259117598ad7c23217426ac9c28440e3a0) )
	/* 0x1800000 - 0x1ffffff empty */

	ROM_REGION( 0x008000, REGION_CPU2, 0 )  /* Sound (80c301) CPU Code */
	ROM_LOAD( "hc_u111.bin", 0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "hc_u108.bin", 0x00000, 0x80000, CRC(2bae46cb) SHA1(7c43f1002dfc20b9c1bb1647f7261dfa7ed2b4f9) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "hc_u107.bin", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "hc_u97.bin",  0x00000, 0x80000, CRC(ebf9f77b) SHA1(5d472aeb84fc011e19b9e61d34aeddfe7d6ac216) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( nhidctch )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "u43",        0x00000, 0x80000, CRC(44296fdb) SHA1(1faf7061342d4c86f6ca416d922cb98ffb72f250) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "hc000.u39",   0x0000000, 0x400000, CRC(eefb6add) SHA1(a0f6f2cf86699a666be0647274d8c9381782640d) )
	ROM_LOAD32_WORD_SWAP( "hc001.u34",   0x0000002, 0x400000, CRC(482f3e52) SHA1(7a527c6af4c80e10cc25219a04ccf7c7ea1b23af) )
	ROM_LOAD32_WORD_SWAP( "hc002.u40",   0x0800000, 0x400000, CRC(914a1544) SHA1(683cb007ace50d1ba88253da6ad71dc3a395299d) )
	ROM_LOAD32_WORD_SWAP( "hc003.u35",   0x0800002, 0x400000, CRC(80c59133) SHA1(66ca4c2c014c4a1c87c46a3971732f0a2be95408) )
	ROM_LOAD32_WORD_SWAP( "hc004.u41",   0x1000000, 0x400000, CRC(9a9e2203) SHA1(a90f5842b63696753e6c16114b1893bbeb91e45c) )
	ROM_LOAD32_WORD_SWAP( "hc005.u36",   0x1000002, 0x400000, CRC(74b1719d) SHA1(fe2325259117598ad7c23217426ac9c28440e3a0) )
	ROM_LOAD32_WORD_SWAP( "hc006.u42",   0x1800000, 0x400000, CRC(2ec58049) SHA1(2a95d615f397cc4befdf92fcfca64a2726f6a791) )
	ROM_LOAD32_WORD_SWAP( "hc007.u37",   0x1800002, 0x400000, CRC(07e25def) SHA1(6e52a897cb2894625721010b8468ff237930b19b) )

	ROM_REGION( 0x008000, REGION_CPU2, 0 )  /* Sound (80c301) CPU Code */
	ROM_LOAD( "u111",        0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "u108",        0x00000, 0x80000, CRC(2bae46cb) SHA1(7c43f1002dfc20b9c1bb1647f7261dfa7ed2b4f9) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u107",        0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "u97",         0x00000, 0x80000, CRC(ebf9f77b) SHA1(5d472aeb84fc011e19b9e61d34aeddfe7d6ac216) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( hidctch2 )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "u43",        0x00000, 0x80000, CRC(326d1dbc) SHA1(b33434cd263dc40ee2b6562f72a87a0439a9833e) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "00", 0x0000000, 0x200000, CRC(c6b1bc84) SHA1(205d1dc5079562b11cef72fef25a3c570eaecf78) )
	ROM_LOAD32_WORD_SWAP( "01", 0x0000002, 0x200000, CRC(5a1c1ab3) SHA1(3c07a98f9ea8b30bac5a260403e688314fd12abb) )
	ROM_LOAD32_WORD_SWAP( "02", 0x0400000, 0x200000, CRC(3f7815aa) SHA1(ed46cbe03fde5cab15e004812036b0aaa00fc628) )
	ROM_LOAD32_WORD_SWAP( "03", 0x0400002, 0x200000, CRC(d686c59b) SHA1(f82d97f17d9cb10cae4d47f4efdd3ba6c5baace3) )
	ROM_LOAD32_WORD_SWAP( "04", 0x0800000, 0x200000, CRC(d35cb515) SHA1(75943b6c8052232c8b01ab57b4d32d54a22e7279) )
	ROM_LOAD32_WORD_SWAP( "05", 0x0800002, 0x200000, CRC(7870e5c6) SHA1(e36a62cb205d396337abdea8e553d70b6da32f8f) )
	ROM_LOAD32_WORD_SWAP( "06", 0x0c00000, 0x200000, CRC(10184a21) SHA1(fc99bc003ba69b651691ca37a5490beae29e36bc) )
	ROM_LOAD32_WORD_SWAP( "07", 0x0c00002, 0x200000, CRC(b6c4879f) SHA1(b672d5d7fc3dd1b32cd2f1084a71d1a225594866) )
	ROM_LOAD32_WORD_SWAP( "08", 0x1000000, 0x200000, CRC(670204d1) SHA1(efdead17ea1d1796f47abf65dc4792a10406b45c) )
	ROM_LOAD32_WORD_SWAP( "09", 0x1000002, 0x200000, CRC(28c0f55c) SHA1(0390aaf272deb1338293823d9d3a27306b2d9db6) )
	ROM_LOAD32_WORD_SWAP( "10", 0x1400000, 0x200000, CRC(45f374f4) SHA1(a5cec2fcb58445e0ff74c86b20aba7accd132ea5) )
	ROM_LOAD32_WORD_SWAP( "11", 0x1400002, 0x200000, CRC(cac54db3) SHA1(c31366e22d242ec0c0bb9f79869352894173db88) )
	ROM_LOAD32_WORD_SWAP( "12", 0x1800000, 0x200000, CRC(66e681ff) SHA1(8f78dec1dc3e5c6825f559cef69e413c98ed9aab) )
	ROM_LOAD32_WORD_SWAP( "13", 0x1800002, 0x200000, CRC(14bd38a9) SHA1(a3ff48de8150616a8ca49abf60225455397b938c) )
	ROM_LOAD32_WORD_SWAP( "14", 0x1c00000, 0x200000, CRC(8eb1b01b) SHA1(e144ba01aa65dc96e22d1d41c3ca87ae19e874d5) )
	ROM_LOAD32_WORD_SWAP( "15", 0x1c00002, 0x200000, CRC(3b06fe4e) SHA1(35356a116e6b825b8ed93c8ea1e016491ac1863a) )

	ROM_REGION( 0x008000, REGION_CPU2, 0 ) /* AT89c52 */
	/* This is the first 2K of hc2j.u111 from hidctch2a, verify against the internal dump when decapped */
	ROM_LOAD( "hc2.103", 0x0000, 0x0800, BAD_DUMP CRC(92797034) SHA1(b600f19972986b2e09c56be0ea0c09f92a9fe422) ) /* MCU internal 2K flash */

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "u108",        0x00000, 0x80000, CRC(75fc7a65) SHA1(308715ab62d28787ee894ddcf7304464e2543b2e) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u107",        0x0000, 0x8000, CRC(89450a2f) SHA1(d58efa805f497bec179fdbfb8c5860ac5438b4ec) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "u97",         0x00000, 0x80000, CRC(a7a1627e) SHA1(a93ced858d839daac1fa9a85f4f8c89cb179bad5) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( hidctch2a )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "hc2j.u43",        0x00000, 0x80000, CRC(8d3b8394) SHA1(29093ee13eb3609abc670d6722f3095f03045af6) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "00", 0x0000000, 0x200000, CRC(c6b1bc84) SHA1(205d1dc5079562b11cef72fef25a3c570eaecf78) )
	ROM_LOAD32_WORD_SWAP( "01", 0x0000002, 0x200000, CRC(5a1c1ab3) SHA1(3c07a98f9ea8b30bac5a260403e688314fd12abb) )
	ROM_LOAD32_WORD_SWAP( "02", 0x0400000, 0x200000, CRC(3f7815aa) SHA1(ed46cbe03fde5cab15e004812036b0aaa00fc628) )
	ROM_LOAD32_WORD_SWAP( "03", 0x0400002, 0x200000, CRC(d686c59b) SHA1(f82d97f17d9cb10cae4d47f4efdd3ba6c5baace3) )
	ROM_LOAD32_WORD_SWAP( "04", 0x0800000, 0x200000, CRC(d35cb515) SHA1(75943b6c8052232c8b01ab57b4d32d54a22e7279) )
	ROM_LOAD32_WORD_SWAP( "05", 0x0800002, 0x200000, CRC(7870e5c6) SHA1(e36a62cb205d396337abdea8e553d70b6da32f8f) )
	ROM_LOAD32_WORD_SWAP( "06", 0x0c00000, 0x200000, CRC(10184a21) SHA1(fc99bc003ba69b651691ca37a5490beae29e36bc) )
	ROM_LOAD32_WORD_SWAP( "07", 0x0c00002, 0x200000, CRC(b6c4879f) SHA1(b672d5d7fc3dd1b32cd2f1084a71d1a225594866) )
	ROM_LOAD32_WORD_SWAP( "08", 0x1000000, 0x200000, CRC(670204d1) SHA1(efdead17ea1d1796f47abf65dc4792a10406b45c) )
	ROM_LOAD32_WORD_SWAP( "09", 0x1000002, 0x200000, CRC(28c0f55c) SHA1(0390aaf272deb1338293823d9d3a27306b2d9db6) )
	ROM_LOAD32_WORD_SWAP( "10", 0x1400000, 0x200000, CRC(45f374f4) SHA1(a5cec2fcb58445e0ff74c86b20aba7accd132ea5) )
	ROM_LOAD32_WORD_SWAP( "11", 0x1400002, 0x200000, CRC(cac54db3) SHA1(c31366e22d242ec0c0bb9f79869352894173db88) )
	ROM_LOAD32_WORD_SWAP( "12", 0x1800000, 0x200000, CRC(66e681ff) SHA1(8f78dec1dc3e5c6825f559cef69e413c98ed9aab) )
	ROM_LOAD32_WORD_SWAP( "13", 0x1800002, 0x200000, CRC(14bd38a9) SHA1(a3ff48de8150616a8ca49abf60225455397b938c) )
	ROM_LOAD32_WORD_SWAP( "14", 0x1c00000, 0x200000, CRC(8eb1b01b) SHA1(e144ba01aa65dc96e22d1d41c3ca87ae19e874d5) )
	ROM_LOAD32_WORD_SWAP( "15", 0x1c00002, 0x200000, CRC(3b06fe4e) SHA1(35356a116e6b825b8ed93c8ea1e016491ac1863a) )

	ROM_REGION( 0x008000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "hc2j.u111", 0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "u108",        0x00000, 0x80000, CRC(75fc7a65) SHA1(308715ab62d28787ee894ddcf7304464e2543b2e) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u107",        0x0000, 0x8000, CRC(89450a2f) SHA1(d58efa805f497bec179fdbfb8c5860ac5438b4ec) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "u97",         0x00000, 0x80000, CRC(a7a1627e) SHA1(a93ced858d839daac1fa9a85f4f8c89cb179bad5) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( hidnc2k )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "27c040.u43",        0x00000, 0x80000, CRC(05063136) SHA1(9c1b3066a571b1e52d57cfe790a55257b37d5b89) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "hc2000-0.u39", 0x0000000, 0x400000, CRC(10d4fd9a) SHA1(8ecbc0708a41d27ddd5fa1b01eed6411a4f3e6ec) )
	ROM_LOAD32_WORD_SWAP( "hc2000-1.u34", 0x0000002, 0x400000, CRC(6e029c0a) SHA1(e217f6269e1c2a38f414c7220005e8bb6c636c57) )
	ROM_LOAD32_WORD_SWAP( "hc2000-2.u40", 0x0800000, 0x400000, CRC(1dc3fb7f) SHA1(c0cc5cac0be5e4e01fa1eaa9dc30f652431263ce) )
	ROM_LOAD32_WORD_SWAP( "hc2000-3.u35", 0x0800002, 0x400000, CRC(665a884e) SHA1(d0b2c4a531e8f23d5e41dc49a4fb76d5bd53f2cb) )
	ROM_LOAD32_WORD_SWAP( "hc2000-4.u41", 0x1000000, 0x400000, CRC(242ec5b6) SHA1(e1321768086c67980dd63a84ddd1b2197bc5d53a) )
	ROM_LOAD32_WORD_SWAP( "hc2000-5.u36", 0x1000002, 0x400000, CRC(f9c514cd) SHA1(6dd1f269a43e9a23d1ad65c33cf437f8855287a4) )
	ROM_LOAD32_WORD_SWAP( "hc2000-6.u42", 0x1800000, 0x400000, CRC(8be32533) SHA1(46a84a088144f5c1eb5799b86e4f1a84d018c8f3) )
	ROM_LOAD32_WORD_SWAP( "hc2000-7.u37", 0x1800002, 0x400000, CRC(baa9eb90) SHA1(3d449c96d50cfa1f86866d222c148572b5925853) )

	ROM_REGION( 0x008000, REGION_CPU2, 0 ) /* AT89c52 */
	/* PROTECTED MCU - This is the first 2K of hc2j.u111 from hidctch2a, verify against the internal dump when decapped */
	/* we have no unprotected version of hidnc2k so this could give completely wrong results */
	ROM_LOAD( "sound.mcu", 0x0000, 0x0800, BAD_DUMP CRC(92797034) SHA1(b600f19972986b2e09c56be0ea0c09f92a9fe422) ) /* MCU internal 2K flash */

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "27c4000.u108",        0x00000, 0x80000, CRC(776c7906) SHA1(9b8062c944e96f8f9905e1af87b29c80a3b25a10) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "275308.u107",        0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "27c040.u97",  0x00000, 0x80000, CRC(0997a385) SHA1(b4c569143d08179dd84ede70c3c80d9e36648f77) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )

	/* Gradiation Gift Ver 2.0   99. 6.15 plugin sound board */
	ROM_REGION( 0x80000, REGION_SOUND3, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "27c040.u1top",  0x00000, 0x80000, CRC(d2fece37) SHA1(599908f995bfc55559cc200c07e981d49d6851ff) )
ROM_END

ROM_START( raccoon )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "racoon-u.43", 0x00000, 0x80000, CRC(711ee026) SHA1(c55dfaa24cbaa7a613657cfb25e7f0085f1e4cbf) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "racoon.u10", 0x0000000, 0x200000, CRC(f702390e) SHA1(47520ba0e6d3f044136a517ebbec7426a66ce33d) )
	ROM_LOAD32_WORD_SWAP( "racoon.u1",  0x0000002, 0x200000, CRC(49775125) SHA1(2b8ee9dd767465999c828d65bb02b8aaad94177c) )
	ROM_LOAD32_WORD_SWAP( "racoon.u11", 0x0400000, 0x200000, CRC(3f23f368) SHA1(eb1ea51def2cde5e7e4f334888294b794aa03dfc) )
	ROM_LOAD32_WORD_SWAP( "racoon.u2",  0x0400002, 0x200000, CRC(1eb00529) SHA1(d9af75e116f5237a3c6812538b77155b9c08dd5c) )
	ROM_LOAD32_WORD_SWAP( "racoon.u14", 0x0800000, 0x200000, CRC(870fe45e) SHA1(f8d800b92eb1ee9ef4663319fd3cb1f5e52d0e72) )
	ROM_LOAD32_WORD_SWAP( "racoon.u5",  0x0800002, 0x200000, CRC(5fbac174) SHA1(1d3e3f40a737d61ff688627891dec183af7fa19a) )
	/* 0x0c00000 - 0x1ffffff empty */

	ROM_REGION( 0x08000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "racoon-u.111", 0x0000, 0x8000, CRC(52f419ea) SHA1(79c9f135b0cf8b1928411faed9b447cd98a83287) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "racoon-u.108", 0x00000, 0x80000, CRC(fc4f30ee) SHA1(74b9e60cceb03ad572e0e080fbe1de5cffa1b2c3) )

	ROM_REGION( 0x08000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "racoon-u.107", 0x0000, 0x8000, CRC(89450a2f) SHA1(d58efa805f497bec179fdbfb8c5860ac5438b4ec) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "racoon-u.97", 0x00000, 0x80000, CRC(fef828b1) SHA1(38352b67d18300db40113df9426c2aceec12a29b) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( landbrk )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "rom3.u43", 0x00000, 0x80000, CRC(8429189a) SHA1(f38e4792426ca2c138c44053a6c7525906281dff) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "00.bin", 0x0000000, 0x200000, CRC(a803aace) SHA1(52a9e27b4f400767a953aa01321a9fa7cdbf3976) )
	ROM_LOAD32_WORD_SWAP( "01.bin", 0x0000002, 0x200000, CRC(439c95cc) SHA1(18830024b2e43f0a89a7bd32841fbcb574e50fc6) )
	ROM_LOAD32_WORD_SWAP( "02.bin", 0x0400000, 0x200000, CRC(a0c2828c) SHA1(967dc467d25f093749aa0146ebf54959c9803b92) )
	ROM_LOAD32_WORD_SWAP( "03.bin", 0x0400002, 0x200000, CRC(5106b61a) SHA1(5e584ce5247d598e59d071579edb1da87fb2c9d6) )
	ROM_LOAD32_WORD_SWAP( "04.bin", 0x0800000, 0x200000, CRC(fbe4a215) SHA1(2dec06a8641ef3db2a5448c95677ee8d7b0dc0ad) )
	ROM_LOAD32_WORD_SWAP( "05.bin", 0x0800002, 0x200000, CRC(61d422b2) SHA1(c9774747c94cac44ffd3c1781374c009950b2add) )
	ROM_LOAD32_WORD_SWAP( "06.bin", 0x0c00000, 0x200000, CRC(bc4f7f30) SHA1(31e7a6077a823f16a645547c9c11640535e02eb3) )
	ROM_LOAD32_WORD_SWAP( "07.bin", 0x0c00002, 0x200000, CRC(d4d108ce) SHA1(d462690b782b363db5a062e6e04fe0c00e21bd46) )
	ROM_LOAD32_WORD_SWAP( "08.bin", 0x1000000, 0x200000, CRC(36237654) SHA1(38a4d6d195683128c05d8869ff4184d79d26fead) )
	ROM_LOAD32_WORD_SWAP( "09.bin", 0x1000002, 0x200000, CRC(9171828b) SHA1(648a398654bfba2e7681a3eee61e3803538929b5) )
	ROM_LOAD32_WORD_SWAP( "10.bin", 0x1400000, 0x200000, CRC(fe51744d) SHA1(2f6fb5cc7a52d2fa3459b9b2cf3450a227c19643) )
	ROM_LOAD32_WORD_SWAP( "11.bin", 0x1400002, 0x200000, CRC(fe6fd5e0) SHA1(66442b0d308517ebf0e13653cf4289ee9e9e0741) )
	ROM_LOAD32_WORD_SWAP( "12.bin", 0x1800000, 0x200000, CRC(9f0f17f3) SHA1(c280dd5127ea6d1585f8b7ad753de45e1beaca8f) )
	ROM_LOAD32_WORD_SWAP( "13.bin", 0x1800002, 0x200000, CRC(c7d51bbe) SHA1(a399087496f1c3f4c4b9e9b97e97585302ff29e5) )
	ROM_LOAD32_WORD_SWAP( "14.bin", 0x1c00000, 0x200000, CRC(f30f7bc5) SHA1(8b3e002b773a88229d013e1d95336736a259c698) )
	ROM_LOAD32_WORD_SWAP( "15.bin", 0x1c00002, 0x200000, CRC(bc1664e3) SHA1(a13a4e1df8d9825a72ecca1552ee52958c0d33d8) )

	ROM_REGION( 0x008000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "rom1.u111", 0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "rom2.u108", 0x00000, 0x80000, CRC(f3b327ef) SHA1(4b359171afd6ca10275961f795f3fe64f9df9897) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "lb.107", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "lb_3.u97",    0x00000, 0x80000, CRC(5b34dff0) SHA1(1668763e977e272781ddcc74beba97b53477cc9d) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( landbrka )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "lb_1.u43", 0x00000, 0x80000, CRC(f8bbcf44) SHA1(ad85a890ae2f921cd08c1897b4d9a230ccf9e072) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "lb2-000.u39", 0x0000000, 0x400000, CRC(b37faf7a) SHA1(30e9af3957ada7c72d85f55add221c2e9b3ea823) )
	ROM_LOAD32_WORD_SWAP( "lb2-001.u34", 0x0000002, 0x400000, CRC(07e620c9) SHA1(19f95316208fb4e52cef78f18c5d93460a644566) )
	ROM_LOAD32_WORD_SWAP( "lb2-002.u40", 0x0800000, 0x400000, CRC(3bb4bca6) SHA1(115029be4a4e322549a35f3ae5093ec161e9a421) )
	ROM_LOAD32_WORD_SWAP( "lb2-003.u35", 0x0800002, 0x400000, CRC(28ce863a) SHA1(1ba7d8be0ed4459dbdf99df18a2ad817904b9f04) )
	ROM_LOAD32_WORD_SWAP( "lb2-004.u41", 0x1000000, 0x400000, CRC(cbe84b06) SHA1(52505939fb88cd24f409c795fe5ceed5b41a52c2) )
	ROM_LOAD32_WORD_SWAP( "lb2-005.u36", 0x1000002, 0x400000, CRC(350c77a3) SHA1(231e65ea7db19019615a8aa4444922bcd5cf9e5c) )
	ROM_LOAD32_WORD_SWAP( "lb2-006.u42", 0x1800000, 0x400000, CRC(22c57cd8) SHA1(c9eb745523005876395ff7f0b3e996994b3f1220) )
	ROM_LOAD32_WORD_SWAP( "lb2-007.u37", 0x1800002, 0x400000, CRC(31f957b3) SHA1(ab1c4c50c2d5361ba8db047feb714423d84e6df4) )

	ROM_REGION( 0x008000, REGION_CPU2, 0 ) /* AT89c52 */
	/* This is the first 2K of rom1.u111 from landbrk, verify against the internal dump when decapped */
	ROM_LOAD( "lb.103", 0x0000, 0x0800, BAD_DUMP CRC(92797034) SHA1(b600f19972986b2e09c56be0ea0c09f92a9fe422) ) /* MCU internal 2K flash */

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "lb_2.108", 0x00000, 0x80000, CRC(a99182d7) SHA1(628c8d09efb3917a4e97d9e02b6b0ca1f339825d) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "lb.107", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "lb_3.u97",    0x00000, 0x80000, CRC(5b34dff0) SHA1(1668763e977e272781ddcc74beba97b53477cc9d) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( landbrkb )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "lb_040.u43", 0x00000, 0x80000, CRC(a81d681b) SHA1(e92b0217a86271dd1e51bef75f5b4fda7a8415ed) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "lb2-000.u39", 0x0000000, 0x400000, CRC(b37faf7a) SHA1(30e9af3957ada7c72d85f55add221c2e9b3ea823) )
	ROM_LOAD32_WORD_SWAP( "lb2-001.u34", 0x0000002, 0x400000, CRC(07e620c9) SHA1(19f95316208fb4e52cef78f18c5d93460a644566) )
	ROM_LOAD32_WORD_SWAP( "lb2-002.u40", 0x0800000, 0x400000, CRC(3bb4bca6) SHA1(115029be4a4e322549a35f3ae5093ec161e9a421) )
	ROM_LOAD32_WORD_SWAP( "lb2-003.u35", 0x0800002, 0x400000, CRC(28ce863a) SHA1(1ba7d8be0ed4459dbdf99df18a2ad817904b9f04) )
	ROM_LOAD32_WORD_SWAP( "lb2-004.u41", 0x1000000, 0x400000, CRC(cbe84b06) SHA1(52505939fb88cd24f409c795fe5ceed5b41a52c2) )
	ROM_LOAD32_WORD_SWAP( "lb2-005.u36", 0x1000002, 0x400000, CRC(350c77a3) SHA1(231e65ea7db19019615a8aa4444922bcd5cf9e5c) )
	ROM_LOAD32_WORD_SWAP( "lb2-006.u42", 0x1800000, 0x400000, CRC(22c57cd8) SHA1(c9eb745523005876395ff7f0b3e996994b3f1220) )
	ROM_LOAD32_WORD_SWAP( "lb2-007.u37", 0x1800002, 0x400000, CRC(31f957b3) SHA1(ab1c4c50c2d5361ba8db047feb714423d84e6df4) )

	ROM_REGION( 0x008000, REGION_CPU2, 0 ) /* AT89c52 */
	/* This is the first 2K of rom1.u111 from landbrk, verify against the internal dump when decapped */
	ROM_LOAD( "lb.103", 0x0000, 0x0800, BAD_DUMP CRC(92797034) SHA1(b600f19972986b2e09c56be0ea0c09f92a9fe422) ) /* MCU internal 2K flash */

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "lb_2.108", 0x00000, 0x80000, CRC(a99182d7) SHA1(628c8d09efb3917a4e97d9e02b6b0ca1f339825d) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "lb.107", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "lb_3.u97",    0x00000, 0x80000, CRC(5b34dff0) SHA1(1668763e977e272781ddcc74beba97b53477cc9d) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( penfan )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "pfg.u43", 0x00000, 0x80000, CRC(84977191) SHA1(2566bcbf0815e02d27cad6f2118eb3a1ed7e9ebc) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASEFF ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "00.u5", 0x0000000, 0x200000, CRC(77ce2855) SHA1(715d12db11871750b886406673a6f3934b0b1a57) )
	ROM_LOAD32_WORD_SWAP( "01.u1", 0x0000002, 0x200000, CRC(a7d7299d) SHA1(e0c4d399ac0d2525d80249d908c72a51b701e9b0) )
	ROM_LOAD32_WORD_SWAP( "02.u6", 0x0400000, 0x200000, CRC(79b05a66) SHA1(8e6ffa751267147679fde84b5c8b9ef954e4a1d0) )
	ROM_LOAD32_WORD_SWAP( "03.u2", 0x0400002, 0x200000, CRC(bddd9ad8) SHA1(5ceb9d7162393e83527e9de7599eff7dd978c614) )
	ROM_LOAD32_WORD_SWAP( "04.u7", 0x0800000, 0x200000, CRC(9fba61bd) SHA1(6605d0a9eb7c9d0c956ca7cfafc5960c78e868de) )
	ROM_LOAD32_WORD_SWAP( "05.u3", 0x0800002, 0x200000, CRC(ed34befb) SHA1(dde5dfe82789bbe542fb39881bd0eab6597efd9f) )
	ROM_LOAD32_WORD_SWAP( "06.u8", 0x0c00000, 0x200000, CRC(cc3dff54) SHA1(256f5cc407d5a991afcfc6f97f61bd24904cc412) )
	ROM_LOAD32_WORD_SWAP( "07.u4", 0x0c00002, 0x200000, CRC(9e33a480) SHA1(74da19dc02e838e6d20ff522611eb6d30e961483) )
	ROM_LOAD32_WORD_SWAP( "08.u15", 0x1000000, 0x200000, CRC(89449f18) SHA1(820dc480d6e1d11a70eea2ad536f7c1a6a18c863) )
	ROM_LOAD32_WORD_SWAP( "09.u10", 0x1000002, 0x200000, CRC(2b07cba0) SHA1(1a1fbca6f60482d8255665270cdfc6518b333338) )
	ROM_LOAD32_WORD_SWAP( "10.u16", 0x1400000, 0x200000, CRC(738abbaa) SHA1(e261baf79e28b0b20dabaea6040cb1064f33baa5) )
	ROM_LOAD32_WORD_SWAP( "11.u11", 0x1400002, 0x200000, CRC(ddcd2bae) SHA1(c4fa5ebbaf801a7f06222150658033955966fe1b) )
	ROM_LOAD32_WORD_SWAP( "12.u17", 0x1800000, 0x200000, CRC(2eed0f64) SHA1(3b9e65e41d8699a93ea74225ba12a3f66ecba11d) )
	ROM_LOAD32_WORD_SWAP( "13.u12", 0x1800002, 0x200000, CRC(cc3068a8) SHA1(0022fad5a4d36678d35e99092c870f2b99d3d8d4) )
	ROM_LOAD32_WORD_SWAP( "14.u18", 0x1c00000, 0x200000, CRC(20a9a08e) SHA1(fe4071cdf78d362bccaee92cdc70c66f7e30f817) ) /* not checked by rom check */
	ROM_LOAD32_WORD_SWAP( "15.u13", 0x1c00002, 0x200000, CRC(872fa9c4) SHA1(4902faa97c9a3a9671cfefc6a711cfcd25f2d6bc) ) /* not checked by rom check */

	ROM_REGION( 0x008000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "pfg.u111", 0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "pfg.u108", 0x00000, 0x80000, CRC(ac97c23b) SHA1(85319cbff811c84af2a802c2f609bd58cf9e7bc3) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "pfg.u107", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "pfg.u97",     0x00000, 0x80000, CRC(0c713eef) SHA1(4c4ea19fec5af4f0cb983c8b9f71152d05c15047) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( penfana )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "27c040.u43", 0x00000, 0x80000, CRC(a7637f8b) SHA1(aadfaa03b43cd325ddbc04fe7b60ca704a9891a5) ) /* no rom label or sticker */

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASEFF ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "00.u5", 0x0000000, 0x200000, CRC(77ce2855) SHA1(715d12db11871750b886406673a6f3934b0b1a57) )
	ROM_LOAD32_WORD_SWAP( "01.u1", 0x0000002, 0x200000, CRC(a7d7299d) SHA1(e0c4d399ac0d2525d80249d908c72a51b701e9b0) )
	ROM_LOAD32_WORD_SWAP( "02.u6", 0x0400000, 0x200000, CRC(79b05a66) SHA1(8e6ffa751267147679fde84b5c8b9ef954e4a1d0) )
	ROM_LOAD32_WORD_SWAP( "03.u2", 0x0400002, 0x200000, CRC(bddd9ad8) SHA1(5ceb9d7162393e83527e9de7599eff7dd978c614) )
	ROM_LOAD32_WORD_SWAP( "04.u7", 0x0800000, 0x200000, CRC(9fba61bd) SHA1(6605d0a9eb7c9d0c956ca7cfafc5960c78e868de) )
	ROM_LOAD32_WORD_SWAP( "05.u3", 0x0800002, 0x200000, CRC(ed34befb) SHA1(dde5dfe82789bbe542fb39881bd0eab6597efd9f) )
	ROM_LOAD32_WORD_SWAP( "06.u8", 0x0c00000, 0x200000, CRC(cc3dff54) SHA1(256f5cc407d5a991afcfc6f97f61bd24904cc412) )
	ROM_LOAD32_WORD_SWAP( "07.u4", 0x0c00002, 0x200000, CRC(9e33a480) SHA1(74da19dc02e838e6d20ff522611eb6d30e961483) )
	ROM_LOAD32_WORD_SWAP( "08.u15", 0x1000000, 0x200000, CRC(89449f18) SHA1(820dc480d6e1d11a70eea2ad536f7c1a6a18c863) )
	ROM_LOAD32_WORD_SWAP( "09.u10", 0x1000002, 0x200000, CRC(2b07cba0) SHA1(1a1fbca6f60482d8255665270cdfc6518b333338) )
	ROM_LOAD32_WORD_SWAP( "10.u16", 0x1400000, 0x200000, CRC(738abbaa) SHA1(e261baf79e28b0b20dabaea6040cb1064f33baa5) )
	ROM_LOAD32_WORD_SWAP( "11.u11", 0x1400002, 0x200000, CRC(ddcd2bae) SHA1(c4fa5ebbaf801a7f06222150658033955966fe1b) )
	ROM_LOAD32_WORD_SWAP( "12.u17", 0x1800000, 0x200000, CRC(2eed0f64) SHA1(3b9e65e41d8699a93ea74225ba12a3f66ecba11d) )
	ROM_LOAD32_WORD_SWAP( "13.u12", 0x1800002, 0x200000, CRC(cc3068a8) SHA1(0022fad5a4d36678d35e99092c870f2b99d3d8d4) )
	/* The 3.03P version doesn't even have these populated */
	/* ROM_LOAD32_WORD_SWAP( "14.u18", 0x1c00000, 0x200000, CRC(20a9a08e) SHA1(fe4071cdf78d362bccaee92cdc70c66f7e30f817) ) // not checked by rom check */
	/* ROM_LOAD32_WORD_SWAP( "15.u13", 0x1c00002, 0x200000, CRC(872fa9c4) SHA1(4902faa97c9a3a9671cfefc6a711cfcd25f2d6bc) ) // not checked by rom check */

	ROM_REGION( 0x008000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "pfg.u111", 0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "pfg.u108", 0x00000, 0x80000, CRC(ac97c23b) SHA1(85319cbff811c84af2a802c2f609bd58cf9e7bc3) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "pfg.u107", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "pfg.u97",     0x00000, 0x80000, CRC(0c713eef) SHA1(4c4ea19fec5af4f0cb983c8b9f71152d05c15047) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( stealsee )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "ss.u43", 0x00000, 0x80000, CRC(b0a1a965) SHA1(e13f336035a266da66ca8f95b92cac7295323989) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASEFF ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "00.u5", 0x0000000, 0x200000, CRC(59d247a7) SHA1(a206cbb27f8054baca76dc72e6f45be4c9a914b1) ) /* FIXED BITS (xxxxxxxx0xxxxxxx) */
	ROM_LOAD32_WORD_SWAP( "01.u1", 0x0000002, 0x200000, CRC(255764f2) SHA1(b1d25898961ddbed9865620269cb0cd0ab506cd9) )
	ROM_LOAD32_WORD_SWAP( "02.u6", 0x0400000, 0x200000, CRC(ebc33180) SHA1(7f59263754e9e2c32a5942daed60770dc4d4f6b5) )
	ROM_LOAD32_WORD_SWAP( "03.u2", 0x0400002, 0x200000, CRC(a81f9b6d) SHA1(0bc018f1503c2d43ba0b089cb1476dfc276af94a) )
	ROM_LOAD32_WORD_SWAP( "04.u7", 0x0800000, 0x200000, CRC(24bf37ad) SHA1(393bd11afd0135190d0c72f6affb625a933d8685) )
	ROM_LOAD32_WORD_SWAP( "05.u3", 0x0800002, 0x200000, CRC(ef6b9450) SHA1(ef99a2e4127890b2e954547371eddcb364c74503) )
	ROM_LOAD32_WORD_SWAP( "06.u8", 0x0c00000, 0x200000, CRC(284629c6) SHA1(46d3beb68885faff40f9abe5fdbc84547b94937d) )
	ROM_LOAD32_WORD_SWAP( "07.u4", 0x0c00002, 0x200000, CRC(a64d4434) SHA1(58ac9eef27a39d06723a13e7702d1c77d09eb9a5) )
	ROM_LOAD32_WORD_SWAP( "08.u15", 0x1000000, 0x200000, CRC(861eab08) SHA1(280c833553fb70252deb801a93b0685212e249fe) )
	ROM_LOAD32_WORD_SWAP( "09.u10", 0x1000002, 0x200000, CRC(fd96282e) SHA1(30e35bf61ad3fdd9bc2c384edd8619d8850f5c49) )
	ROM_LOAD32_WORD_SWAP( "10.u16", 0x1400000, 0x200000, CRC(761e0a26) SHA1(d9d73f9cf9d00e35298b5edfc4872a36019c9fcd) ) /* FIXED BITS (xxxxxxxx0000000x) */
	ROM_LOAD32_WORD_SWAP( "11.u11", 0x1400002, 0x200000, CRC(574571e7) SHA1(8507b34c5b00253bf76d587e5a9e33aa71788139) ) /* FIXED BITS (xxxxxxxx0000000x) */
	/* these 4 are blank (0xff fill) but that appears to be correct. */
	ROM_LOAD32_WORD_SWAP( "12.u17", 0x1800000, 0x200000, CRC(9a4109e5) SHA1(ba59caac5f5a80fc52c507d8a47f322a380aa9a1) )
	ROM_LOAD32_WORD_SWAP( "13.u12", 0x1800002, 0x200000, CRC(9a4109e5) SHA1(ba59caac5f5a80fc52c507d8a47f322a380aa9a1) )
	ROM_LOAD32_WORD_SWAP( "14.u18", 0x1c00000, 0x200000, CRC(9a4109e5) SHA1(ba59caac5f5a80fc52c507d8a47f322a380aa9a1) )
	ROM_LOAD32_WORD_SWAP( "15.u13", 0x1c00002, 0x200000, CRC(9a4109e5) SHA1(ba59caac5f5a80fc52c507d8a47f322a380aa9a1) )

	ROM_REGION( 0x008000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "ss.u111", 0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "ss.u108", 0x00000, 0x80000, CRC(95bd136d) SHA1(a6e2d75fc5e8d600d4dceab13c596f6a7edb6e72) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "ss.u107", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "ss.u97",      0x00000, 0x80000, CRC(56c9f4a4) SHA1(dfc7cb8b68ec9e77854287b8998131e3ef4ca18d) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( candy )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "cc.u43", 0x00000, 0x80000, CRC(837c9967) SHA1(ccb38ec986d7cd598a48ee1c3806566c360fd783) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASEFF ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "00.u5", 0x0000000, 0x200000, CRC(04bc53e4) SHA1(093651c4d4148dc36260d7a6cd8c322ba9a63195) )
	ROM_LOAD32_WORD_SWAP( "01.u1", 0x0000002, 0x200000, CRC(288229f1) SHA1(56e3ae101f8acc5d1e9bcc28b74ee48aa456bf28) )
	ROM_LOAD32_WORD_SWAP( "02.u6", 0x0400000, 0x200000, CRC(5d3b130c) SHA1(e247d0dd3a1909296c2a754733f10170d264825c) )
	ROM_LOAD32_WORD_SWAP( "03.u2", 0x0400002, 0x200000, CRC(e36cc85c) SHA1(897955effd178aa3889bacabaede4f39efdeee4b) )
	ROM_LOAD32_WORD_SWAP( "04.u7", 0x0800000, 0x200000, CRC(5090624c) SHA1(60973f3b7a4e62ad39faed1d1d108058f4990ab0) )
	ROM_LOAD32_WORD_SWAP( "05.u3", 0x0800002, 0x200000, CRC(c9e7c5d3) SHA1(0495fde350125a39150d14caf2b801e21924cbe4) )
	ROM_LOAD32_WORD_SWAP( "06.u8", 0x0c00000, 0x200000, CRC(e3b65d10) SHA1(fdade9b9a1eb8444ddb96f8712910ab9d5ab17a7) )
	ROM_LOAD32_WORD_SWAP( "07.u4", 0x0c00002, 0x200000, CRC(5bf4cb29) SHA1(7c2247b85cd55533d13e5fa96ffdb6ee8ec025b6) )
	ROM_LOAD32_WORD_SWAP( "08.u15", 0x1000000, 0x200000, CRC(296f3ec3) SHA1(3bfdbab85e178f13d8a713249785fc8b04de91d5) )
	ROM_LOAD32_WORD_SWAP( "09.u10", 0x1000002, 0x200000, CRC(2ab8f847) SHA1(f0573a365a8dede78257b7d6d6699d235d04229c) )
	ROM_LOAD32_WORD_SWAP( "10.u16", 0x1400000, 0x200000, CRC(f382e9e8) SHA1(2498b84fc559412e83be2b607fda1e1f37edd345) )
	ROM_LOAD32_WORD_SWAP( "11.u11", 0x1400002, 0x200000, CRC(545ef2bf) SHA1(cf81a7e215de8b18967ef4ac8e76d8e470bc45bd) )
	ROM_LOAD32_WORD_SWAP( "12.u17", 0x1800000, 0x200000, CRC(8d125f1a) SHA1(6d0a562ec40efde9540996f34351e05cebee4154) )
	ROM_LOAD32_WORD_SWAP( "13.u12", 0x1800002, 0x200000, CRC(a10ea2e8) SHA1(9780ba4b718b09474af49d15508031200164f3e9) )
	ROM_LOAD32_WORD_SWAP( "14.u18", 0x1c00000, 0x200000, CRC(7cdd8639) SHA1(bdffcb2eeff10b7b3de5d178c766619205dd6f21) ) /* not checked by rom check */
	ROM_LOAD32_WORD_SWAP( "15.u13", 0x1c00002, 0x200000, CRC(8b0cf884) SHA1(5acdd084732a15c4a452766bb53bd0e908c1e6f0) ) /* not checked by rom check */

	ROM_REGION( 0x008000, REGION_CPU2, 0 )  /* Sound (80c301) CPU Code */
	ROM_LOAD( "cc.u111", 0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "cc.u108", 0x00000, 0x80000, CRC(6eedb497) SHA1(d9c7322cba0efa21bef72bc6b1465aa45e8caef6) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "hc_u107.bin", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "cc.u97",      0x00000, 0x80000, CRC(1400c878) SHA1(d643a9fa930d3a945786a2bb90919a0f6404c625) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( fort2b )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "1.u43",        0x00000, 0x80000, CRC(b2279485) SHA1(022591b260be28820f04a1c1fdd61cb9b68d6703) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "00.u5", 0x0000000, 0x200000, CRC(4437b595) SHA1(b87518110955947264d93b1f377289f1741ce5dc) )
	ROM_LOAD32_WORD_SWAP( "01.u1", 0x0000002, 0x200000, CRC(2a410aed) SHA1(def822ead339180aa3e0ebb266b6a6eb1271a2ae) )
	ROM_LOAD32_WORD_SWAP( "02.u6", 0x0400000, 0x200000, CRC(12f0e4c0) SHA1(fa1e1c3510af61b4058507f1aca801377cafffb4) )
	ROM_LOAD32_WORD_SWAP( "03.u2", 0x0400002, 0x200000, CRC(aaa7c45a) SHA1(fa06932ab1d41eddd384785f1b2b4dc70046da0f) )
	ROM_LOAD32_WORD_SWAP( "04.u7", 0x0800000, 0x200000, CRC(428070d2) SHA1(3e25c644be28fd64e8ea60a5b6c675ce2a84ec91) )
	ROM_LOAD32_WORD_SWAP( "05.u3", 0x0800002, 0x200000, CRC(a66f9ba9) SHA1(3984c42358403b692b7e09b5849c2444578305f0) )
	ROM_LOAD32_WORD_SWAP( "06.u8", 0x0c00000, 0x200000, CRC(899d318e) SHA1(3bd552eae9985928fe211186f1913c155cbde1a5) )
	ROM_LOAD32_WORD_SWAP( "07.u4", 0x0c00002, 0x200000, CRC(c4644798) SHA1(3debeef3abc6ce4aea5eb0c6be9f99689a9f111c) )
	ROM_LOAD32_WORD_SWAP( "08.u15", 0x1000000, 0x200000, CRC(ce0cccfc) SHA1(42cb6698e9168712699616d46ece5a6482825e87) )
	ROM_LOAD32_WORD_SWAP( "09.u10", 0x1000002, 0x200000, CRC(5b7de0f1) SHA1(f0ee1c6d0766fec95d77d46a9c68b8c3b0d09dde) )
	ROM_LOAD32_WORD_SWAP( "10.u16", 0x1400000, 0x200000, CRC(b47fc014) SHA1(e1094bc8a3edff635c4abe311a7902a714b9102c) )
	ROM_LOAD32_WORD_SWAP( "11.u11", 0x1400002, 0x200000, CRC(7113d3f9) SHA1(5c34b2b21bb09c5dec075fabfd426c143a0a8dc2) )
	ROM_LOAD32_WORD_SWAP( "12.u17", 0x1800000, 0x200000, CRC(8c4b63a6) SHA1(2493c9e9547cb06fbdc6240fb67b15047b66a5fd) )
	ROM_LOAD32_WORD_SWAP( "13.u12", 0x1800002, 0x200000, CRC(1d9b9995) SHA1(e18b93c244d8e959053dff66e2e5e4341e2b8034) )
	ROM_LOAD32_WORD_SWAP( "14.u18", 0x1c00000, 0x200000, CRC(450fa784) SHA1(d1244b94be6571f1f8930154778362af5cd4c334) )
	ROM_LOAD32_WORD_SWAP( "15.u13", 0x1c00002, 0x200000, CRC(c1f02d5c) SHA1(73fe9e654c097cd57863b49545c6aa05996a7645) )

	ROM_REGION( 0x08000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "4.u111",       0x00000, 0x08000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "3.u108",       0x00000, 0x80000, CRC(9b996b60) SHA1(c4e34601f754ae2908dd6d59ea9da0c5c6f56f2d) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "5.u107",       0x00000, 0x08000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sapmle ROMs */
	ROM_LOAD( "2.u97",        0x00000, 0x80000, CRC(8a431b14) SHA1(5a9824280f30ef2e7b7f16652b2f9f9559cb764f) )
	ROM_LOAD( "qs1001a.u96",  0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( fort2ba )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "ftii012.u43", 0x00000, 0x80000, CRC(6424e05f) SHA1(2f02f103de180561e372ce897f8410a11c4cb58d) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "ftii000.u39", 0x0000000, 0x400000, CRC(be74121d) SHA1(ee072044f84e11c48537d79bd9766bf8cc28f002) )
	ROM_LOAD32_WORD_SWAP( "ftii004.u34", 0x0000002, 0x400000, CRC(d4399f98) SHA1(88f5a1097f44d2070cfc96c9cd83342d1975dcfe) )
	ROM_LOAD32_WORD_SWAP( "ftii001.u40", 0x0800000, 0x400000, CRC(35c396ff) SHA1(d05dee021e1a93e224b05949c18a5107e0aceb4d) )
	ROM_LOAD32_WORD_SWAP( "ftii005.u35", 0x0800002, 0x400000, CRC(ff553679) SHA1(d9f1ebc28098a20a59b76ee859527e946c82a1df) )
	ROM_LOAD32_WORD_SWAP( "ftii002.u41", 0x1000000, 0x400000, CRC(1d79ed5a) SHA1(0319392dbfe4a20be462ca9cc5a66575ba0a32b4) )
	ROM_LOAD32_WORD_SWAP( "ftii006.u36", 0x1000002, 0x400000, CRC(c6049bbc) SHA1(bd9231b5fe1a7307668960c1f9f188f4a49f1c45) )
	ROM_LOAD32_WORD_SWAP( "ftii003.u42", 0x1800000, 0x400000, CRC(3cac1efe) SHA1(aca009a39b5d6049e3cf234f4412868a569ffb18) )
	ROM_LOAD32_WORD_SWAP( "ftii007.u37", 0x1800002, 0x400000, CRC(a583a672) SHA1(b013fbfaa1e3f573a305e6346e50b930766daa1d) )

	ROM_REGION( 0x08000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "ftii008.u111", 0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "ftii009.u108", 0x00000, 0x80000, CRC(9b996b60) SHA1(c4e34601f754ae2908dd6d59ea9da0c5c6f56f2d) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "ftii010.u107", 0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "ftii011.u97",  0x00000, 0x80000, CRC(8a431b14) SHA1(5a9824280f30ef2e7b7f16652b2f9f9559cb764f) )
	ROM_LOAD( "qs1001a.u96",  0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( puzzlekg )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "u43.bin",      0x00000, 0x80000, CRC(c3db7424) SHA1(5ee2be0f06fddb0c74fc6e82679b275cc4e86bcc) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "u10.bin", 0x0000000, 0x200000, CRC(c9c3064b) SHA1(10a46d4674c1ef64e50dfcb5eb44953206fe6163) )
	ROM_LOAD32_WORD_SWAP( "u1.bin",  0x0000002, 0x200000, CRC(6b4b369d) SHA1(3f528e557f2846d7c50afa332797e8bc541eeba8) )
	ROM_LOAD32_WORD_SWAP( "u11.bin", 0x0400000, 0x200000, CRC(92615236) SHA1(dc602cb4c2a3d671cc60b075b399cf3efb67d3d3) )
	ROM_LOAD32_WORD_SWAP( "u2.bin",  0x0400002, 0x200000, CRC(e76bbd1d) SHA1(6c191e3c4c363132abf5f62882a40a0fbf0fb7ad) )
	ROM_LOAD32_WORD_SWAP( "u14.bin", 0x0800000, 0x200000, CRC(f5aa39d1) SHA1(6dde4c63cde388313370ed0cbf410965cfdfdaaa) )
	ROM_LOAD32_WORD_SWAP( "u5.bin",  0x0800002, 0x200000, CRC(88bb70cf) SHA1(9f6e7a97c7ee98d80a362395bcdcde25ceccec09) )
	ROM_LOAD32_WORD_SWAP( "u15.bin", 0x0c00000, 0x200000, CRC(bcc1f74d) SHA1(b2ee9b3761f77663a8f412fb3d3a724746e77c75) )
	ROM_LOAD32_WORD_SWAP( "u6.bin",  0x0c00002, 0x200000, CRC(ab2248ff) SHA1(fcef9028973e7e8cc3a0b8bb1f4a261f24f49081) )
	ROM_LOAD32_WORD_SWAP( "u12.bin", 0x1000000, 0x200000, CRC(1794973d) SHA1(09000781c87fa407a49addd35660517870fc997b) )
	ROM_LOAD32_WORD_SWAP( "u3.bin",  0x1000002, 0x200000, CRC(0980e877) SHA1(325687d8f9f8bfe55a53d3bd9a857504738a4633) )
	ROM_LOAD32_WORD_SWAP( "u13.bin", 0x1400000, 0x200000, CRC(31de6d19) SHA1(6d270d83f6c49fa8e0fc5a8ec63d8ba9e6c99105) )
	ROM_LOAD32_WORD_SWAP( "u4.bin",  0x1400002, 0x200000, CRC(2706f23c) SHA1(a4ade1c243640a26b673e3f9d83de8c0b6927c74) )
	ROM_LOAD32_WORD_SWAP( "u16.bin", 0x1800000, 0x200000, CRC(c2d09171) SHA1(d74ccc92cd11fef52a13f3bd2c4835131f3262c2) )
	ROM_LOAD32_WORD_SWAP( "u7.bin",  0x1800002, 0x200000, CRC(52405e69) SHA1(e27648bb1e02c539758bf9223efab13360f6cd55) )
	ROM_LOAD32_WORD_SWAP( "u17.bin", 0x1c00000, 0x200000, CRC(234b7261) SHA1(6bb95b8258133cc802f076c15e69c5412272e960) )
	ROM_LOAD32_WORD_SWAP( "u8.bin",  0x1c00002, 0x200000, CRC(8f4e50d7) SHA1(78808f0193a13467b45c84aef7f6a8f1cfe24feb) )

	ROM_REGION( 0x08000, REGION_CPU2, 0 ) /* Sound (80c301) CPU Code */
	ROM_LOAD( "u111.bin",    0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "u108.bin",    0x00000, 0x80000, CRC(e4555c6b) SHA1(128196a5b47d13ee7163981043b96f7b4b27204b) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u107.bin",    0x0000, 0x8000, CRC(f3add818) SHA1(96e77950154ced9f3234200de2aa29060c00d47f) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "u97.bin",     0x00000, 0x80000, CRC(f4604ce8) SHA1(e061b203ef5df386120dbf089ece094d16a1b59b) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( hidctch3 )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "u43",        0x00000, 0x80000, CRC(7b861339) SHA1(fca7d47d7d538774ec6462deebc0a367ac073b67) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "00", 0x0000000, 0x200000, CRC(7fe5cd46) SHA1(8190614a1cf1df6472590b43036200a1075bfe58) )
	ROM_LOAD32_WORD_SWAP( "01", 0x0000002, 0x200000, CRC(09463ec9) SHA1(0287da2e65521a61c06ad927e913243d023f0d72) )
	ROM_LOAD32_WORD_SWAP( "02", 0x0400000, 0x200000, CRC(e5a08ebf) SHA1(0ce2414b547a027710ee4ea8f890cc2fa23dff9a) )
	ROM_LOAD32_WORD_SWAP( "03", 0x0400002, 0x200000, CRC(b942b041) SHA1(e8b17766bc6ae966109cbfdc0d682c5bc19f196c) )
	ROM_LOAD32_WORD_SWAP( "04", 0x0800000, 0x200000, CRC(d25256de) SHA1(4f46f37b8245aea39a44cb43de36eefdbb8d8697) )
	ROM_LOAD32_WORD_SWAP( "05", 0x0800002, 0x200000, CRC(6ea89d41) SHA1(24df7802c2756bb8b03632287b17361924e5cb86) )
	ROM_LOAD32_WORD_SWAP( "06", 0x0c00000, 0x200000, CRC(67d3df6c) SHA1(2026c77fc5f621e5f3b2696d5acb91fabab4b439) )
	ROM_LOAD32_WORD_SWAP( "07", 0x0c00002, 0x200000, CRC(74698a22) SHA1(75370c2804c0f1b0ded3a487c2fc0107716d3e0c) )
	ROM_LOAD32_WORD_SWAP( "08", 0x1000000, 0x200000, CRC(0bf28c1f) SHA1(058e5157314687b6af3bd58495f3e2eaee9bf7f1) )
	ROM_LOAD32_WORD_SWAP( "09", 0x1000002, 0x200000, CRC(8a5960ce) SHA1(308f7aa586f781dbc280c288594d9a588d22220a) )
	ROM_LOAD32_WORD_SWAP( "10", 0x1400000, 0x200000, CRC(58999d26) SHA1(4f7a0050a4b2452563bb6af26236443ef2e24eb2) )
	ROM_LOAD32_WORD_SWAP( "11", 0x1400002, 0x200000, CRC(25f21007) SHA1(dc7d77ad35c34583d0dc08908535d94afcf9d10c) )
	ROM_LOAD32_WORD_SWAP( "12", 0x1800000, 0x200000, CRC(c39eba49) SHA1(eb9e15b7087d16029bfaddde8e8c2c447cb3cf73) )
	ROM_LOAD32_WORD_SWAP( "13", 0x1800002, 0x200000, CRC(20feaaf1) SHA1(b591b99e02596a94ad0aeab830dc550eb5c9a8a6) )
	ROM_LOAD32_WORD_SWAP( "14", 0x1c00000, 0x200000, CRC(6c042967) SHA1(e81ec2bf4fe5880d283e76bebf5e22d60f0588f9) )
	ROM_LOAD32_WORD_SWAP( "15", 0x1c00002, 0x200000, CRC(a49c0834) SHA1(64ca242cbf3ad6160b79ea2cb8ca4e4958d40e59) )

	ROM_REGION( 0x008000, REGION_CPU2, 0 ) /* GMS90C32 */
	ROM_LOAD( "u111",        0x0000, 0x8000, CRC(79012474) SHA1(09a2d5705d7bc52cc2d1644c87c1e31ee44813ef) )

	ROM_REGION( 0x080000, REGION_SOUND2, 0 ) /* Music data */
	ROM_LOAD( "u108",        0x00000, 0x80000, CRC(4a7de2e1) SHA1(89da2423f22f98886d7cac807964b1e52398ee19) )

	ROM_REGION( 0x008000, REGION_CPU3, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u107",        0x0000, 0x8000, CRC(afd5263d) SHA1(71ace1b749d8a6b84d08b97185e7e512d04e4b8d) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP sample ROMs */
	ROM_LOAD( "u97",         0x00000, 0x80000, CRC(6d37aa1a) SHA1(6827e500d9bf66e2e9236be563456ff88c78db91) )
	ROM_LOAD( "qs1001a.u96", 0x80000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END


/***************************************************************************
    Driver init
***************************************************************************/

static void eolith_postload(void)
{
}

static void eolith_init_common(void)
{
	memory_set_bankptr(1, memory_region(REGION_USER1));
	memory_set_bankptr(2, memory_region(REGION_USER2));

	eolith_init_speedup();
	eolith_stealsee = (strcmp(Machine->gamedrv->name, "stealsee") == 0);
	eolith_soundlatch = 0;
	eolith_sndbank = 0;
	eolith_sound_txd = 0;
	eolith_serial_head = eolith_serial_count = 0;

	qs1000_init(2, REGION_CPU3, REGION_SOUND1, 0);
	i8051_set_serial_tx_callback(1, eolith_serial_tx);
	i8051_set_serial_rx_callback(2, eolith_serial_rx);

	state_save_register_int  ("eolith", 0, "soundlatch", &eolith_soundlatch);
	state_save_register_int  ("eolith", 0, "sndbank", &eolith_sndbank);
	state_save_register_int  ("eolith", 0, "sound_txd", &eolith_sound_txd);
	state_save_register_UINT8("eolith", 0, "serial_fifo", eolith_serial_fifo, EOLITH_SERIAL_FIFO);
	state_save_register_int  ("eolith", 0, "serial_head", &eolith_serial_head);
	state_save_register_int  ("eolith", 0, "serial_count", &eolith_serial_count);
	state_save_register_func_postload(eolith_postload);
}

static void patch_mcu_protection(UINT32 address)
{
	data32_t *rombase = (data32_t *)memory_region(REGION_USER1);
	rombase[address / 4] = (rombase[address / 4] & 0xffff) | 0x03000000;	/* change BR to NOP */
}

static DRIVER_INIT( eolith )
{
	eolith_coin_counter_bit = 0;
	eolith_init_common();
}

static DRIVER_INIT( landbrk )
{
	eolith_coin_counter_bit = 0x1000;
	eolith_init_common();
}

static DRIVER_INIT( landbrka )
{
	patch_mcu_protection(0x14f00);
	eolith_coin_counter_bit = 0x2000;
	eolith_init_common();
}

static DRIVER_INIT( landbrkb )
{
	patch_mcu_protection(0x14da8);
	eolith_coin_counter_bit = 0x2000;
	eolith_init_common();
}

static DRIVER_INIT( hidctch2 )
{
	patch_mcu_protection(0x0bcc8);
	eolith_coin_counter_bit = 0;
	eolith_init_common();
}

static DRIVER_INIT( hidnc2k )
{
	patch_mcu_protection(0x17b2c);
	eolith_coin_counter_bit = 0;
	eolith_init_common();
}

static DRIVER_INIT( hidctch3 )
{
	eolith_coin_counter_bit = 0;
	eolith_init_common();
	memory_install_write32_handler(0, ADDRESS_SPACE_PROGRAM, 0xfc200000, 0xfc200003, 0, 0, MWA32_NOP);	/* pens vibration */
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0xfce00000, 0xfce00003, 0, 0, hidctch3_pen1_r);
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0xfce80000, 0xfce80003, 0, 0, hidctch3_pen1_r);
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0xfcf00000, 0xfcf00003, 0, 0, hidctch3_pen2_r);
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0xfcf80000, 0xfcf80003, 0, 0, hidctch3_pen2_r);
}

/***************************************************************************
    KlonDike+ (Eolith 16-bit board: E1-16T, 93C66, OKI M6295)
    MAME: eolith16.cpp
***************************************************************************/

static UINT8 *klondkp_vram;		/* 0x20000 bytes, big endian, 2 banks */
static int klondkp_vrambank;

static READ16_HANDLER( klondkp_vram_r )
{
	const UINT8 *v = &klondkp_vram[klondkp_vrambank * 0x10000 + offset * 2];
	return (v[0] << 8) | v[1];
}

static WRITE16_HANDLER( klondkp_vram_w )
{
	UINT8 *v = &klondkp_vram[klondkp_vrambank * 0x10000 + offset * 2];
	if (!(mem_mask & 0xff00))
		v[0] = data >> 8;
	if (!(mem_mask & 0x00ff))
		v[1] = data & 0xff;
}

static WRITE16_HANDLER( klondkp_eeprom_w )
{
	if (mem_mask & 0x00ff)
		return;
	klondkp_vrambank = ((data & 0x80) >> 7) ^ 1;
	coin_counter_w(0, data & 1);
	EEPROM_set_cs_line((data & 0x10) ? CLEAR_LINE : ASSERT_LINE);
	EEPROM_set_clock_line((data & 0x20) ? ASSERT_LINE : CLEAR_LINE);
	EEPROM_write_bit((data & 0x40) ? 1 : 0);
	/* data & 0x100 and data & 0x004 always set */
}

static READ16_HANDLER( klondkp_custom_r )
{
	/* bit 4 = eeprom, bit 7 = vblank (active low), others unused (active low) */
	data16_t res = 0xff6f;
	eolith_speedup_read();
	res |= EEPROM_read_bit() << 4;
	if (!eolith_vblank())
		res |= 0x80;
	return res;
}

static READ16_HANDLER( klondkp_system_r ) { return readinputport(0); }
static READ16_HANDLER( klondkp_inputs_r ) { return readinputport(1); }

static READ16_HANDLER( klondkp_oki_r )
{
	return OKIM6295_status_0_r(0);
}

static WRITE16_HANDLER( klondkp_oki_w )
{
	if (!(mem_mask & 0x00ff))
		OKIM6295_data_0_w(0, data & 0xff);
}

static ADDRESS_MAP_START( klondkp_map, ADDRESS_SPACE_PROGRAM, 16 )
	AM_RANGE(0x00000000, 0x001fffff) AM_READWRITE(MRA16_RAM, MWA16_RAM)
	AM_RANGE(0x50000000, 0x5000ffff) AM_READWRITE(klondkp_vram_r, klondkp_vram_w)
	AM_RANGE(0x90000000, 0x9000002f) AM_WRITE(MWA16_NOP)	/* ? */
	AM_RANGE(0xff000000, 0xff1fffff) AM_READWRITE(MRA16_BANK2, MWA16_ROM)
	AM_RANGE(0xffe40000, 0xffe40001) AM_READWRITE(klondkp_oki_r, klondkp_oki_w)
	AM_RANGE(0xffe80000, 0xffe80001) AM_WRITE(klondkp_eeprom_w)
	AM_RANGE(0xffea0000, 0xffea0001) AM_READ(klondkp_custom_r)
	AM_RANGE(0xffea0002, 0xffea0003) AM_READ(klondkp_system_r)
	AM_RANGE(0xffec0000, 0xffec0001) AM_READ(MRA16_NOP)	/* not used? */
	AM_RANGE(0xffec0002, 0xffec0003) AM_READ(klondkp_inputs_r)
	AM_RANGE(0xfff80000, 0xffffffff) AM_READWRITE(MRA16_BANK1, MWA16_ROM)
ADDRESS_MAP_END

/* 8 bits per pixel: RRRGGGBB with the resistor weights of MAME */
static PALETTE_INIT( klondkp )
{
	int c;
	for (c = 0; c < 256; c++)
	{
		int r = 0x21 * ((c >> 0) & 1) + 0x47 * ((c >> 1) & 1) + 0x97 * ((c >> 2) & 1);
		int g = 0x21 * ((c >> 3) & 1) + 0x47 * ((c >> 4) & 1) + 0x97 * ((c >> 5) & 1);
		int b = 0x55 * ((c >> 6) & 1) + 0xaa * ((c >> 7) & 1);
		palette_set_color(c, r, g, b);
	}
}

static VIDEO_START( klondkp )
{
	klondkp_vram = auto_malloc(0x20000);
	memset(klondkp_vram, 0, 0x20000);
	klondkp_vrambank = 0;
	state_save_register_UINT8("klondkp", 0, "vram", klondkp_vram, 0x20000);
	state_save_register_int("klondkp", 0, "vrambank", &klondkp_vrambank);
	return 0;
}

static VIDEO_UPDATE( klondkp )
{
	int x, y;
	int maxy = cliprect->max_y < 203 ? cliprect->max_y : 203;

	for (y = cliprect->min_y; y <= maxy; y++)
	{
		UINT16 *dest = (UINT16 *)bitmap->line[y];
		/* MAME keeps this RAM as a bank of the big endian 16-bit bus (byte
		   address A stored at A ^ 1 on little endian hosts) and draws the
		   raw array: pixel x is the byte at CPU address x ^ 1 */
		for (x = 0; x < 320; x++)
			dest[x] = Machine->pens[klondkp_vram[(y * 320 + x) ^ 1]];
	}
}

static struct OKIM6295interface klondkp_okim6295_interface =
{
	1,
	{ 1000000/132 },	/* 1 MHz, pin 7 high */
	{ REGION_SOUND1 },
	{ 100 }
};

static MACHINE_DRIVER_START( klondkp )
	MDRV_CPU_ADD_TAG("main", E116T, 60000000)	/* 60 MHz, no internal multiplier */
	MDRV_CPU_PROGRAM_MAP(klondkp_map, 0)
	MDRV_CPU_VBLANK_INT(eolith_vblank_start,1)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(3944)	/* 62 of 262 lines */

	MDRV_NVRAM_HANDLER(eolith)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(512, 262)
	MDRV_VISIBLE_AREA(0, 319, 0, 199)
	MDRV_PALETTE_LENGTH(256)

	MDRV_PALETTE_INIT(klondkp)
	MDRV_VIDEO_START(klondkp)
	MDRV_VIDEO_UPDATE(klondkp)

	/* sound hardware */
	MDRV_SOUND_ADD(OKIM6295, klondkp_okim6295_interface)
MACHINE_DRIVER_END

INPUT_PORTS_START( klondkp )
	PORT_START	/* SYSTEM */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_SERVICE_NO_TOGGLE( 0x0040, IP_ACTIVE_LOW )
	PORT_BIT( 0xff80, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* INPUTS */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0xffe0, IP_ACTIVE_LOW, IPT_UNUSED )
INPUT_PORTS_END

static DRIVER_INIT( klondkp )
{
	memory_set_bankptr(1, memory_region(REGION_USER1));
	memory_set_bankptr(2, memory_region(REGION_USER2));
	eolith_init_speedup();
	eolith_stealsee = 0;
}

ROM_START( klondkp )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x80000, REGION_USER1, 0 ) /* E1-16T program code */
	ROM_LOAD( "kd.u5",  0x000000, 0x080000, CRC(591f0c73) SHA1(a9f338204c77a724fa6a6e08d78ca89bd5191aba) )

	ROM_REGION16_BE( 0x200000, REGION_USER2, 0 ) /* gfx data */
	ROM_LOAD16_WORD_SWAP( "kd.u31", 0x000000, 0x200000, CRC(e5dd12b5) SHA1(0a0cd75cbcdccce3575e5a58ba09c88452e1a5ee) )

	ROM_REGION( 0x80000, REGION_SOUND1, 0 ) /* oki samples */
	ROM_LOAD( "kd.u28", 0x000000, 0x080000, CRC(c12112a1) SHA1(729bbaca6db933a730099a4a560a10ed99cae1c3) )
ROM_END

/***************************************************************************
    Crazy War (Eolith Vega: GMS30C2132, AT28C16, QS1000)
    MAME: vegaeo.cpp
***************************************************************************/

static UINT8 *vega_vram;		/* 2 x 0x14000 bytes */
static int vega_vbuffer;
static UINT8 vega_at28c16[0x800];
static int vega_qs_latch, vega_qs_latch_pending;

static READ32_HANDLER( vega_vram_r )
{
	const UINT8 *v = &vega_vram[0x14000 * vega_vbuffer + offset * 4];
	return (v[0] << 24) | (v[1] << 16) | (v[2] << 8) | v[3];
}

static WRITE32_HANDLER( vega_vram_w )
{
	UINT8 *v = &vega_vram[0x14000 * vega_vbuffer + offset * 4];
	int i;
	/* fast path: full dword with no transparent (0xff) byte */
	if (mem_mask == 0)
	{
		UINT32 inv = ~data;
		if (((inv - 0x01010101) & ~inv & 0x80808080) == 0)
		{
			v[0] = data >> 24;
			v[1] = data >> 16;
			v[2] = data >> 8;
			v[3] = data;
			return;
		}
	}
	/* fast path: one byte */
	switch (mem_mask)
	{
		case 0x00ffffff: if ((data >> 24) != 0xff) v[0] = data >> 24; return;
		case 0xff00ffff: if (((data >> 16) & 0xff) != 0xff) v[1] = data >> 16; return;
		case 0xffff00ff: if (((data >> 8) & 0xff) != 0xff) v[2] = data >> 8; return;
		case 0xffffff00: if ((data & 0xff) != 0xff) v[3] = data; return;
	}
	/* don't write the transparent pen */
	for (i = 0; i < 4; i++)
	{
		int shift = 24 - 8 * i;
		UINT8 b = (data >> shift) & 0xff;
		if (!(mem_mask & (0xff << shift)) && b != 0xff)
			v[i] = b;
	}
}

static READ32_HANDLER( vega_at28c16_r )
{
	return vega_at28c16[offset & 0x7ff];
}

static WRITE32_HANDLER( vega_at28c16_w )
{
	if (!(mem_mask & 0x000000ff))
		vega_at28c16[offset & 0x7ff] = data & 0xff;
}

static READ32_HANDLER( vega_palette_r )
{
	return paletteram16[offset];
}

static WRITE32_HANDLER( vega_palette_w )
{
	int c;
	if (mem_mask & 0x0000ffff)
		return;
	paletteram16[offset] = data & 0xffff;
	c = paletteram16[offset];
	palette_set_color(offset, pal5bit(c >> 10), pal5bit(c >> 5), pal5bit(c));
}

static void vega_qs_latch_cb(int data)
{
	vega_qs_latch = data;
	vega_qs_latch_pending = 1;
	qs1000_set_irq(1);
}

static WRITE32_HANDLER( vega_soundlatch_w )
{
	if (!(mem_mask & 0x000000ff))
		timer_set(TIME_NOW, data & 0xff, vega_qs_latch_cb);
}

static WRITE32_HANDLER( vega_misc_w )
{
	/* other bits ??? */
	vega_vbuffer = data & 1;
}

static READ32_HANDLER( vega_custom_r )
{
	UINT32 res;
	eolith_speedup_read();
	res = (readinputport(0) | 0xffff0000) & ~0x40;
	if (!eolith_vblank())
		res |= 0x40;	/* vblank, active low */
	return res;
}

static READ32_HANDLER( vega_p1_p2_r ) { return readinputport(1) | 0xffff0000; }	/* bits 16-31 unused, active low */

static ADDRESS_MAP_START( vega_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x001fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM)
	AM_RANGE(0x7fff0000, 0x7fffffff) AM_WRITE(MWA32_NOP)	/* drawing past the VRAM edges: unmapped in MAME too */
	AM_RANGE(0x80000000, 0x80013fff) AM_READWRITE(vega_vram_r, vega_vram_w)
	AM_RANGE(0x80014000, 0x8001ffff) AM_WRITE(MWA32_NOP)
	AM_RANGE(0xfc000000, 0xfc0000ff) AM_READWRITE(vega_at28c16_r, vega_at28c16_w)
	AM_RANGE(0xfc200000, 0xfc2003ff) AM_READWRITE(vega_palette_r, vega_palette_w)
	AM_RANGE(0xfc400000, 0xfc40005b) AM_WRITE(MWA32_NOP)	/* crt registers ? */
	AM_RANGE(0xfc600000, 0xfc600003) AM_WRITE(vega_soundlatch_w)
	AM_RANGE(0xfc800000, 0xfc800003) AM_WRITE(MWA32_NOP)	/* written every frame, unmapped in MAME too */
	AM_RANGE(0xfca00000, 0xfca00003) AM_WRITE(vega_misc_w)
	AM_RANGE(0xfcc00000, 0xfcc00003) AM_READ(vega_custom_r)
	AM_RANGE(0xfce00000, 0xfce00003) AM_READ(vega_p1_p2_r)
	AM_RANGE(0xfd000000, 0xfeffffff) AM_READWRITE(MRA32_BANK2, MWA32_ROM)
	AM_RANGE(0xfff80000, 0xffffffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)
ADDRESS_MAP_END

/* QS1000: P1 = sound latch, P3 = program ROM bank and /IRQ clear */
static READ8_HANDLER( vega_qs_p1_r )
{
	return vega_qs_latch;
}

static READ8_HANDLER( vega_qs_p0_r )
{
	return 0;
}

static WRITE8_HANDLER( vega_qs_p3_w )
{
	/* .... .xxx - Data ROM bank (64kB), ..x. .... - /IRQ clear */
	qs1000_set_bank(data & 7);
	if (!(data & 0x20))
	{
		vega_qs_latch_pending = 0;
		qs1000_set_irq(0);
	}
}

static ADDRESS_MAP_START( vega_qs1000_portmap, ADDRESS_SPACE_IO, 8 )
	AM_RANGE(I8051_P0, I8051_P0) AM_READ(vega_qs_p0_r)
	AM_RANGE(I8051_P1, I8051_P1) AM_READ(vega_qs_p1_r)
	AM_RANGE(I8051_P2, I8051_P3) AM_READ(vega_qs_p0_r)
	AM_RANGE(I8051_P0, I8051_P2) AM_WRITE(MWA8_NOP)
	AM_RANGE(I8051_P3, I8051_P3) AM_WRITE(vega_qs_p3_w)
ADDRESS_MAP_END

static NVRAM_HANDLER( vega )
{
	if (read_or_write)
		mame_fwrite(file, vega_at28c16, sizeof(vega_at28c16));
	else
	{
		memset(vega_at28c16, 0xff, sizeof(vega_at28c16));
		if (file)
			mame_fread(file, vega_at28c16, sizeof(vega_at28c16));
	}
}

static VIDEO_START( vega )
{
	vega_vram = auto_malloc(0x14000 * 2);
	memset(vega_vram, 0, 0x14000 * 2);
	vega_vbuffer = 0;
	paletteram16 = auto_malloc(0x100 * sizeof(data16_t));
	memset(paletteram16, 0, 0x100 * sizeof(data16_t));
	state_save_register_UINT8 ("vega", 0, "vram", vega_vram, 0x14000 * 2);
	state_save_register_int   ("vega", 0, "vbuffer", &vega_vbuffer);
	state_save_register_UINT16("vega", 0, "palette", paletteram16, 0x100);
	return 0;
}

static void vega_postload(void)
{
	int i;
	for (i = 0; i < 0x100; i++)
	{
		int c = paletteram16[i];
		palette_set_color(i, pal5bit(c >> 10), pal5bit(c >> 5), pal5bit(c));
	}
}

static VIDEO_UPDATE( vega )
{
	int x, y;
	int maxy = cliprect->max_y < 239 ? cliprect->max_y : 239;

	for (y = cliprect->min_y; y <= maxy; y++)
	{
		const UINT8 *src = &vega_vram[0x14000 * (vega_vbuffer ^ 1) + y * 320];
		UINT16 *dest = (UINT16 *)bitmap->line[y];
		for (x = 0; x < 320; x++)
			dest[x] = Machine->pens[src[x]];
	}
}

static MACHINE_DRIVER_START( crazywar )
	MDRV_CPU_ADD_TAG("main", GMS30C2132, 55000000)	/* 55 MHz */
	MDRV_CPU_PROGRAM_MAP(vega_map, 0)
	MDRV_CPU_VBLANK_INT(eolith_vblank_start,1)

	MDRV_CPU_ADD_TAG("qs1000", I8052, 24000000 / I8051_CLOCK_DIVIDER)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU)
	MDRV_CPU_PROGRAM_MAP(qs1000_map, 0)
	MDRV_CPU_DATA_MAP(qs1000_data_map, 0)
	MDRV_CPU_IO_MAP(vega_qs1000_portmap, 0)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(1400)	/* 22 of 262 lines */
	MDRV_INTERLEAVE(20)

	MDRV_NVRAM_HANDLER(vega)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(512, 262)
	MDRV_VISIBLE_AREA(0, 319, 0, 239)
	MDRV_PALETTE_LENGTH(256)

	MDRV_VIDEO_START(vega)
	MDRV_VIDEO_UPDATE(vega)

	/* sound hardware */
	MDRV_SOUND_ATTRIBUTES(SOUND_SUPPORTS_STEREO)
	MDRV_SOUND_ADD(CUSTOM, qs1000_custom_interface)
MACHINE_DRIVER_END

INPUT_PORTS_START( crazywar )
	PORT_START	/* SYSTEM */
	PORT_BIT( 0x00000001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x00000002, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x00000004, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x00000008, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0x00000010, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_SERVICE_NO_TOGGLE( 0x00000020, IP_ACTIVE_LOW )
	PORT_BIT( 0x00000040, IP_ACTIVE_LOW, IPT_SPECIAL )	/* vblank */
	PORT_BIT( 0xff80, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* P1_P2 */
	PORT_BIT( 0x00000001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x00000002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x00000004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x00000008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x00000010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x00000020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x000000c0, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x00000100, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x00000200, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x00000400, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x00000800, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x00001000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x00002000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0xc000, IP_ACTIVE_LOW, IPT_UNUSED )
INPUT_PORTS_END

static DRIVER_INIT( crazywar )
{
	memory_set_bankptr(1, memory_region(REGION_USER1));
	memory_set_bankptr(2, memory_region(REGION_USER2));
	eolith_init_speedup();
	eolith_stealsee = 0;

	vega_qs_latch = 0;
	vega_qs_latch_pending = 0;
	qs1000_init(1, REGION_CPU2, REGION_SOUND1, 0x10000);
	state_save_register_UINT8("vega", 0, "at28c16", vega_at28c16, sizeof(vega_at28c16));
	state_save_register_int  ("vega", 0, "qs_latch", &vega_qs_latch);
	state_save_register_int  ("vega", 0, "qs_latch_pending", &vega_qs_latch_pending);
	state_save_register_func_postload(vega_postload);
}

ROM_START( crazywar )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "u7",         0x00000, 0x80000, CRC(697c2505) SHA1(c787007f05d2ddf1706e15e9d9ef9b2479708f12) )

	ROM_REGION32_BE( 0x2000000, REGION_USER2, ROMREGION_ERASE00 ) /* Game Data - banked ROM, swapping necessary */
	ROM_LOAD32_WORD_SWAP( "00", 0x0000000, 0x200000, CRC(fbb917ae) SHA1(1fd975cda06b3cb748503b7c8009e6184b46af3f) )
	ROM_LOAD32_WORD_SWAP( "01", 0x0000002, 0x200000, CRC(59308556) SHA1(bc8c28531fca009be5b7b3b1a4a9b3ebcc9d3c3a) )
	ROM_LOAD32_WORD_SWAP( "02", 0x0400000, 0x200000, CRC(34813167) SHA1(d04c71164b36af78425dcd637e60aee45c39a1ba) )
	ROM_LOAD32_WORD_SWAP( "03", 0x0400002, 0x200000, CRC(7fcb0a53) SHA1(f74e0512b5d4854d0c4b04bf8c917f8dccb4dc0f) )
	ROM_LOAD32_WORD_SWAP( "04", 0x0800000, 0x200000, CRC(f8eb8ce5) SHA1(a631f6979a9df2fda622483256ea569c6b4d1586) )
	ROM_LOAD32_WORD_SWAP( "05", 0x0800002, 0x200000, CRC(14d854df) SHA1(5527fb1a12193e27a3fad5ca7f4e3027f462ee50) )
	ROM_LOAD32_WORD_SWAP( "06", 0x0c00000, 0x200000, CRC(31c67f0a) SHA1(7a587bb86bc6450c66016c82efe047f2d350d586) )
	ROM_LOAD32_WORD_SWAP( "07", 0x0c00002, 0x200000, CRC(dddf93d2) SHA1(c982f18c4bd242885a6150252c9c2fa4a07ebf4b) )
	ROM_LOAD32_WORD_SWAP( "08", 0x1000000, 0x200000, CRC(dc37bcb9) SHA1(144050056905e3dce08795d1a4ac17a45f2a1fec) )
	ROM_LOAD32_WORD_SWAP( "09", 0x1000002, 0x200000, CRC(86ba59cc) SHA1(566cc6527188e24a6eae4a64131deca7e2140ada) )
	ROM_LOAD32_WORD_SWAP( "10", 0x1400000, 0x200000, CRC(524bf126) SHA1(85a27a74ba4caaf3ab1e1f0e8e8b516bb0182ae7) )
	ROM_LOAD32_WORD_SWAP( "11", 0x1400002, 0x200000, CRC(613b2764) SHA1(7a7c85c8cf1cba74e2e98a3b77d5ea44bb76a563) )
	ROM_LOAD32_WORD_SWAP( "12", 0x1800000, 0x200000, CRC(3c81d117) SHA1(76d6728f8c55e68c84d68ff2f242684bde30f4dd) )
	ROM_LOAD32_WORD_SWAP( "13", 0x1800002, 0x200000, CRC(b86545a0) SHA1(4aaa23c37d776647f3288ba541cefa79ddbd962d) )
	ROM_LOAD32_WORD_SWAP( "14", 0x1c00000, 0x200000, CRC(38ede322) SHA1(9496685a1280885a61a568047c4a8c2cd70d1b83) )
	ROM_LOAD32_WORD_SWAP( "15", 0x1c00002, 0x200000, CRC(d35e630a) SHA1(8c220f1baddd39cc978e3e5a874cc58e78b74c62) )

	ROM_REGION( 0x080000, REGION_CPU2, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "bgm.u84",      0x000000, 0x080000, CRC(13aa7778) SHA1(131f74e1b73dd7a7038864593dc7ca24af0ffc30) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP samples */
	ROM_LOAD( "effect.u85",   0x000000, 0x100000, CRC(9159fcc6) SHA1(2be9a197a51303a0da9484dced12a3f6d3b0d867) )
	ROM_LOAD( "qs1001a.u86",  0x200000, 0x080000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

/***************************************************************************
    Game drivers
***************************************************************************/

GAME( 1998, linkypip,  0,        eolith45, linkypip,  eolith,   ROT0, "Eolith", "Linky Pipe" )
GAME( 1998, ironfort,  0,        ironfort, ironfort,  eolith,   ROT0, "Eolith", "Iron Fortress" )
GAME( 1998, ironfortc, ironfort, ironfort, ironfortc, eolith,   ROT0, "Eolith (Excellent Competence Ltd. license)", "Gongtit Jiucoi Iron Fortress (Hong Kong)" )
GAME( 1998, hidnctch,  0,        eolith45, hidnctch,  eolith,   ROT0, "Eolith", "Hidden Catch (World) / Tul Lin Gu Lim Chat Ki '98 (Korea) (pcb ver 3.03)" )
GAME( 1998, hidnctcha, hidnctch, eolith45, hidnctch,  eolith,   ROT0, "Eolith", "Hidden Catch (World) / Tul Lin Gu Lim Chat Ki '98 (Korea) (pcb ver 3.02)" )
GAMEX(1998, raccoon,   0,        eolith45, raccoon,   eolith,   ROT0, "Eolith", "Raccoon World", GAME_NOT_WORKING )	/* animation and timers too fast? (as in MAME) */
GAME( 1998, puzzlekg,  0,        eolith45, puzzlekg,  eolith,   ROT0, "Eolith", "Puzzle King (Dance & Puzzle)" )
GAMEX(1999, candy,     0,        eolith50, candy,     eolith,   ROT0, "Eolith", "Candy Candy", GAME_IMPERFECT_GRAPHICS )
GAME( 1999, hidctch2,  0,        eolith50, hidctch2,  hidctch2, ROT0, "Eolith", "Hidden Catch 2 (pcb ver 3.03) (Kor/Eng) (AT89c52 protected)" )
GAME( 1999, hidctch2a, hidctch2, eolith50, hidctch2,  eolith,   ROT0, "Eolith", "Hidden Catch 2 (pcb ver 1.00) (Kor/Eng/Jpn/Chi)" )
GAME( 1999, hidnc2k,   0,        eolith50, hidctch2,  hidnc2k,  ROT0, "Eolith", "Hidden Catch 2000 (AT89c52 protected)" )
GAME( 1999, landbrk,   0,        eolith45, landbrk,   landbrk,  ROT0, "Eolith", "Land Breaker (World) / Miss Tang Ja Ru Gi (Korea) (pcb ver 3.02)" )
GAME( 1999, landbrka,  landbrk,  eolith45, landbrk,   landbrka, ROT0, "Eolith", "Land Breaker (World) / Miss Tang Ja Ru Gi (Korea) (pcb ver 3.03) (AT89c52 protected)" )
GAME( 1999, landbrkb,  landbrk,  eolith45, landbrk,   landbrkb, ROT0, "Eolith", "Land Breaker (World) / Miss Tang Ja Ru Gi (Korea) (pcb ver 1.0) (AT89c52 protected)" )
GAME( 1999, nhidctch,  0,        eolith45, hidctch2,  eolith,   ROT0, "Eolith", "New Hidden Catch (World) / New Tul Lin Gu Lim Chat Ki '98 (Korea) (pcb ver 3.02)" )
GAME( 1999, penfan,    0,        eolith45, penfan,    eolith,   ROT0, "Eolith", "Penfan Girls - Step1. Mild Mind (set 1)" )
GAME( 1999, penfana,   penfan,   eolith45, penfan,    eolith,   ROT0, "Eolith", "Penfan Girls - Step1. Mild Mind (set 2)" )
GAME( 2000, stealsee,  0,        eolith45, eolith,    eolith,   ROT0, "Moov Generation / Eolith", "Steal See" )
GAME( 2000, hidctch3,  0,        eolith50, hidctch3,  hidctch3, ROT0, "Eolith", "Hidden Catch 3 (ver 1.00 / pcb ver 3.05)" )
GAME( 2001, fort2b,    0,        eolith50, eolith,    eolith,   ROT0, "Eolith", "Fortress 2 Blue Arcade (World) (ver 1.01 / pcb ver 3.05)" )
GAME( 2001, fort2ba,   fort2b,   eolith50, eolith,    eolith,   ROT0, "Eolith", "Fortress 2 Blue Arcade (Korea) (ver 1.00 / pcb ver 3.05)" )

/* Eolith 16-bit board (MAME: eolith16.cpp) */
GAME( 1999, klondkp,   0,        klondkp,  klondkp,   klondkp,  ROT0, "Eolith", "KlonDike+" )

/* Eolith Vega (MAME: vegaeo.cpp) */
GAME( 2002, crazywar,  0,        crazywar, crazywar,  crazywar, ROT0, "Eolith", "Crazy War" )
