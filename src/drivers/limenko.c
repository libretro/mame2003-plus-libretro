/********************************************************************

 Limenko Power System 2, from MAME 0.264 (misc/limenko.cpp)

 driver by Pierpaolo Prazzoli, some bits by Tomasz Slanina

 Games Supported:
   Dynamite Bomber
   Legend of Heroes
   Super Bubble 2003 (World and Asia)
   Spotty (only the graphics chip of Limenko's system)

 CPU:   Hyperstone E1-32XN (Spotty: GMS30C2232)
 Sound: QS1000 (Spotty: AT89C4051 + OKI M6295)

 The three tilemaps (8x8, 8bpp, 128x64) and the sprites are drawn
 straight from the graphics ROMs.

*********************************************************************/

#include "driver.h"
#include "state.h"
#include "cpu/e132xs/e132xs.h"
#include "cpu/i8051/i8051.h"
#include "machine/eeprom.h"
#include "sndhrdw/qs1000.h"

static data32_t *limenko_mainram;
static data32_t limenko_vram[0x20000 / 4];	/* 0x80000000-0x8001ffff */
static data32_t spotty_ram[0x500 / 4];		/* 0x40002000-0x400024d3 */
#define LIMENKO_FG       (&limenko_vram[0x00000 / 4])
#define LIMENKO_MD       (&limenko_vram[0x08000 / 4])
#define LIMENKO_BG       (&limenko_vram[0x10000 / 4])
#define LIMENKO_SPRITES  (&limenko_vram[0x18000 / 4])
#define LIMENKO_PALETTE  (&limenko_vram[0x1c000 / 4])
#define LIMENKO_VIDEOREG (&limenko_vram[0x1ffec / 4])

static int limenko_spriteram_bit;
static int limenko_prev_sprites_count;
static UINT16 *limenko_sprites_bitmap;		/* 512 x 512 */
static UINT8 *limenko_sprites_pri;		/* 512 x 512 */
static UINT8 *limenko_gfx;
static UINT32 limenko_gfx_len;
static UINT32 limenko_gfx_tiles;
static int limenko_is_spotty;

static int limenko_latch, limenko_latch_pending;
static int spotty_p1, spotty_p3;


/***************************************************************************
    Video
***************************************************************************/

static void limenko_set_color(int i)
{
	data32_t d = LIMENKO_PALETTE[i >> 1];
	int c = (i & 1) ? (d & 0xffff) : (d >> 16);	/* xBGR_555 */
	palette_set_color(i, pal5bit(c), pal5bit(c >> 5), pal5bit(c >> 10));
}

static void limenko_draw_single_sprite(int width, int height, UINT32 code, UINT32 color,
				int flipx, int flipy, int offsx, int offsy, UINT8 priority)
{
	const UINT16 pal = color << 8;
	const UINT8 *source_base = &limenko_gfx[code];
	int xinc = flipx ? -1 : 1;
	int yinc = flipy ? -1 : 1;
	int x_index_base = flipx ? width - 1 : 0;
	int y_index = flipy ? height - 1 : 0;
	int sx = offsx;
	int sy = offsy;
	int ex = sx + width;
	int ey = sy + height;
	int x, y;

	if (sx < 0)
	{	/* clip left */
		int pixels = 0 - sx;
		sx += pixels;
		x_index_base += xinc * pixels;
	}
	if (sy < 0)
	{	/* clip top */
		int pixels = 0 - sy;
		sy += pixels;
		y_index += yinc * pixels;
	}
	if (ex > 512)	/* clip right */
		ex = 512;
	if (ey > 512)	/* clip bottom */
		ey = 512;

	if (ex > sx)
	{
		for (y = sy; y < ey; y++)
		{
			const UINT8 *source = source_base + y_index * width;
			UINT16 *dest = &limenko_sprites_bitmap[y * 512];
			UINT8 *pri = &limenko_sprites_pri[y * 512];
			int x_index = x_index_base;
			for (x = sx; x < ex; x++)
			{
				const UINT8 c = source[x_index];
				if (c != 0)
				{
					if (pri[x] < priority)
					{
						dest[x] = pal + c;
						pri[x] = priority;
					}
				}
				x_index += xinc;
			}
			y_index += yinc;
		}
	}
}

static void limenko_draw_sprites(void)
{
	const data32_t *sprites = LIMENKO_SPRITES + (0x200 * 2 * limenko_spriteram_bit);
	int i;

	memset(limenko_sprites_pri, 0, 512 * 512);
	memset(limenko_sprites_bitmap, 0, 512 * 512 * sizeof(UINT16));

	for (i = 0; i <= limenko_prev_sprites_count * 2; i += 2)
	{
		int x, width, flipx, y, height, flipy, pri;
		UINT32 code, color;

		if (~sprites[i] & 0x80000000)
			continue;

		x      =  ((sprites[i + 0] & 0x01ff0000) >> 16);
		width  = (((sprites[i + 0] & 0x0e000000) >> 25) + 1) * 8;
		flipx  =    sprites[i + 0] & 0x10000000;
		y      =    sprites[i + 0] & 0x000001ff;
		height = (((sprites[i + 0] & 0x00000e00) >> 9) + 1) * 8;
		flipy  =    sprites[i + 0] & 0x00001000;
		code   =   (sprites[i + 1] & 0x0007ffff) << 6;
		color  =   (sprites[i + 1] & 0xf0000000) >> 28;
		pri    =   (sprites[i + 1] & 0x04000000) ? 1 : 2;

		/* Bounds checking */
		if ((code + (width * height)) > limenko_gfx_len)
			continue;

		limenko_draw_single_sprite(width, height, code, color, flipx, flipy, x, y, pri);
		limenko_draw_single_sprite(width, height, code, color, flipx, flipy, x - 512, y, pri);
		limenko_draw_single_sprite(width, height, code, color, flipx, flipy, x, y - 512, pri);
		limenko_draw_single_sprite(width, height, code, color, flipx, flipy, x - 512, y - 512, pri);
	}
}

