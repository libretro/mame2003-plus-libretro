/***************************************************************************

	Sega Y-board hardware

	Backported to mame2003-plus from MAME (segaybd.c, 0.121 logic with the
	ROM sets of current MAME).

	Three 68000s (main, sub X, sub Y) with shared RAM, a Z80 sound CPU with
	a YM2151 and a SegaPCM. Video is two sprite planes: a System 16B style
	front plane and a back plane drawn into a 512x512 frame buffer that is
	rotated as a whole.

***************************************************************************/

#include "driver.h"
#include "cpu/m68000/m68000.h"
#include "vidhrdw/segaic16.h"
#include "machine/segaic16.h"
#include "sound/segapcm.h"
#include "state.h"


#define MASTER_CLOCK		50000000
#define SOUND_CLOCK			32215900

/* the 64-bit, big endian sprite region of the Y-board */
#define ROM_REGION64_BE(length,type,flags)	ROM_REGION(length, type, (flags) | ROMREGION_64BIT | ROMREGION_BE)



/*************************************
 *
 *	Statics
 *
 *************************************/

static UINT8 misc_io_data[0x10];
static UINT8 analog_data[4];

static UINT8 vblank_irq_state;
static UINT8 timer_irq_state;

static data16_t *shared_ram;
static data16_t *backupram;
static data16_t *main_ram;
static data16_t *subx_ram;
static data16_t *suby_ram;

static struct mame_bitmap *yboard_bitmap;



/*************************************
 *
 *	Video
 *
 *************************************/

static VIDEO_START( yboard )
{
	/* compute palette info */
	segaic16_palette_init(0x2000);

	/* allocate a bitmap for the yboard layer */
	yboard_bitmap = auto_bitmap_alloc_depth(512, 512, 16);
	if (!yboard_bitmap)
		return 1;

	/* initialize the sprites */
	if (segaic16_sprites_init(0, SEGAIC16_SPRITES_YBOARD_16B, 0x800, 0))
		return 1;
	if (segaic16_sprites_init(1, SEGAIC16_SPRITES_YBOARD, 0x1000, 0))
		return 1;

	/* initialize the rotation layer */
	segaic16_rotate_init(0, SEGAIC16_ROTATE_YBOARD, 0x000);
	return 0;
}


static VIDEO_UPDATE( yboard )
{
	struct rectangle yboard_clip;

	/* if no drawing is happening, fill with black and get out */
	if (!segaic16_display_enable)
	{
		fillbitmap(bitmap, get_black_pen(), cliprect);
		return;
	}


	/* draw the yboard sprites */
	yboard_clip.min_x = yboard_clip.min_y = 0;
	yboard_clip.max_x = yboard_clip.max_y = 511;
	segaic16_sprites_draw(1, yboard_bitmap, &yboard_clip);

	/* apply rotation */
	segaic16_rotate_draw(0, bitmap, cliprect, yboard_bitmap);

	/* draw the 16B sprites */
	segaic16_sprites_draw(0, bitmap, cliprect);
}



/*************************************
 *
 *	Interrupts
 *
 *************************************/

static void update_main_irqs(void)
{
	int irq = 0;

	/* the IRQs are effectively ORed together */
	if (vblank_irq_state)
		irq |= 4;
	if (timer_irq_state)
		irq |= 2;

	/* assert the lines that are live, or clear everything if nothing is live */
	if (irq != 0)
	{
		cpu_set_irq_line(0, irq, ASSERT_LINE);
		cpu_set_irq_line(1, irq, ASSERT_LINE);
		cpu_set_irq_line(2, irq, ASSERT_LINE);
		cpu_boost_interleave(0, TIME_IN_USEC(50));
	}
	else
	{
		cpu_set_irq_line(0, 7, CLEAR_LINE);
		cpu_set_irq_line(1, 7, CLEAR_LINE);
		cpu_set_irq_line(2, 7, CLEAR_LINE);
	}
}


/*
	IRQ2 timing: very sensitive, see the notes in MAME's segaybd.c. Scanline
	170 is the earliest that works reliably in all the games.
*/
#define IRQ2_SCANLINE	170

static void scanline_callback(int scanline)
{
	/* on scanline IRQ2_SCANLINE generate an IRQ2 */
	if (scanline == IRQ2_SCANLINE)
	{
		timer_irq_state = 1;
		scanline = IRQ2_SCANLINE + 1;
	}

	/* on the next scanline clear the IRQ2 */
	else if (scanline == IRQ2_SCANLINE + 1)
	{
		timer_irq_state = 0;
		scanline = 223;
	}

	/* on scanline 223 generate VBLANK for all CPUs */
	else if (scanline == 223)
	{
		vblank_irq_state = 1;
		scanline = 224;
	}

	/* on scanline 224 we turn it off */
	else if (scanline == 224)
	{
		vblank_irq_state = 0;
		scanline = IRQ2_SCANLINE;
	}

	/* update IRQs on the main CPUs */
	update_main_irqs();

	/* come back at the next appropriate scanline */
	timer_set(cpu_getscanlinetime(scanline), scanline, scanline_callback);
}


static MACHINE_INIT( yboard )
{
	vblank_irq_state = 0;
	timer_irq_state = 0;
	memset(misc_io_data, 0, sizeof(misc_io_data));
	memset(analog_data, 0, sizeof(analog_data));
	timer_set(cpu_getscanlinetime(223), 223, scanline_callback);
}



/*************************************
 *
 *	Sound communication
 *
 *************************************/

static void sound_cpu_irq(int state)
{
	cpu_set_irq_line(3, 0, state);
}


static void delayed_sound_data_w(int param)
{
	soundlatch_w(0, param);
	/* the NMI is edge triggered in this core's Z80: pulse it, as the X-board driver
	   does (asserting it and clearing it on the latch read leaves it stuck high when
	   the first command arrives while the sound CPU is still held in reset) */
	cpu_set_irq_line(3, IRQ_LINE_NMI, PULSE_LINE);
}


static WRITE16_HANDLER( sound_data_w )
{
	if (ACCESSING_LSB)
		timer_set(TIME_NOW, data & 0xff, delayed_sound_data_w);
}


static READ_HANDLER( sound_data_r )
{
	return soundlatch_r(offset);
}



/*************************************
 *
 *	I/O chip
 *
 *************************************/

static READ16_HANDLER( io_chip_r )
{
	offset &= 0x1f/2;

	switch (offset)
	{
		/* I/O ports */
		case 0x00/2:
		case 0x02/2:
		case 0x04/2:
		case 0x06/2:
		case 0x08/2:
		case 0x0a/2:
		case 0x0c/2:
		case 0x0e/2:
			/* if the port is configured as an output, return the last thing written */
			if (misc_io_data[0x1e/2] & (1 << offset))
				return misc_io_data[offset];

			/* otherwise, return an input port */
			return readinputport(offset);

		/* 'SEGA' protection */
		case 0x10/2:	return 'S';
		case 0x12/2:	return 'E';
		case 0x14/2:	return 'G';
		case 0x16/2:	return 'A';

		/* CNT register & mirror */
		case 0x18/2:
		case 0x1c/2:
			return misc_io_data[0x1c/2];

		/* port direction register & mirror */
		case 0x1a/2:
		case 0x1e/2:
			return misc_io_data[0x1e/2];
	}
	return 0xffff;
}