/* 128x64 tiles of 8x8, 8bpp raw (gfx_8x8x8_raw), 16 colors of 256 */
static void limenko_draw_layer(struct mame_bitmap *bitmap, const struct rectangle *cliprect,
				const data32_t *videoram, UINT32 scroll, int opaque, UINT8 *pri, int pri_value)
{
	int scrollx = (scroll >> 16) & 0xffff;
	int scrolly = scroll & 0xffff;
	int x, y;

	for (y = cliprect->min_y; y <= cliprect->max_y; y++)
	{
		int sy = (y + scrolly) & 0x1ff;
		const data32_t *row = &videoram[(sy >> 3) * 128];
		UINT16 *dest = (UINT16 *)bitmap->line[y];
		UINT8 *p = pri ? &pri[y * 512] : NULL;

		x = cliprect->min_x;
		while (x <= cliprect->max_x)
		{
			/* one tile row at a time: fetch the tile once, then up to 8 pixels */
			int sx = (x + scrollx) & 0x3ff;
			data32_t tile = row[sx >> 3];
			UINT32 code = (tile & 0x7ffff) % limenko_gfx_tiles;
			const UINT8 *gfx = &limenko_gfx[code * 64 + (sy & 7) * 8] + (sx & 7);
			const pen_t *pens = &Machine->pens[((tile >> 28) & 0xf) * 256];
			int n = 8 - (sx & 7), i;

			if (n > cliprect->max_x - x + 1)
				n = cliprect->max_x - x + 1;

			if (opaque)
			{
				for (i = 0; i < n; i++)
					dest[x + i] = pens[gfx[i]];
				if (p)
					memset(&p[x], pri_value, n);
			}
			else
			{
				for (i = 0; i < n; i++)
				{
					UINT8 c = gfx[i];
					if (c != 0)
					{
						dest[x + i] = pens[c];
						if (p)
							p[x + i] = pri_value;
					}
				}
			}
			x += n;
		}
	}
}

static UINT8 *limenko_screen_pri;	/* 512 x 256 */

static VIDEO_START( limenko )
{
	limenko_sprites_bitmap = auto_malloc(512 * 512 * sizeof(UINT16));
	limenko_sprites_pri = auto_malloc(512 * 512);
	limenko_screen_pri = auto_malloc(512 * 256);
	memset(limenko_sprites_bitmap, 0, 512 * 512 * sizeof(UINT16));
	memset(limenko_sprites_pri, 0, 512 * 512);
	return 0;
}

static VIDEO_UPDATE( limenko )
{
	const data32_t *videoreg = LIMENKO_VIDEOREG;
	int x, y;

	memset(limenko_screen_pri, 0, 512 * 256);

	if (videoreg[0] & 4)
		limenko_draw_layer(bitmap, cliprect, LIMENKO_BG, videoreg[3], 1, NULL, 0);
	if (videoreg[0] & 2)
		limenko_draw_layer(bitmap, cliprect, LIMENKO_MD, videoreg[2], 0, NULL, 0);
	if (videoreg[0] & 1)
		limenko_draw_layer(bitmap, cliprect, LIMENKO_FG, videoreg[1], 0, limenko_screen_pri, 1);

	if (videoreg[0] & 8)
	{
		for (y = cliprect->min_y; y <= cliprect->max_y; y++)
		{
			const UINT16 *source = &limenko_sprites_bitmap[y * 512];
			const UINT8 *source_pri = &limenko_sprites_pri[y * 512];
			const UINT8 *dest_pri = &limenko_screen_pri[y * 512];
			UINT16 *dest = (UINT16 *)bitmap->line[y];
			for (x = cliprect->min_x; x <= cliprect->max_x; x++)
			{
				if (source[x] != 0)
				{
					if (dest_pri[x] < source_pri[x])
						dest[x] = Machine->pens[source[x]];
				}
			}
		}
	}
}


/***************************************************************************
    Main CPU
***************************************************************************/

static READ32_HANDLER( limenko_vram_r )
{
	return limenko_vram[offset];
}

static WRITE32_HANDLER( limenko_vram_w )
{
	COMBINE_DATA(&limenko_vram[offset]);

	/* palette: 0x8001c000-0x8001dfff, write32 of a 16-bit xBGR_555 palette */
	if (offset >= 0x1c000 / 4 && offset < 0x1e000 / 4)
	{
		int i = (offset - 0x1c000 / 4) * 2;
		if (!(mem_mask & 0xffff0000))
			limenko_set_color(i);
		if (!(mem_mask & 0x0000ffff))
			limenko_set_color(i + 1);
	}
}

static WRITE32_HANDLER( limenko_spriteram_buffer_w )
{
	limenko_spriteram_bit ^= 1;
	limenko_draw_sprites();
	limenko_prev_sprites_count = (LIMENKO_VIDEOREG[0] & 0x1ff0000) >> 16;
}

static READ32_HANDLER( spotty_ram_r )
{
	return spotty_ram[offset];
}

static WRITE32_HANDLER( spotty_ram_w )
{
	COMBINE_DATA(&spotty_ram[offset]);
}

static WRITE32_HANDLER( limenko_coincounter_w )
{
	coin_counter_w(0, data & 0x10000);
}

static WRITE32_HANDLER( limenko_eeprom_w )
{
	/* EEPROMOUT: same order as the MAME port fields (cs, clk, di) */
	EEPROM_set_cs_line((data & 0x00010000) ? CLEAR_LINE : ASSERT_LINE);
	EEPROM_set_clock_line((data & 0x00020000) ? ASSERT_LINE : CLEAR_LINE);
	EEPROM_write_bit((data & 0x00040000) ? 1 : 0);
}

static READ32_HANDLER( limenko_in0_r ) { return (readinputport(0) << 16) | 0xffff; }
static READ32_HANDLER( limenko_in1_r ) { return (readinputport(1) << 16) | 0xffff; }

static READ32_HANDLER( limenko_in2_r )
{
	/* bit 23 = eeprom, bit 31 (Spotty: bit 19) = spriteram location */
	UINT32 sprbit = limenko_is_spotty ? 0x00080000 : 0x80000000;
	UINT32 res = (readinputport(2) << 16) | 0xffff;
	res &= ~(0x00800000 | sprbit);
	if (EEPROM_read_bit())
		res |= 0x00800000;
	if (limenko_spriteram_bit)
		res |= sprbit;
	return res;
}

static void limenko_latch_cb(int data)
{
	limenko_latch = data;
	limenko_latch_pending = 1;
	if (!limenko_is_spotty)
		qs1000_set_irq(1);
}

static WRITE32_HANDLER( limenko_soundlatch_w )
{
	if (!(mem_mask & 0x00ff0000))
		timer_set(TIME_NOW, (data >> 16) & 0xff, limenko_latch_cb);
}

static MEMORY_READ32_START( limenko_readmem )
	{ 0x00000000, 0x001fffff, MRA32_RAM },
	{ 0x40000000, 0x403fffff, MRA32_BANK2 },
	{ 0x80000000, 0x8001ffff, limenko_vram_r },
	{ 0xffe00000, 0xffffffff, MRA32_BANK1 },
MEMORY_END

static MEMORY_WRITE32_START( limenko_writemem )
	{ 0x00000000, 0x001fffff, MWA32_RAM, &limenko_mainram },
	{ 0x40000000, 0x403fffff, MWA32_ROM },
	{ 0x80000000, 0x8001ffff, limenko_vram_w },
	{ 0x8003e000, 0x8003e003, limenko_spriteram_buffer_w },
	{ 0xffe00000, 0xffffffff, MWA32_ROM },
MEMORY_END

static PORT_READ32_START( limenko_readport )
	{ 0x0000, 0x0003, limenko_in0_r },
	{ 0x0800, 0x0803, limenko_in1_r },
	{ 0x1000, 0x1003, limenko_in2_r },
PORT_END

static PORT_WRITE32_START( limenko_writeport )
	{ 0x4000, 0x4003, limenko_coincounter_w },
	{ 0x4800, 0x4803, limenko_eeprom_w },
	{ 0x5000, 0x5003, limenko_soundlatch_w },
PORT_END

static MEMORY_READ32_START( spotty_readmem )
	{ 0x00000000, 0x001fffff, MRA32_RAM },
	{ 0x40002000, 0x400024d3, spotty_ram_r },	/* ? */
	{ 0x80000000, 0x8001ffff, limenko_vram_r },
	{ 0xfff00000, 0xffffffff, MRA32_BANK1 },
MEMORY_END

static MEMORY_WRITE32_START( spotty_writemem )
	{ 0x00000000, 0x001fffff, MWA32_RAM, &limenko_mainram },
	{ 0x40002000, 0x400024d3, spotty_ram_w },
	{ 0x80000000, 0x8001ffff, limenko_vram_w },
	{ 0x8003e000, 0x8003e003, limenko_spriteram_buffer_w },
	{ 0xfff00000, 0xffffffff, MWA32_ROM },
MEMORY_END

static PORT_READ32_START( spotty_readport )
	{ 0x0000, 0x0003, limenko_in0_r },
	{ 0x0800, 0x0803, limenko_in1_r },
	{ 0x1000, 0x1003, limenko_in2_r },
PORT_END

static PORT_WRITE32_START( spotty_writeport )
	{ 0x0800, 0x0803, MWA32_NOP },	/* hopper related */
	{ 0x4800, 0x4803, limenko_eeprom_w },
	{ 0x5000, 0x5003, limenko_soundlatch_w },
PORT_END


/***************************************************************************
    Sound: QS1000 (P1 = latch, P3 = program ROM bank and /IRQ clear)
***************************************************************************/

static READ_HANDLER( limenko_qs_p1_r )
{
	return limenko_latch;
}

static READ_HANDLER( limenko_qs_zero_r )
{
	return 0;
}