static WRITE16_HANDLER( io_chip_w )
{
	UINT8 old;

	offset &= 0x1f/2;
	old = misc_io_data[offset];
	misc_io_data[offset] = data;

	switch (offset)
	{
		/* miscellaneous output */
		case 0x08/2:
			/*
				D7 = /KILL
				D6 = CONT
				D5 = /WDCL
				D4 = /SRES
				D3 = XRES
				D2 = YRES
				D1-D0 = ADC0-1
			*/
			segaic16_set_display_enable(data & 0x80);
			if (((old ^ data) & 0x20) && !(data & 0x20))
				watchdog_reset_w(0, 0);
			cpu_set_reset_line(3, (data & 0x10) ? CLEAR_LINE : ASSERT_LINE);
			cpu_set_reset_line(1, (data & 0x08) ? ASSERT_LINE : CLEAR_LINE);
			cpu_set_reset_line(2, (data & 0x04) ? ASSERT_LINE : CLEAR_LINE);
			break;

		/* mute: D7 = /MUTE, D6-D0 = FLT31-25 (not emulated) */
		case 0x0e/2:
			break;
	}
}



/*************************************
 *
 *	Analog ports
 *
 *	The ADC is read one bit at a time. Input ports 8-14 are ADC0-ADC6; ADC3
 *	is a multiplexer selected by the low bits of the misc output.
 *
 *************************************/

#define ADC_PORT_BASE	8

static READ16_HANDLER( analog_r )
{
	int result = 0xff;
	if (ACCESSING_LSB)
	{
		result = analog_data[offset & 3] & 0x80;
		analog_data[offset & 3] <<= 1;
	}
	return result;
}


static WRITE16_HANDLER( analog_w )
{
	int selected = ((offset & 3) == 3) ? (3 + (misc_io_data[0x08/2] & 3)) : (offset & 3);
	if (selected > 6)
		selected = 6;
	analog_data[offset & 3] = readinputport(ADC_PORT_BASE + selected);
}



/*************************************
 *
 *	Capacitor-backed RAM
 *
 *************************************/

static NVRAM_HANDLER( yboard )
{
	if (read_or_write)
		mame_fwrite(file, backupram, 0x4000);
	else if (file)
		mame_fread(file, backupram, 0x4000);
}



/*************************************
 *
 *	RAM and mirrored chip handlers
 *
 *	The 68000s decode 21 address bits, so everything repeats every 2MB.
 *
 *************************************/

static READ16_HANDLER( shared_ram_r )		{ return shared_ram[offset & 0x7fff]; }
static WRITE16_HANDLER( shared_ram_w )		{ COMBINE_DATA(&shared_ram[offset & 0x7fff]); }

static READ16_HANDLER( main_ram_r )			{ return main_ram[offset & 0x7fff]; }
static WRITE16_HANDLER( main_ram_w )		{ COMBINE_DATA(&main_ram[offset & 0x7fff]); }

static READ16_HANDLER( subx_ram_r )			{ return subx_ram[offset & 0x1fff]; }
static WRITE16_HANDLER( subx_ram_w )		{ COMBINE_DATA(&subx_ram[offset & 0x1fff]); }

static READ16_HANDLER( backupram_r )		{ return backupram[offset & 0x1fff]; }
static WRITE16_HANDLER( backupram_w )		{ COMBINE_DATA(&backupram[offset & 0x1fff]); }

static READ16_HANDLER( suby_ram_r )			{ return suby_ram[offset & 0x7fff]; }
static WRITE16_HANDLER( suby_ram_w )		{ COMBINE_DATA(&suby_ram[offset & 0x7fff]); }

static READ16_HANDLER( spriteram1_r )		{ return segaic16_spriteram_1[offset & 0x7fff]; }
static WRITE16_HANDLER( spriteram1_w )		{ COMBINE_DATA(&segaic16_spriteram_1[offset & 0x7fff]); }

static READ16_HANDLER( rotateram_r )		{ return segaic16_rotateram_0[offset & 0x3ff]; }
static WRITE16_HANDLER( rotateram_w )		{ COMBINE_DATA(&segaic16_rotateram_0[offset & 0x3ff]); }

static READ16_HANDLER( spriteram0_r )		{ return segaic16_spriteram_0[offset & 0x7ff]; }
static WRITE16_HANDLER( spriteram0_w )		{ COMBINE_DATA(&segaic16_spriteram_0[offset & 0x7ff]); }

static READ16_HANDLER( yboard_paletteram_r )		{ return paletteram16[offset & 0x1fff]; }
static WRITE16_HANDLER( yboard_paletteram_w )		{ segaic16_paletteram_w(offset & 0x1fff, data, mem_mask); }

static READ16_HANDLER( multiply_0_r )		{ return segaic16_multiply_0_r(offset & 3, mem_mask); }
static WRITE16_HANDLER( multiply_0_w )		{ segaic16_multiply_0_w(offset & 3, data, mem_mask); }
static READ16_HANDLER( multiply_1_r )		{ return segaic16_multiply_1_r(offset & 3, mem_mask); }
static WRITE16_HANDLER( multiply_1_w )		{ segaic16_multiply_1_w(offset & 3, data, mem_mask); }
static READ16_HANDLER( multiply_2_r )		{ return segaic16_multiply_2_r(offset & 3, mem_mask); }
static WRITE16_HANDLER( multiply_2_w )		{ segaic16_multiply_2_w(offset & 3, data, mem_mask); }

static READ16_HANDLER( divide_0_r )			{ return segaic16_divide_0_r(offset & 0xf, mem_mask); }
static WRITE16_HANDLER( divide_0_w )		{ segaic16_divide_0_w(offset & 0xf, data, mem_mask); }
static READ16_HANDLER( divide_1_r )			{ return segaic16_divide_1_r(offset & 0xf, mem_mask); }
static WRITE16_HANDLER( divide_1_w )		{ segaic16_divide_1_w(offset & 0xf, data, mem_mask); }
static READ16_HANDLER( divide_2_r )			{ return segaic16_divide_2_r(offset & 0xf, mem_mask); }
static WRITE16_HANDLER( divide_2_w )		{ segaic16_divide_2_w(offset & 0xf, data, mem_mask); }

static READ16_HANDLER( main_rom_mirror_r )	{ return ((data16_t *)memory_region(REGION_CPU1))[offset & 0x3ffff]; }
static READ16_HANDLER( subx_rom_mirror_r )	{ return ((data16_t *)memory_region(REGION_CPU2))[offset & 0x1ffff]; }
static READ16_HANDLER( suby_rom_mirror_r )	{ return ((data16_t *)memory_region(REGION_CPU3))[offset & 0x1ffff]; }