static WRITE_HANDLER( limenko_qs_p3_w )
{
	qs1000_set_bank(data & 0x07);
	if (!(data & 0x20))
	{
		limenko_latch_pending = 0;
		qs1000_set_irq(0);
	}
}

static MEMORY_READ_START( limenko_qs1000_readmem )
	{ 0x0000, 0x7fff, MRA_ROM },
MEMORY_END

static MEMORY_WRITE_START( limenko_qs1000_writemem )
	{ 0x0000, 0x7fff, MWA_ROM },
MEMORY_END

static PORT_READ_START( limenko_qs1000_readport )
	{ I8051_P0, I8051_P0, limenko_qs_zero_r },
	{ I8051_P1, I8051_P1, limenko_qs_p1_r },
	{ I8051_P2, I8051_P3, limenko_qs_zero_r },
PORT_END

static PORT_WRITE_START( limenko_qs1000_writeport )
	{ I8051_P0, I8051_P2, MWA_NOP },
	{ I8051_P3, I8051_P3, limenko_qs_p3_w },
PORT_END


/***************************************************************************
    Sound: Spotty (AT89C4051 driving the OKI through P1/P3)
***************************************************************************/

static READ_HANDLER( spotty_p1_r )
{
	return spotty_p1;
}

static WRITE_HANDLER( spotty_p1_w )
{
	spotty_p1 = data;
}

static READ_HANDLER( spotty_p3_r )
{
	return (limenko_latch_pending ? 0 : 1) << 2;
}

static WRITE_HANDLER( spotty_p3_w )
{
	if ((spotty_p3 & 0x01) && !(data & 0x01) && !(data & 0x80))
		spotty_p1 = OKIM6295_status_0_r(0);
	if ((spotty_p3 & 0x02) && !(data & 0x02) && !(data & 0x80))
		OKIM6295_data_0_w(0, spotty_p1);
	if ((spotty_p3 & 0x08) && !(data & 0x08))
	{
		/* soundlatch read (clears pending) */
		spotty_p1 = limenko_latch;
		limenko_latch_pending = 0;
	}

	spotty_p3 = data;
}

static MEMORY_READ_START( spotty_audio_readmem )
	{ 0x0000, 0x0fff, MRA_ROM },
MEMORY_END

static MEMORY_WRITE_START( spotty_audio_writemem )
	{ 0x0000, 0x0fff, MWA_ROM },
MEMORY_END

static PORT_READ_START( spotty_audio_readport )
	{ I8051_P1, I8051_P1, spotty_p1_r },
	{ I8051_P3, I8051_P3, spotty_p3_r },
PORT_END

static PORT_WRITE_START( spotty_audio_writeport )
	{ I8051_P1, I8051_P1, spotty_p1_w },
	{ I8051_P3, I8051_P3, spotty_p3_w },
PORT_END


/***************************************************************************
    Input ports (bits 16-31 of the 32-bit ports; bits 0-15 unused)
***************************************************************************/

INPUT_PORTS_START( legendoh )
	PORT_START	/* IN0 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER3 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER3 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER3 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER3 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER3 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER3 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER3 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER3 )

	PORT_START	/* IN1 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER2 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER2 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER4 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER4 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER4 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER4 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER4 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER4 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER4 )

	PORT_START	/* IN2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_SERVICE_NO_TOGGLE( 0x0020, IP_ACTIVE_LOW )
	PORT_BIT( 0x0040, IP_ACTIVE_HIGH, IPT_SPECIAL )	/* security bit */
	PORT_BIT( 0x0080, IP_ACTIVE_HIGH, IPT_SPECIAL )	/* eeprom */
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START3 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_START4 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_COIN4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_SERVICE2 )
	PORT_DIPNAME( 0x2000, 0x0000, "Sound Enable" )
	PORT_DIPSETTING(      0x2000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x8000, IP_ACTIVE_HIGH, IPT_SPECIAL )	/* changes spriteram location */
INPUT_PORTS_END

INPUT_PORTS_START( sb2003 )
	PORT_START	/* IN0 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* IN1 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER2 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER2 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* IN2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_SERVICE1 )	/* checked in dynabomb I/O test, but doesn't work in game */
	PORT_SERVICE_NO_TOGGLE( 0x0020, IP_ACTIVE_LOW )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_SPECIAL )	/* security bit */
	PORT_BIT( 0x0080, IP_ACTIVE_HIGH, IPT_SPECIAL )	/* eeprom */
	PORT_BIT( 0x1f00, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_DIPNAME( 0x2000, 0x0000, "Sound Enable" )
	PORT_DIPSETTING(      0x2000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x8000, IP_ACTIVE_HIGH, IPT_SPECIAL )	/* changes spriteram location */
INPUT_PORTS_END

INPUT_PORTS_START( spotty )
	PORT_START	/* IN0 */
	PORT_BITX(0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP,    "Hold 1", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN,  "Hold 2", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT,  "Hold 3", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT, "Hold 4", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0010, IP_ACTIVE_LOW, IPT_BUTTON1, "Bet", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0020, IP_ACTIVE_LOW, IPT_BUTTON2, "Stop", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0040, IP_ACTIVE_LOW, IPT_BUTTON3, "Change", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BIT( 0xff80, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* IN1 */
	PORT_BIT( 0x000f, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BITX(0x0010, IP_ACTIVE_LOW, IPT_BUTTON4, "Prize Hopper 1", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0020, IP_ACTIVE_LOW, IPT_BUTTON5, "Prize Hopper 2", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0040, IP_ACTIVE_LOW, IPT_BUTTON6, "Prize Hopper 3", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BIT( 0xff80, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* IN2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0008, IP_ACTIVE_HIGH, IPT_SPECIAL )	/* changes spriteram location */
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_SERVICE_NO_TOGGLE( 0x0020, IP_ACTIVE_LOW )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_SPECIAL )	/* security bit */
	PORT_BIT( 0x0080, IP_ACTIVE_HIGH, IPT_SPECIAL )	/* eeprom */
	PORT_BIT( 0x1f00, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_DIPNAME( 0x2000, 0x2000, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x2000, DEF_STR( On ) )
	PORT_BIT( 0xc000, IP_ACTIVE_LOW, IPT_UNUSED )
INPUT_PORTS_END


/***************************************************************************
    Machine drivers
***************************************************************************/

static NVRAM_HANDLER( limenko )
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

static MACHINE_INIT( limenko )
{
	limenko_latch_pending = 0;
}

static struct OKIM6295interface spotty_okim6295_interface =
{
	1,
	{ 4000000/4/132 },	/* 1 MHz?, pin 7 high */
	{ REGION_SOUND1 },
	{ 100 }
};

static MACHINE_DRIVER_START( limenko )
	MDRV_CPU_ADD_TAG("main", E132XN, 20000000*4)	/* 4x internal multiplier */
	MDRV_CPU_MEMORY(limenko_readmem,limenko_writemem)
	MDRV_CPU_PORTS(limenko_readport,limenko_writeport)
	MDRV_CPU_VBLANK_INT(irq0_line_hold,1)

	MDRV_CPU_ADD_TAG("qs1000", I8052, 24000000 / I8051_CLOCK_DIVIDER)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU)
	MDRV_CPU_MEMORY(limenko_qs1000_readmem,limenko_qs1000_writemem)
	MDRV_CPU_PORTS(limenko_qs1000_readport,limenko_qs1000_writeport)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(0)
	MDRV_INTERLEAVE(20)

	MDRV_MACHINE_INIT(limenko)
	MDRV_NVRAM_HANDLER(limenko)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(384, 240)
	MDRV_VISIBLE_AREA(0, 383, 0, 239)
	MDRV_PALETTE_LENGTH(0x1000)

	MDRV_VIDEO_START(limenko)
	MDRV_VIDEO_UPDATE(limenko)

	/* sound hardware */
	MDRV_SOUND_ATTRIBUTES(SOUND_SUPPORTS_STEREO)
	MDRV_SOUND_ADD(CUSTOM, qs1000_custom_interface)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( spotty )
	MDRV_CPU_ADD_TAG("main", GMS30C2232, 20000000)	/* 20 MHz, no internal multiplier */
	MDRV_CPU_MEMORY(spotty_readmem,spotty_writemem)
	MDRV_CPU_PORTS(spotty_readport,spotty_writeport)
	MDRV_CPU_VBLANK_INT(irq0_line_hold,1)

	MDRV_CPU_ADD_TAG("audio", I8051, 4000000 / I8051_CLOCK_DIVIDER)	/* AT89C4051 */
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU)
	MDRV_CPU_MEMORY(spotty_audio_readmem,spotty_audio_writemem)
	MDRV_CPU_PORTS(spotty_audio_readport,spotty_audio_writeport)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(0)
	MDRV_INTERLEAVE(20)

	MDRV_MACHINE_INIT(limenko)
	MDRV_NVRAM_HANDLER(limenko)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(384, 240)
	MDRV_VISIBLE_AREA(0, 383, 0, 239)
	MDRV_PALETTE_LENGTH(0x1000)

	MDRV_VIDEO_START(limenko)
	MDRV_VIDEO_UPDATE(limenko)

	/* sound hardware */
	MDRV_SOUND_ADD(OKIM6295, spotty_okim6295_interface)
MACHINE_DRIVER_END


/***************************************************************************
    ROMs
***************************************************************************/

ROM_START( dynabomb )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x200000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD16_WORD_SWAP( "rom.u6", 0x000000, 0x200000, CRC(457e015d) SHA1(3afb56cdf903c9084c1f283dc50ec504ce3e199f) )

	ROM_REGION32_BE( 0x400000, REGION_USER2, ROMREGION_ERASEFF )
	ROM_LOAD16_WORD_SWAP( "rom.u5", 0x000000, 0x200000, CRC(7e837adf) SHA1(8613fa187b8d4574b3935aa439aec2515033d64c) )

	ROM_REGION( 0x80000, REGION_CPU2, 0 ) /* QS1000 CPU */
	ROM_LOAD( "rom.u16", 0x00000, 0x20000, CRC(f66d7e4d) SHA1(44f1851405ba525f1ed53521f4de12545ea9c46a) )
	ROM_FILL(            0x20000, 0x60000, 0xff )

	ROM_REGION( 0x800000, REGION_GFX1, 0 )
	ROM_LOAD32_BYTE( "rom.u1", 0x000000, 0x200000, CRC(bf33eff6) SHA1(089b6d88d6d744bcfa036c6869f0444d6ceb26c9) )
	ROM_LOAD32_BYTE( "rom.u2", 0x000001, 0x200000, CRC(790bbcd5) SHA1(fc52c15fffc77dc3b3bc89a9606223c4fbaa578c) )
	ROM_LOAD32_BYTE( "rom.u3", 0x000002, 0x200000, CRC(ec094b12) SHA1(13c105df066ff308cc7e1842907644790946e5b5) )
	ROM_LOAD32_BYTE( "rom.u4", 0x000003, 0x200000, CRC(88b24e3c) SHA1(5f267f08144b413b55ef5e15c52e9cda096b80e7) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP wavetable ROMs */
	ROM_LOAD( "rom.u18",   0x000000, 0x080000, CRC(50d76732) SHA1(6179c7365b62df620a10a1253d524807408821de) )
	ROM_LOAD( "rom.u17",   0x080000, 0x080000, CRC(20f2417c) SHA1(1bdc0b03215f5002eed4c25d670bbb5411189907) )
	ROM_LOAD( "qs1003.u4", 0x200000, 0x200000, CRC(19e4b469) SHA1(9460e5b6a0fbf3fdd6a9fa0dcbf5062a2e07fe02) )
ROM_END

ROM_START( sb2003 ) /* No specific Country/Region */
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x200000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD16_WORD_SWAP( "sb2003_05.u6", 0x00000000, 0x200000, CRC(8aec4554) SHA1(57a12b142eb7bf08dd1e78d3c79222001bbaa636) )

	ROM_REGION32_BE( 0x400000, REGION_USER2, ROMREGION_ERASEFF )

	ROM_REGION( 0x80000, REGION_CPU2, 0 ) /* QS1000 CPU */
	ROM_LOAD( "07.u16", 0x00000, 0x20000, CRC(78acc607) SHA1(30a1aed40d45233dce88c6114989c71aa0f99ff7) )
	ROM_FILL(           0x20000, 0x60000, 0xff )

	ROM_REGION( 0x800000, REGION_GFX1, 0 )
	ROM_LOAD32_BYTE( "01.u1", 0x000000, 0x200000, CRC(d2c7091a) SHA1(deff050eb0aee89f60d5ad13053e4f1bd4d35961) )
	ROM_LOAD32_BYTE( "02.u2", 0x000001, 0x200000, CRC(a0734195) SHA1(8947f351434e2f750c4bdf936238815baaeb8402) )
	ROM_LOAD32_BYTE( "03.u3", 0x000002, 0x200000, CRC(0f020280) SHA1(2c10baec8dbb201ee5e1c4c9d6b962e2ed02df7d) )
	ROM_LOAD32_BYTE( "04.u4", 0x000003, 0x200000, CRC(fc2222b9) SHA1(c7ee8cffbbee1673a9f107f3f163d029c3900230) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP wavetable ROMs */
	ROM_LOAD( "06.u18",    0x000000, 0x200000, CRC(b6ad0d32) SHA1(33e73963ea25e131801dc11f25be6ab18bef03ed) )
	ROM_LOAD( "qs1003.u4", 0x200000, 0x200000, CRC(19e4b469) SHA1(9460e5b6a0fbf3fdd6a9fa0dcbf5062a2e07fe02) )
ROM_END

ROM_START( sb2003a ) /* Asia Region */
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x200000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD16_WORD_SWAP( "sb2003a_05.u6", 0x000000, 0x200000, CRC(265e45a7) SHA1(b9c8b63aa89c08f3d9d404621e301b122f85389a) )

	ROM_REGION32_BE( 0x400000, REGION_USER2, ROMREGION_ERASEFF )

	ROM_REGION( 0x80000, REGION_CPU2, 0 ) /* QS1000 CPU */
	ROM_LOAD( "07.u16", 0x00000, 0x20000, CRC(78acc607) SHA1(30a1aed40d45233dce88c6114989c71aa0f99ff7) )
	ROM_FILL(           0x20000, 0x60000, 0xff )

	ROM_REGION( 0x800000, REGION_GFX1, 0 )
	ROM_LOAD32_BYTE( "01.u1", 0x000000, 0x200000, CRC(d2c7091a) SHA1(deff050eb0aee89f60d5ad13053e4f1bd4d35961) )
	ROM_LOAD32_BYTE( "02.u2", 0x000001, 0x200000, CRC(a0734195) SHA1(8947f351434e2f750c4bdf936238815baaeb8402) )
	ROM_LOAD32_BYTE( "03.u3", 0x000002, 0x200000, CRC(0f020280) SHA1(2c10baec8dbb201ee5e1c4c9d6b962e2ed02df7d) )
	ROM_LOAD32_BYTE( "04.u4", 0x000003, 0x200000, CRC(fc2222b9) SHA1(c7ee8cffbbee1673a9f107f3f163d029c3900230) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP wavetable ROM */
	ROM_LOAD( "06.u18",    0x000000, 0x200000, CRC(b6ad0d32) SHA1(33e73963ea25e131801dc11f25be6ab18bef03ed) )
	ROM_LOAD( "qs1003.u4", 0x200000, 0x200000, CRC(19e4b469) SHA1(9460e5b6a0fbf3fdd6a9fa0dcbf5062a2e07fe02) )
ROM_END

ROM_START( legendoh )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x200000, REGION_USER1, ROMREGION_ERASEFF ) /* Hyperstone CPU Code */
	ROM_LOAD16_WORD_SWAP( "01.sys_rom4", 0x180000, 0x80000, CRC(49b4a91f) SHA1(21619e8cd0b2fba8c2e08158497575a1760f52c5) )

	ROM_REGION32_BE( 0x400000, REGION_USER2, 0 )
	ROM_LOAD16_WORD_SWAP( "sys_rom6", 0x000000, 0x200000, CRC(5c13d467) SHA1(ed07b7e1b22293e256787ab079d00c2fb070bf4f) )
	ROM_LOAD16_WORD_SWAP( "sys_rom5", 0x200000, 0x200000, CRC(19dc8d23) SHA1(433687c6aa24b9456436eecb1dcb57814af3009d) )

	ROM_REGION( 0x1200000, REGION_GFX1, 0 )
	ROM_LOAD32_BYTE( "cg_rom10",     0x0000000, 0x200000, CRC(93a48489) SHA1(a14157d31b4e9c8eb7ebe1b2f1b707ec8c8561a0) )
	ROM_LOAD32_BYTE( "cg_rom20",     0x0000001, 0x200000, CRC(1a6c0258) SHA1(ac7c3b8c2fdfb542103032144a30293d44759fd1) )
	ROM_LOAD32_BYTE( "cg_rom30",     0x0000002, 0x200000, CRC(a0559ef4) SHA1(6622f7107b374c9da816b9814fe93347e7422190) )
	ROM_LOAD32_BYTE( "cg_rom40",     0x0000003, 0x200000, CRC(a607b2b5) SHA1(9a6b867d6a777cbc910b98d505367819e0c20077) )
	ROM_LOAD32_BYTE( "cg_rom11",     0x0800000, 0x200000, CRC(a9fd5a50) SHA1(d15fc4d1697c1505aa98979af09bcfbbc2521145) )
	ROM_LOAD32_BYTE( "cg_rom21",     0x0800001, 0x200000, CRC(b05cdeb2) SHA1(43115146496ee3a820278ffc0b5f0325d6af6335) )
	ROM_LOAD32_BYTE( "cg_rom31",     0x0800002, 0x200000, CRC(a9a0d386) SHA1(501af14ea1af70be4862172701af4850750d3f36) )
	ROM_LOAD32_BYTE( "cg_rom41",     0x0800003, 0x200000, CRC(1c014f45) SHA1(a76246e90b41cc892575f3a3dc26d8d674e3fc3a) )
	ROM_LOAD32_BYTE( "02.cg_rom12",  0x1000000, 0x080000, CRC(8b2e8cbc) SHA1(6ed6db843e27d715e473752dd3853a28bb81a368) )
	ROM_LOAD32_BYTE( "03.cg_rom22",  0x1000001, 0x080000, CRC(a35960c8) SHA1(86914701930512cae81d1ad892d482264f80f695) )
	ROM_LOAD32_BYTE( "04.cg_rom32",  0x1000002, 0x080000, CRC(3f486cab) SHA1(6507d4bb9b4aa7d43f1026e932c82629d4fa44dd) )
	ROM_LOAD32_BYTE( "05.cg_rom42",  0x1000003, 0x080000, CRC(5d807bec) SHA1(c72c77ed0478f705018519cf68a54d22524d05fd) )

	ROM_REGION( 0x80000, REGION_CPU2, 0 ) /* QS1000 CPU */
	ROM_LOAD( "sou_prg.06", 0x000000, 0x80000, CRC(bfafe7aa) SHA1(3e65869fe0970bafb59a0225642834042fdedfa6) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* QDSP wavetable ROMs */
	ROM_LOAD( "sou_rom.07", 0x000000, 0x080000, CRC(4c6eb6d2) SHA1(58bced7bd944e03b0e3dfe1107c01819a33b2b31) )
	ROM_LOAD( "sou_rom.08", 0x080000, 0x080000, CRC(42c32dd5) SHA1(4702771288ba40119de63feb67eed85667235d81) )
	ROM_LOAD( "qs1003.u4",  0x200000, 0x200000, CRC(19e4b469) SHA1(9460e5b6a0fbf3fdd6a9fa0dcbf5062a2e07fe02) )
ROM_END

ROM_START( spotty )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x100000, REGION_USER1, ROMREGION_ERASEFF ) /* Hyperstone CPU Code */
	ROM_LOAD16_WORD_SWAP( "sys_rom2",     0x080000, 0x80000, CRC(6ded8d9b) SHA1(547c532f4014d818c4412244b60dbc439496de20) )

	ROM_REGION( 0x01000, REGION_CPU2, 0 )
	ROM_LOAD( "at89c4051.mcu", 0x000000, 0x01000, CRC(82ceab26) SHA1(9bbc454bdcbc70dc01f10a13c9fc01c884918fe8) )

	/* Expand the gfx roms here */
	ROM_REGION( 0x200000, REGION_GFX1, ROMREGION_ERASE00 )

	ROM_REGION( 0x200000, REGION_USER2, ROMREGION_ERASE00 )
	ROM_LOAD32_BYTE( "gc_rom1",      0x000000, 0x80000, CRC(ea03f9c5) SHA1(5038c03c519c774da253f9ae4fa205e7eeaa2780) )
	ROM_LOAD32_BYTE( "gc_rom3",      0x000001, 0x80000, CRC(0ddac0b9) SHA1(f4ac8e6dd7f1cbdeb97139008982e6c17a3d18b9) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 )
	ROM_LOAD( "sou_rom1",     0x000000, 0x40000, CRC(5791195b) SHA1(de0df8f89f395cbf3508b01aeea05675e110ad04) )
ROM_END


/***************************************************************************
    Driver init
***************************************************************************/

static UINT32 limenko_speedup_pc;
static UINT32 limenko_speedup_addr;

/* the idle loop waits for the vblank interrupt (INT1) to set the variable:
   sleep until the next interrupt instead of eating cycles (MAME: eat 50) */
static READ32_HANDLER( limenko_speedup_r )
{
	data32_t v = limenko_mainram[limenko_speedup_addr / 4];

	if (activecpu_get_pc() == limenko_speedup_pc)
	{
		if (v == 0 && !(activecpu_get_reg(E132XS_FCR) & (1 << 28)))
			cpu_spinuntil_int();
		else
			activecpu_adjust_icount(-50);
	}

	return v;
}

static void limenko_postload(void)
{
	int i;
	for (i = 0; i < 0x1000; i++)
		limenko_set_color(i);
}

static void limenko_init_common(UINT32 speedup_addr, UINT32 speedup_pc, int spotty)
{
	limenko_is_spotty = spotty;
	limenko_gfx = memory_region(REGION_GFX1);
	limenko_gfx_len = memory_region_length(REGION_GFX1);
	limenko_gfx_tiles = limenko_gfx_len / 64;

	cpu_setbank(1, memory_region(REGION_USER1));
	if (!spotty)
		cpu_setbank(2, memory_region(REGION_USER2));

	limenko_speedup_addr = speedup_addr;
	limenko_speedup_pc = speedup_pc;
	install_mem_read32_handler(0, speedup_addr, speedup_addr + 3, limenko_speedup_r);

	memset(limenko_vram, 0, sizeof(limenko_vram));
	memset(spotty_ram, 0, sizeof(spotty_ram));
	limenko_spriteram_bit = 1;
	limenko_prev_sprites_count = 0;
	limenko_latch = limenko_latch_pending = 0;
	spotty_p1 = spotty_p3 = 0;

	if (!spotty)
		qs1000_init(1, REGION_CPU2, REGION_SOUND1, 0x10000);

	state_save_register_UINT32("limenko", 0, "vram", limenko_vram, 0x20000 / 4);
	state_save_register_int   ("limenko", 0, "spriteram_bit", &limenko_spriteram_bit);
	state_save_register_int   ("limenko", 0, "prev_sprites_count", &limenko_prev_sprites_count);
	state_save_register_int   ("limenko", 0, "latch", &limenko_latch);
	state_save_register_int   ("limenko", 0, "latch_pending", &limenko_latch_pending);
	if (spotty)
	{
		state_save_register_UINT32("limenko", 0, "spotty_ram", spotty_ram, 0x500 / 4);
		state_save_register_int   ("limenko", 0, "audiocpu_p1", &spotty_p1);
		state_save_register_int   ("limenko", 0, "audiocpu_p3", &spotty_p3);
	}
	state_save_register_func_postload(limenko_postload);
}

static DRIVER_INIT( dynabomb )
{
	limenko_init_common(0xe2784, 0xc25b8, 0);
}

static DRIVER_INIT( legendoh )
{
	limenko_init_common(0x32ab0, 0x23e32, 0);
}

static DRIVER_INIT( sb2003 )
{
	limenko_init_common(0x135800, 0x26da4, 0);
}

static DRIVER_INIT( spotty )
{
	UINT8 *dst = memory_region(REGION_GFX1);
	UINT8 *src = memory_region(REGION_USER2);
	int x;

	/* expand 4bpp roms to 8bpp space */
	for (x = 0; x < 0x200000; x += 4)
	{
		dst[x+1] = (src[x+0] & 0xf0) >> 4;
		dst[x+0] = (src[x+0] & 0x0f) >> 0;
		dst[x+3] = (src[x+1] & 0xf0) >> 4;
		dst[x+2] = (src[x+1] & 0x0f) >> 0;
	}

	limenko_init_common(0x6626c, 0x8560, 1);
}


/***************************************************************************
    Game drivers
***************************************************************************/

GAME( 2000, dynabomb, 0,      limenko, sb2003,   dynabomb, ROT0, "Limenko",    "Dynamite Bomber (Korea, Rev 1.5)" )
GAME( 2000, legendoh, 0,      limenko, legendoh, legendoh, ROT0, "Limenko",    "Legend of Heroes" )
GAME( 2003, sb2003,   0,      limenko, sb2003,   sb2003,   ROT0, "Limenko",    "Super Bubble 2003 (World, Ver 1.0)" )
GAME( 2003, sb2003a,  sb2003, limenko, sb2003,   sb2003,   ROT0, "Limenko",    "Super Bubble 2003 (Asia, Ver 1.0)" )
/* this game only uses the same graphics chip used in Limenko's system */
GAME( 2001, spotty,   0,      spotty,  spotty,   spotty,   ROT0, "Prince Co.", "Spotty (Ver. 2.0.2)" )