static READ16_HANDLER( rotate_control_r )	{ return segaic16_rotate_control_0_r(0, mem_mask); }

/* the CPUs decode 21 address bits; each map is written for the 2MB window at
   0x000000 and repeated at 0xe00000, the only mirror the games use (0xfxxxxx).
   Mapping all eight mirrors would overflow the core's external memory table */
#define MIRRORS(MAP)	MAP(0x000000) MAP(0xe00000)



/*************************************
 *
 *	Main CPU memory map
 *
 *************************************/

#define MAIN_READ(b) \
	{ (b)+0x000000, (b)+0x07ffff, (b) ? main_rom_mirror_r : MRA16_ROM }, \
	{ (b)+0x080000, (b)+0x081fff, multiply_0_r }, \
	{ (b)+0x084000, (b)+0x085fff, divide_0_r }, \
	{ (b)+0x0c0000, (b)+0x0cffff, shared_ram_r }, \
	{ (b)+0x100000, (b)+0x10001f, io_chip_r }, \
	{ (b)+0x100040, (b)+0x100047, analog_r }, \
	{ (b)+0x1f0000, (b)+0x1fffff, main_ram_r },

#define MAIN_WRITE(b) \
	{ (b)+0x000000, (b)+0x07ffff, MWA16_NOP }, \
	{ (b)+0x080000, (b)+0x081fff, multiply_0_w }, \
	{ (b)+0x082000, (b)+0x083fff, sound_data_w }, \
	{ (b)+0x084000, (b)+0x085fff, divide_0_w }, \
	{ (b)+0x0c0000, (b)+0x0cffff, shared_ram_w }, \
	{ (b)+0x100000, (b)+0x10001f, io_chip_w }, \
	{ (b)+0x100040, (b)+0x100047, analog_w }, \
	{ (b)+0x1f0000, (b)+0x1fffff, main_ram_w },

static MEMORY_READ16_START( main_readmem )
	MIRRORS(MAIN_READ)
MEMORY_END

static MEMORY_WRITE16_START( main_writemem )
	MIRRORS(MAIN_WRITE)
MEMORY_END



/*************************************
 *
 *	Sub CPU memory maps
 *
 *************************************/

#define SUBX_READ(b) \
	{ (b)+0x000000, (b)+0x03ffff, (b) ? subx_rom_mirror_r : MRA16_ROM }, \
	{ (b)+0x080000, (b)+0x081fff, multiply_1_r }, \
	{ (b)+0x084000, (b)+0x085fff, divide_1_r }, \
	{ (b)+0x0c0000, (b)+0x0cffff, shared_ram_r }, \
	{ (b)+0x180000, (b)+0x18ffff, spriteram1_r }, \
	{ (b)+0x1f8000, (b)+0x1fbfff, subx_ram_r }, \
	{ (b)+0x1fc000, (b)+0x1fffff, backupram_r },

#define SUBX_WRITE(b) \
	{ (b)+0x000000, (b)+0x03ffff, MWA16_NOP }, \
	{ (b)+0x080000, (b)+0x081fff, multiply_1_w }, \
	{ (b)+0x084000, (b)+0x085fff, divide_1_w }, \
	{ (b)+0x0c0000, (b)+0x0cffff, shared_ram_w }, \
	{ (b)+0x180000, (b)+0x18ffff, spriteram1_w }, \
	{ (b)+0x1f8000, (b)+0x1fbfff, subx_ram_w }, \
	{ (b)+0x1fc000, (b)+0x1fffff, backupram_w },

static MEMORY_READ16_START( subx_readmem )
	MIRRORS(SUBX_READ)
MEMORY_END

static MEMORY_WRITE16_START( subx_writemem )
	MIRRORS(SUBX_WRITE)
MEMORY_END


#define SUBY_READ(b) \
	{ (b)+0x000000, (b)+0x03ffff, (b) ? suby_rom_mirror_r : MRA16_ROM }, \
	{ (b)+0x080000, (b)+0x081fff, multiply_2_r }, \
	{ (b)+0x084000, (b)+0x085fff, divide_2_r }, \
	{ (b)+0x0c0000, (b)+0x0cffff, shared_ram_r }, \
	{ (b)+0x180000, (b)+0x187fff, rotateram_r }, \
	{ (b)+0x188000, (b)+0x18ffff, spriteram0_r }, \
	{ (b)+0x190000, (b)+0x197fff, yboard_paletteram_r }, \
	{ (b)+0x198000, (b)+0x19ffff, rotate_control_r }, \
	{ (b)+0x1f0000, (b)+0x1fffff, suby_ram_r },

#define SUBY_WRITE(b) \
	{ (b)+0x000000, (b)+0x03ffff, MWA16_NOP }, \
	{ (b)+0x080000, (b)+0x081fff, multiply_2_w }, \
	{ (b)+0x084000, (b)+0x085fff, divide_2_w }, \
	{ (b)+0x0c0000, (b)+0x0cffff, shared_ram_w }, \
	{ (b)+0x180000, (b)+0x187fff, rotateram_w }, \
	{ (b)+0x188000, (b)+0x18ffff, spriteram0_w }, \
	{ (b)+0x190000, (b)+0x197fff, yboard_paletteram_w }, \
	{ (b)+0x1f0000, (b)+0x1fffff, suby_ram_w },

static MEMORY_READ16_START( suby_readmem )
	MIRRORS(SUBY_READ)
MEMORY_END

static MEMORY_WRITE16_START( suby_writemem )
	MIRRORS(SUBY_WRITE)
MEMORY_END



/*************************************
 *
 *	Sound CPU memory map
 *
 *************************************/

static MEMORY_READ_START( sound_readmem )
	{ 0x0000, 0xefff, MRA_ROM },
	{ 0xf000, 0xf0ff, SegaPCM_r },
	{ 0xf100, 0xf1ff, SegaPCM_r },
	{ 0xf200, 0xf2ff, SegaPCM_r },
	{ 0xf300, 0xf3ff, SegaPCM_r },
	{ 0xf400, 0xf4ff, SegaPCM_r },
	{ 0xf500, 0xf5ff, SegaPCM_r },
	{ 0xf600, 0xf6ff, SegaPCM_r },
	{ 0xf700, 0xf7ff, SegaPCM_r },
	{ 0xf800, 0xffff, MRA_RAM },
MEMORY_END

static MEMORY_WRITE_START( sound_writemem )
	{ 0x0000, 0xefff, MWA_ROM },
	{ 0xf000, 0xf0ff, SegaPCM_w },
	{ 0xf100, 0xf1ff, SegaPCM_w },
	{ 0xf200, 0xf2ff, SegaPCM_w },
	{ 0xf300, 0xf3ff, SegaPCM_w },
	{ 0xf400, 0xf4ff, SegaPCM_w },
	{ 0xf500, 0xf5ff, SegaPCM_w },
	{ 0xf600, 0xf6ff, SegaPCM_w },
	{ 0xf700, 0xf7ff, SegaPCM_w },
	{ 0xf800, 0xffff, MWA_RAM },
MEMORY_END


/* the YM2151 is at 0x00/0x01, mirrored up to 0x3f; the sound latch at 0x40-0x7f */
static READ_HANDLER( sound_ym2151_r )
{
	return (offset & 1) ? YM2151_status_port_0_r(0) : 0xff;
}

static WRITE_HANDLER( sound_ym2151_w )
{
	if (offset & 1)
		YM2151_data_port_0_w(0, data);
	else
		YM2151_register_port_0_w(0, data);
}

static PORT_READ_START( sound_readport )
	{ 0x00, 0x3f, sound_ym2151_r },
	{ 0x40, 0x7f, sound_data_r },
PORT_END

static PORT_WRITE_START( sound_writeport )
	{ 0x00, 0x3f, sound_ym2151_w },
PORT_END



/*************************************
 *
 *	Input ports
 *
 *	0-7: I/O chip ports A-H, 8-14: ADC0-ADC6
 *
 *************************************/

#define YBOARD_COINAGE \
	PORT_START	/* port G: coinage (SWA) */ \
	PORT_DIPNAME( 0x0f, 0x0f, DEF_STR( Coin_A ) ) \
	PORT_DIPSETTING(    0x07, DEF_STR( 4C_1C ) ) \
	PORT_DIPSETTING(    0x08, DEF_STR( 3C_1C ) ) \
	PORT_DIPSETTING(    0x09, DEF_STR( 2C_1C ) ) \
	PORT_DIPSETTING(    0x05, "2 Coins/1 Credit 5/3 6/4" ) \
	PORT_DIPSETTING(    0x04, "2 Coins/1 Credit 4/3" ) \
	PORT_DIPSETTING(    0x0f, DEF_STR( 1C_1C ) ) \
	PORT_DIPSETTING(    0x01, "1 Coin/1 Credit 2/3" ) \
	PORT_DIPSETTING(    0x02, "1 Coin/1 Credit 4/5" ) \
	PORT_DIPSETTING(    0x03, "1 Coin/1 Credit 5/6" ) \
	PORT_DIPSETTING(    0x06, DEF_STR( 2C_3C ) ) \
	PORT_DIPSETTING(    0x0e, DEF_STR( 1C_2C ) ) \
	PORT_DIPSETTING(    0x0d, DEF_STR( 1C_3C ) ) \
	PORT_DIPSETTING(    0x0c, DEF_STR( 1C_4C ) ) \
	PORT_DIPSETTING(    0x0b, DEF_STR( 1C_5C ) ) \
	PORT_DIPSETTING(    0x0a, DEF_STR( 1C_6C ) ) \
	PORT_DIPSETTING(    0x00, "Free Play (if Coin B too) or 1/1" ) \
	PORT_DIPNAME( 0xf0, 0xf0, DEF_STR( Coin_B ) ) \
	PORT_DIPSETTING(    0x70, DEF_STR( 4C_1C ) ) \
	PORT_DIPSETTING(    0x80, DEF_STR( 3C_1C ) ) \
	PORT_DIPSETTING(    0x90, DEF_STR( 2C_1C ) ) \
	PORT_DIPSETTING(    0x50, "2 Coins/1 Credit 5/3 6/4" ) \
	PORT_DIPSETTING(    0x40, "2 Coins/1 Credit 4/3" ) \
	PORT_DIPSETTING(    0xf0, DEF_STR( 1C_1C ) ) \
	PORT_DIPSETTING(    0x10, "1 Coin/1 Credit 2/3" ) \
	PORT_DIPSETTING(    0x20, "1 Coin/1 Credit 4/5" ) \
	PORT_DIPSETTING(    0x30, "1 Coin/1 Credit 5/6" ) \
	PORT_DIPSETTING(    0x60, DEF_STR( 2C_3C ) ) \
	PORT_DIPSETTING(    0xe0, DEF_STR( 1C_2C ) ) \
	PORT_DIPSETTING(    0xd0, DEF_STR( 1C_3C ) ) \
	PORT_DIPSETTING(    0xc0, DEF_STR( 1C_4C ) ) \
	PORT_DIPSETTING(    0xb0, DEF_STR( 1C_5C ) ) \
	PORT_DIPSETTING(    0xa0, DEF_STR( 1C_6C ) ) \
	PORT_DIPSETTING(    0x00, "Free Play (if Coin A too) or 1/1" )

/* ports A (unused), B (general) */
#define YBOARD_GENERAL(b0, b4, b5) \
	PORT_START	/* port A */ \
	PORT_BIT( 0xff, IP_ACTIVE_LOW, IPT_UNKNOWN ) \
	PORT_START	/* port B: general */ \
	PORT_BIT( 0x01, IP_ACTIVE_LOW, b0 ) \
	PORT_SERVICE_NO_TOGGLE( 0x02, IP_ACTIVE_LOW ) \
	PORT_BIT( 0x04, IP_ACTIVE_LOW, IPT_SERVICE1 ) \
	PORT_BIT( 0x08, IP_ACTIVE_LOW, IPT_START1 ) \
	PORT_BIT( 0x10, IP_ACTIVE_LOW, b4 ) \
	PORT_BIT( 0x20, IP_ACTIVE_LOW, b5 ) \
	PORT_BIT( 0x40, IP_ACTIVE_LOW, IPT_COIN1 ) \
	PORT_BIT( 0x80, IP_ACTIVE_LOW, IPT_COIN2 )

/* ports C, D, E (unused) */
#define YBOARD_PORTS_CDE \
	PORT_START \
	PORT_BIT( 0xff, IP_ACTIVE_LOW, IPT_UNUSED ) \
	PORT_START \
	PORT_BIT( 0xff, IP_ACTIVE_LOW, IPT_UNUSED ) \
	PORT_START \
	PORT_BIT( 0xff, IP_ACTIVE_LOW, IPT_UNUSED )

/* port H (unused) */
#define YBOARD_PORT_H \
	PORT_START \
	PORT_BIT( 0xff, IP_ACTIVE_LOW, IPT_UNUSED )

/* an ADC channel the game does not use (reads 0xff) */
#define ADC_UNUSED \
	PORT_START \
	PORT_BIT( 0xff, IP_ACTIVE_LOW, IPT_UNUSED )


INPUT_PORTS_START( gforce2 )
	YBOARD_GENERAL(IPT_UNKNOWN, IPT_BUTTON1, IPT_BUTTON2)	/* shoot, missile */
	YBOARD_PORTS_CDE

	PORT_START	/* port F: DSW (SWB) */
	PORT_DIPNAME( 0x01, 0x00, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(    0x01, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x06, 0x06, "Energy Timer" )
	PORT_DIPSETTING(    0x04, "Easy" )
	PORT_DIPSETTING(    0x06, "Normal" )
	PORT_DIPSETTING(    0x02, "Hard" )
	PORT_DIPSETTING(    0x00, "Hardest" )
	PORT_DIPNAME( 0x08, 0x08, "Shield Strength" )
	PORT_DIPSETTING(    0x08, "Weak" )
	PORT_DIPSETTING(    0x00, "Strong" )
	PORT_DIPNAME( 0x30, 0x30, DEF_STR( Difficulty ) )
	PORT_DIPSETTING(    0x20, "Easy" )
	PORT_DIPSETTING(    0x30, "Normal" )
	PORT_DIPSETTING(    0x10, "Hard" )
	PORT_DIPSETTING(    0x00, "Hardest" )
	PORT_DIPNAME( 0xc0, 0x40, DEF_STR( Cabinet ) )
	PORT_DIPSETTING(    0xc0, "Super Deluxe" )
	PORT_DIPSETTING(    0x80, "Deluxe" )
	PORT_DIPSETTING(    0x40, DEF_STR( Upright ) )
	PORT_DIPSETTING(    0x00, "City" )

	YBOARD_COINAGE
	YBOARD_PORT_H

	PORT_START	/* ADC0: stick X */
	PORT_ANALOG( 0xff, 0x80, IPT_AD_STICK_X, 100, 4, 0x01, 0xff )
	PORT_START	/* ADC1: stick Y */
	PORT_ANALOG( 0xff, 0x80, IPT_AD_STICK_Y | IPF_REVERSE, 100, 4, 0x01, 0xff )
	PORT_START	/* ADC2: throttle */
	PORT_ANALOG( 0xff, 0x80, IPT_AD_STICK_Z, 100, 79, 0x01, 0xff )
	ADC_UNUSED
	ADC_UNUSED
	ADC_UNUSED
	ADC_UNUSED
INPUT_PORTS_END


#define GLOC_ANALOG \
	ADC_UNUSED \
	ADC_UNUSED \
	ADC_UNUSED \
	PORT_START	/* ADC3: stick Y */ \
	PORT_ANALOG( 0xff, 0x80, IPT_AD_STICK_Y | IPF_REVERSE, 100, 4, 0x40, 0xc0 ) \
	PORT_START	/* ADC4: throttle */ \
	PORT_ANALOG( 0xff, 0x80, IPT_AD_STICK_Z, 100, 79, 0x00, 0xff ) \
	PORT_START	/* ADC5: stick X */ \
	PORT_ANALOG( 0xff, 0x80, IPT_AD_STICK_X, 100, 4, 0x20, 0xe0 ) \
	ADC_UNUSED

INPUT_PORTS_START( gloc )
	YBOARD_GENERAL(IPT_BUTTON3, IPT_BUTTON1, IPT_BUTTON2)	/* after burner, vulcan, missile */
	YBOARD_PORTS_CDE

	PORT_START	/* port F: DSW (SWB) */
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Difficulty ) )
	PORT_DIPSETTING(    0x02, "Easy" )
	PORT_DIPSETTING(    0x03, "Normal" )
	PORT_DIPSETTING(    0x01, "Hard" )
	PORT_DIPSETTING(    0x00, "Hardest" )
	PORT_DIPNAME( 0x04, 0x00, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(    0x04, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x18, 0x08, DEF_STR( Cabinet ) )
	PORT_DIPSETTING(    0x18, "Moving" )
	PORT_DIPSETTING(    0x10, "Cockpit" )
	PORT_DIPSETTING(    0x08, DEF_STR( Upright ) )
	PORT_DIPNAME( 0x20, 0x20, DEF_STR( Allow_Continue ) )
	PORT_DIPSETTING(    0x00, DEF_STR( No ) )
	PORT_DIPSETTING(    0x20, DEF_STR( Yes ) )
	PORT_DIPNAME( 0xc0, 0x40, "Credits" )
	PORT_DIPSETTING(    0x40, "1 to Start, 1 to Continue" )
	PORT_DIPSETTING(    0xc0, "2 to Start, 1 to Continue" )
	PORT_DIPSETTING(    0x80, "3 to Start, 2 to Continue" )
	PORT_DIPSETTING(    0x00, "4 to Start, 3 to Continue" )

	YBOARD_COINAGE
	YBOARD_PORT_H
	GLOC_ANALOG
INPUT_PORTS_END


INPUT_PORTS_START( glocr360 )
	YBOARD_GENERAL(IPT_BUTTON3, IPT_BUTTON1, IPT_BUTTON2)	/* after burner, vulcan, missile */
	YBOARD_PORTS_CDE

	PORT_START	/* port F: DSW (SWB) */
	PORT_DIPNAME( 0x03, 0x03, "Game Type" )
	PORT_DIPSETTING(    0x02, "Fighting Only" )
	PORT_DIPSETTING(    0x03, "Fight/Experience" )
	PORT_DIPSETTING(    0x01, "Experience Only" )
	PORT_DIPNAME( 0x04, 0x00, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(    0x04, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x08, 0x00, "Ever Off" )
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x08, DEF_STR( On ) )
	PORT_DIPNAME( 0xf0, 0xf0, "Initial Credit" )
	PORT_DIPSETTING(    0xf0, "1" )
	PORT_DIPSETTING(    0xe0, "2" )
	PORT_DIPSETTING(    0xd0, "3" )
	PORT_DIPSETTING(    0xc0, "4" )
	PORT_DIPSETTING(    0xb0, "5" )
	PORT_DIPSETTING(    0xa0, "6" )
	PORT_DIPSETTING(    0x90, "8" )
	PORT_DIPSETTING(    0x80, "10" )
	PORT_DIPSETTING(    0x70, "12" )

	PORT_START	/* port G: coinage (SWA) */
	PORT_DIPNAME( 0x0f, 0x0f, DEF_STR( Coin_A ) )
	PORT_DIPSETTING(    0x0f, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0x0e, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0x0d, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0x0c, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0x0b, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0x0a, DEF_STR( 1C_6C ) )
	PORT_DIPSETTING(    0x09, DEF_STR( 1C_7C ) )
	PORT_DIPSETTING(    0x08, DEF_STR( 1C_8C ) )
	PORT_DIPSETTING(    0x00, "Free Play (if Coin B too) or 1/1" )
	PORT_DIPNAME( 0xf0, 0xf0, DEF_STR( Coin_B ) )
	PORT_DIPSETTING(    0xf0, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(    0xe0, DEF_STR( 1C_2C ) )
	PORT_DIPSETTING(    0xd0, DEF_STR( 1C_3C ) )
	PORT_DIPSETTING(    0xc0, DEF_STR( 1C_4C ) )
	PORT_DIPSETTING(    0xb0, DEF_STR( 1C_5C ) )
	PORT_DIPSETTING(    0xa0, DEF_STR( 1C_6C ) )
	PORT_DIPSETTING(    0x90, DEF_STR( 1C_7C ) )
	PORT_DIPSETTING(    0x80, DEF_STR( 1C_8C ) )
	PORT_DIPSETTING(    0x00, "Free Play (if Coin A too) or 1/1" )

	YBOARD_PORT_H

	PORT_START	/* ADC0: moving pitch */
	PORT_ANALOG( 0xff, 0x7f, IPT_AD_STICK_X | IPF_PLAYER2, 100, 4, 0x00, 0xff )
	ADC_UNUSED
	PORT_START	/* ADC2: moving roll */
	PORT_ANALOG( 0xff, 0x7f, IPT_AD_STICK_X | IPF_PLAYER3, 100, 4, 0x00, 0xff )
	PORT_START	/* ADC3: stick Y */
	PORT_ANALOG( 0xff, 0x7f, IPT_AD_STICK_Y | IPF_REVERSE, 100, 4, 0x00, 0xff )
	ADC_UNUSED
	PORT_START	/* ADC5: stick X */
	PORT_ANALOG( 0xff, 0x7f, IPT_AD_STICK_X, 100, 4, 0x00, 0xff )
	ADC_UNUSED
INPUT_PORTS_END


#define PDRIFT_ANALOG \
	ADC_UNUSED \
	ADC_UNUSED \
	ADC_UNUSED \
	PORT_START	/* ADC3: brake */ \
	PORT_ANALOG( 0xff, 0x00, IPT_PEDAL2, 100, 40, 0x00, 0xff ) \
	PORT_START	/* ADC4: gas pedal */ \
	PORT_ANALOG( 0xff, 0x00, IPT_PEDAL, 100, 20, 0x00, 0xff ) \
	PORT_START	/* ADC5: steering */ \
	PORT_ANALOG( 0xff, 0x80, IPT_PADDLE, 100, 4, 0x20, 0xe0 ) \
	ADC_UNUSED

/* port B for Power Drift: the gear shift is a toggle, active high */
#define PDRIFT_GENERAL \
	PORT_START	/* port A */ \
	PORT_BIT( 0xff, IP_ACTIVE_LOW, IPT_UNKNOWN ) \
	PORT_START	/* port B: general */ \
	PORT_BIT( 0x01, IP_ACTIVE_LOW, IPT_UNKNOWN ) \
	PORT_SERVICE_NO_TOGGLE( 0x02, IP_ACTIVE_LOW ) \
	PORT_BIT( 0x04, IP_ACTIVE_LOW, IPT_SERVICE1 ) \
	PORT_BIT( 0x08, IP_ACTIVE_LOW, IPT_START1 ) \
	PORT_BIT( 0x10, IP_ACTIVE_LOW, IPT_UNKNOWN ) \
	PORT_BITX(0x20, IP_ACTIVE_HIGH, IPT_BUTTON1 | IPF_TOGGLE, "Gear Shift", KEYCODE_SPACE, IP_JOY_DEFAULT ) \
	PORT_BIT( 0x40, IP_ACTIVE_LOW, IPT_COIN1 ) \
	PORT_BIT( 0x80, IP_ACTIVE_LOW, IPT_COIN2 )

INPUT_PORTS_START( pdrift )
	PDRIFT_GENERAL
	YBOARD_PORTS_CDE

	PORT_START	/* port F: DSW (SWB) */
	PORT_DIPNAME( 0x03, 0x02, DEF_STR( Cabinet ) )
	PORT_DIPSETTING(    0x03, "Moving" )
	PORT_DIPSETTING(    0x02, "Upright/Sit Down" )
	PORT_DIPSETTING(    0x01, "Mini Upright" )
	PORT_DIPNAME( 0x04, 0x00, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(    0x04, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x18, 0x08, "Credits" )
	PORT_DIPSETTING(    0x08, "1 to Start, 1 to Continue" )
	PORT_DIPSETTING(    0x18, "2 to Start, 1 to Continue" )
	PORT_DIPSETTING(    0x00, "2 to Start, 2 to Continue" )
	PORT_DIPSETTING(    0x10, "3 to Start, 2 to Continue" )
	PORT_DIPNAME( 0x20, 0x20, DEF_STR( Allow_Continue ) )
	PORT_DIPSETTING(    0x00, DEF_STR( No ) )
	PORT_DIPSETTING(    0x20, DEF_STR( Yes ) )
	PORT_DIPNAME( 0xc0, 0xc0, DEF_STR( Difficulty ) )
	PORT_DIPSETTING(    0x80, "Easy" )
	PORT_DIPSETTING(    0xc0, "Normal" )
	PORT_DIPSETTING(    0x40, "Hard" )
	PORT_DIPSETTING(    0x00, "Hardest" )

	YBOARD_COINAGE
	YBOARD_PORT_H
	PDRIFT_ANALOG
INPUT_PORTS_END


/* earlier World and Japanese sets: no credits setting, initial credit instead */
INPUT_PORTS_START( pdriftj )
	PDRIFT_GENERAL
	YBOARD_PORTS_CDE

	PORT_START	/* port F: DSW (SWB) */
	PORT_DIPNAME( 0x03, 0x02, DEF_STR( Cabinet ) )
	PORT_DIPSETTING(    0x03, "Moving" )
	PORT_DIPSETTING(    0x02, "Upright/Sit Down" )
	PORT_DIPSETTING(    0x01, "Mini Upright" )
	PORT_DIPNAME( 0x04, 0x00, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(    0x04, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x08, 0x08, DEF_STR( Unused ) )
	PORT_DIPSETTING(    0x08, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x10, 0x00, "Initial Credit" )
	PORT_DIPSETTING(    0x00, "1" )
	PORT_DIPSETTING(    0x10, "2" )
	PORT_DIPNAME( 0x20, 0x20, DEF_STR( Allow_Continue ) )
	PORT_DIPSETTING(    0x00, DEF_STR( No ) )
	PORT_DIPSETTING(    0x20, DEF_STR( Yes ) )
	PORT_DIPNAME( 0xc0, 0xc0, DEF_STR( Difficulty ) )
	PORT_DIPSETTING(    0x80, "Easy" )
	PORT_DIPSETTING(    0xc0, "Normal" )
	PORT_DIPSETTING(    0x40, "Hard" )
	PORT_DIPSETTING(    0x00, "Hardest" )

	YBOARD_COINAGE
	YBOARD_PORT_H
	PDRIFT_ANALOG
INPUT_PORTS_END


INPUT_PORTS_START( rchase )
	PORT_START	/* port A */
	PORT_BIT( 0xff, IP_ACTIVE_LOW, IPT_UNKNOWN )

	PORT_START	/* port B: general */
	PORT_BIT( 0x01, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x02, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_SERVICE_NO_TOGGLE( 0x04, IP_ACTIVE_LOW )
	PORT_BIT( 0x08, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_BIT( 0x10, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x20, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x40, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0x80, IP_ACTIVE_LOW, IPT_START1 )

	YBOARD_PORTS_CDE

	PORT_START	/* port F: DSW (SWB) */
	PORT_DIPNAME( 0x03, 0x03, "Credits" )
	PORT_DIPSETTING(    0x03, "1 to Start, 1 to Continue" )
	PORT_DIPSETTING(    0x02, "2 to Start, 1 to Continue" )
	PORT_DIPSETTING(    0x01, "3 to Start, 2 to Continue" )
	PORT_DIPSETTING(    0x00, "4 to Start, 3 to Continue" )
	PORT_DIPNAME( 0x04, 0x00, "Coin Chute" )
	PORT_DIPSETTING(    0x04, "Single" )
	PORT_DIPSETTING(    0x00, "Twin" )
	PORT_DIPNAME( 0x08, 0x00, DEF_STR( Cabinet ) )
	PORT_DIPSETTING(    0x08, "Moving" )
	PORT_DIPSETTING(    0x00, DEF_STR( Upright ) )
	PORT_DIPNAME( 0x10, 0x10, DEF_STR( Unused ) )
	PORT_DIPSETTING(    0x10, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x60, 0x60, DEF_STR( Difficulty ) )
	PORT_DIPSETTING(    0x40, "Easy" )
	PORT_DIPSETTING(    0x60, "Normal" )
	PORT_DIPSETTING(    0x20, "Hard" )
	PORT_DIPSETTING(    0x00, "Hardest" )
	PORT_DIPNAME( 0x80, 0x00, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(    0x80, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )

	PORT_START	/* port G: coinage (SWA) */
	PORT_DIPNAME( 0x03, 0x03, "Coin to Credit" )
	PORT_DIPSETTING(    0x00, DEF_STR( 4C_1C ) )
	PORT_DIPSETTING(    0x01, DEF_STR( 3C_1C ) )
	PORT_DIPSETTING(    0x02, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(    0x03, DEF_STR( 1C_1C ) )
	PORT_DIPNAME( 0x04, 0x04, "Coin #1 multiplier" )
	PORT_DIPSETTING(    0x04, "x1" )
	PORT_DIPSETTING(    0x00, "x2" )
	PORT_DIPNAME( 0x18, 0x18, "Coin #2 multiplier" )
	PORT_DIPSETTING(    0x18, "x1" )
	PORT_DIPSETTING(    0x10, "x4" )
	PORT_DIPSETTING(    0x08, "x5" )
	PORT_DIPSETTING(    0x00, "x6" )
	PORT_DIPNAME( 0xe0, 0xe0, "Bonus Adder" )
	PORT_DIPSETTING(    0xe0, "None" )
	PORT_DIPSETTING(    0xc0, "2 gives +1" )
	PORT_DIPSETTING(    0xa0, "3 gives +1" )
	PORT_DIPSETTING(    0x80, "4 gives +1" )
	PORT_DIPSETTING(    0x60, "5 gives +1" )
	PORT_DIPSETTING(    0x40, "6 gives +1" )
	PORT_DIPSETTING(    0x20, "7 gives +1" )
	PORT_DIPSETTING(    0x00, "Error" )

	YBOARD_PORT_H

	PORT_START	/* ADC0: gun 1 X */
	PORT_ANALOG( 0xff, 0x80, IPT_LIGHTGUN_X, 50, 5, 0x00, 0xff )
	PORT_START	/* ADC1: gun 1 Y */
	PORT_ANALOG( 0xff, 0x80, IPT_LIGHTGUN_Y, 50, 5, 0x00, 0xff )
	PORT_START	/* ADC2: gun 2 X */
	PORT_ANALOG( 0xff, 0x80, IPT_LIGHTGUN_X | IPF_PLAYER2, 50, 5, 0x00, 0xff )
	PORT_START	/* ADC3: gun 2 Y */
	PORT_ANALOG( 0xff, 0x80, IPT_LIGHTGUN_Y | IPF_PLAYER2, 50, 5, 0x00, 0xff )
	ADC_UNUSED
	ADC_UNUSED
	ADC_UNUSED
INPUT_PORTS_END


INPUT_PORTS_START( strkfgtr )
	YBOARD_GENERAL(IPT_BUTTON3, IPT_BUTTON1, IPT_BUTTON2)	/* after burner, vulcan, missile */
	YBOARD_PORTS_CDE

	PORT_START	/* port F: DSW (SWB) */
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Difficulty ) )
	PORT_DIPSETTING(    0x02, "Easy" )
	PORT_DIPSETTING(    0x03, "Normal" )
	PORT_DIPSETTING(    0x01, "Hard" )
	PORT_DIPSETTING(    0x00, "Hardest" )
	PORT_DIPNAME( 0x04, 0x00, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(    0x04, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x08, 0x08, DEF_STR( Allow_Continue ) )
	PORT_DIPSETTING(    0x00, DEF_STR( No ) )
	PORT_DIPSETTING(    0x08, DEF_STR( Yes ) )
	PORT_DIPNAME( 0x30, 0x10, "Credits" )
	PORT_DIPSETTING(    0x10, "1 to Start, 1 to Continue" )
	PORT_DIPSETTING(    0x30, "2 to Start, 1 to Continue" )
	PORT_DIPSETTING(    0x20, "3 to Start, 2 to Continue" )
	PORT_DIPSETTING(    0x00, "4 to Start, 3 to Continue" )
	PORT_DIPNAME( 0xc0, 0x40, DEF_STR( Cabinet ) )
	PORT_DIPSETTING(    0xc0, "Moving" )
	PORT_DIPSETTING(    0x80, "Cockpit" )
	PORT_DIPSETTING(    0x40, DEF_STR( Upright ) )

	YBOARD_COINAGE
	YBOARD_PORT_H
	GLOC_ANALOG
INPUT_PORTS_END



/*************************************
 *
 *	Sound definitions
 *
 *************************************/

static struct YM2151interface ym2151_interface =
{
	1,
	SOUND_CLOCK/8,
	{ YM3012_VOL(43,MIXER_PAN_LEFT,43,MIXER_PAN_RIGHT) },
	{ sound_cpu_irq }
};


/* same rate setting as the X-board driver: in this core's SegaPCM, SAMPLE15K is
   the 315-5218 running at 4 MHz (SAMPLE32K plays the samples an octave too high) */
static struct SEGAPCMinterface segapcm_interface =
{
	SEGAPCM_SAMPLE15K,
	BANK_12M | BANK_MASKF8,
	REGION_SOUND1,
	100		/* MAME mixes the SegaPCM at 1.0 and the YM2151 at 0.43 */
};



/*************************************
 *
 *	Machine driver
 *
 *************************************/

static MACHINE_DRIVER_START( yboard )

	/* basic machine hardware */
	MDRV_CPU_ADD(M68000, MASTER_CLOCK/4)
	MDRV_CPU_MEMORY(main_readmem, main_writemem)

	MDRV_CPU_ADD(M68000, MASTER_CLOCK/4)
	MDRV_CPU_MEMORY(subx_readmem, subx_writemem)

	MDRV_CPU_ADD(M68000, MASTER_CLOCK/4)
	MDRV_CPU_MEMORY(suby_readmem, suby_writemem)

	MDRV_CPU_ADD(Z80, SOUND_CLOCK/8)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU)
	MDRV_CPU_MEMORY(sound_readmem, sound_writemem)
	MDRV_CPU_PORTS(sound_readport, sound_writeport)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(1000000 * (262 - 224) / (262 * 60))

	MDRV_MACHINE_INIT(yboard)
	MDRV_NVRAM_HANDLER(yboard)
	MDRV_INTERLEAVE(100)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(342, 262)
	MDRV_VISIBLE_AREA(0*8, 40*8-1, 0*8, 28*8-1)
	MDRV_PALETTE_LENGTH(8192*3)

	MDRV_VIDEO_START(yboard)
	MDRV_VIDEO_UPDATE(yboard)

	/* sound hardware */
	MDRV_SOUND_ATTRIBUTES(SOUND_SUPPORTS_STEREO)
	MDRV_SOUND_ADD(YM2151, ym2151_interface)
	MDRV_SOUND_ADD(SEGAPCM, segapcm_interface)
MACHINE_DRIVER_END



/*************************************
 *
 *	ROM definitions (from current MAME)
 *
 *************************************/

#include "segaybd_roms.inc"



/*************************************
 *
 *	Driver initialization
 *
 *************************************/

static DRIVER_INIT( yboard )
{
	shared_ram = auto_malloc(0x10000);
	backupram = auto_malloc(0x4000);
	main_ram = auto_malloc(0x10000);
	subx_ram = auto_malloc(0x4000);
	suby_ram = auto_malloc(0x10000);
	segaic16_spriteram_0 = auto_malloc(0x1000);
	segaic16_spriteram_1 = auto_malloc(0x10000);
	segaic16_rotateram_0 = auto_malloc(0x800);
	paletteram16 = auto_malloc(0x4000);

	memset(shared_ram, 0, 0x10000);
	memset(backupram, 0, 0x4000);
	memset(main_ram, 0, 0x10000);
	memset(subx_ram, 0, 0x4000);
	memset(suby_ram, 0, 0x10000);
	memset(segaic16_spriteram_0, 0, 0x1000);
	memset(segaic16_spriteram_1, 0, 0x10000);
	memset(segaic16_rotateram_0, 0, 0x800);
	memset(paletteram16, 0, 0x4000);

	state_save_register_UINT8 ("yboard", 0, "misc_io_data", misc_io_data, sizeof(misc_io_data));
	state_save_register_UINT8 ("yboard", 0, "analog_data", analog_data, sizeof(analog_data));
	state_save_register_UINT8 ("yboard", 0, "vblank_irq_state", &vblank_irq_state, 1);
	state_save_register_UINT8 ("yboard", 0, "timer_irq_state", &timer_irq_state, 1);
	state_save_register_UINT16("yboard", 0, "shared_ram", shared_ram, 0x8000);
	state_save_register_UINT16("yboard", 0, "backupram", backupram, 0x2000);
	state_save_register_UINT16("yboard", 0, "main_ram", main_ram, 0x8000);
	state_save_register_UINT16("yboard", 0, "subx_ram", subx_ram, 0x2000);
	state_save_register_UINT16("yboard", 0, "suby_ram", suby_ram, 0x8000);
	state_save_register_UINT16("yboard", 0, "spriteram_0", segaic16_spriteram_0, 0x800);
	state_save_register_UINT16("yboard", 0, "spriteram_1", segaic16_spriteram_1, 0x8000);
	state_save_register_UINT16("yboard", 0, "rotateram_0", segaic16_rotateram_0, 0x400);
	state_save_register_UINT16("yboard", 0, "paletteram", paletteram16, 0x2000);
}



/*************************************
 *
 *	Game drivers
 *
 *************************************/

GAME( 1988, gforce2,   0,        yboard, gforce2,  yboard, ROT0, "Sega", "Galaxy Force 2" )
GAME( 1988, gforce2sd, gforce2,  yboard, gforce2,  yboard, ROT0, "Sega", "Galaxy Force 2 (Super Deluxe unit)" )
GAME( 1988, gforce2ja, gforce2,  yboard, gforce2,  yboard, ROT0, "Sega", "Galaxy Force 2 (Japan, Rev A)" )
GAME( 1988, gforce2j,  gforce2,  yboard, gforce2,  yboard, ROT0, "Sega", "Galaxy Force 2 (Japan)" )

GAME( 1990, gloc,      0,        yboard, gloc,     yboard, ROT0, "Sega", "G-LOC Air Battle (World)" )
GAME( 1990, glocj,     gloc,     yboard, gloc,     yboard, ROT0, "Sega", "G-LOC Air Battle (Japan)" )
GAME( 1990, glocu,     gloc,     yboard, gloc,     yboard, ROT0, "Sega", "G-LOC Air Battle (US)" )
GAME( 1990, glocr360,  gloc,     yboard, glocr360, yboard, ROT0, "Sega", "G-LOC R360 (World)" )
GAME( 1990, glocr360j, gloc,     yboard, glocr360, yboard, ROT0, "Sega", "G-LOC R360 (Japan)" )

GAME( 1988, pdrift,    0,        yboard, pdrift,   yboard, ROT0, "Sega", "Power Drift (World, Rev A)" )
GAME( 1988, pdrifta,   pdrift,   yboard, pdrift,   yboard, ROT0, "Sega", "Power Drift (World)" )
GAME( 1988, pdrifte,   pdrift,   yboard, pdriftj,  yboard, ROT0, "Sega", "Power Drift (World, earlier)" )
GAME( 1988, pdriftj,   pdrift,   yboard, pdriftj,  yboard, ROT0, "Sega", "Power Drift (Japan, Rev C)" )
GAME( 1988, pdriftjb,  pdrift,   yboard, pdriftj,  yboard, ROT0, "Sega", "Power Drift (Japan, Rev B)" )
GAME( 1988, pdriftja,  pdrift,   yboard, pdriftj,  yboard, ROT0, "Sega", "Power Drift (Japan, Rev A)" )
GAMEX(1988, pdriftl,   0,        yboard, pdriftj,  yboard, ROT0, "Sega", "Power Drift - Link Version (Japan, Rev A)", GAME_NOT_WORKING )

GAME( 1991, rchase,    0,        yboard, rchase,   yboard, ROT0, "Sega", "Rail Chase (World)" )
GAME( 1991, rchasej,   rchase,   yboard, rchase,   yboard, ROT0, "Sega", "Rail Chase (Japan)" )
GAME( 1991, rchasejb,  rchase,   yboard, rchase,   yboard, ROT0, "Sega", "Rail Chase (Japan, Rev B)" )

GAME( 1991, strkfgtr,  0,        yboard, strkfgtr, yboard, ROT0, "Sega", "Strike Fighter (World)" )
GAME( 1991, strkfgtrj, strkfgtr, yboard, strkfgtr, yboard, ROT0, "Sega", "Strike Fighter (Japan)" )
