/********************************************************************

 G-Stream G2020 / X2222, from MAME 0.264 (promat/gstream.cpp)

 G-Stream (c)2002 Oriental Soft Japan
 X2222 (c)2000 Oriental Soft / Promat

 Original driver by David Haywood, based on information by Tomasz
 Slanina and Pierpaolo Prazzoli.

 CPU:   Hyperstone E1-32XT (16MHz x 4)
 Sound: 2 x OKI M6295 (G-Stream; X2222's sound ROM was never dumped)

 G-Stream: 8bpp tiles and sprites with a BGR565 palette.
 X2222: two 8-bit planes make each 16-bit BGR565 pixel.

*********************************************************************/

#include "driver.h"
#include "state.h"
#include "cpu/e132xs/e132xs.h"

static data32_t *gstream_workram;
static data32_t gstream_vram[0x4000 / 4];
static data32_t gstream_nvram[0x2000 / 4];
static data32_t *x2222_ram40;		/* 0x40000000-0x403fffff */
static UINT32 gstream_scrollx[3], gstream_scrolly[3];
static int gstream_oki_bank[2];
static int gstream_toggle;
static int gstream_xoffset;
static int gstream_is_x2222;

/* gfx: 0 = sprites (16x16), 1-3 = bg layers (32x32); 8bpp, linear */
static UINT8 *gstream_gfx[4];
static UINT16 *gstream_gfx16[4];	/* X2222: 16-bit pixels */
static UINT32 gstream_gfx_elements[4];
static UINT8 *gstream_gfx_flags[4];	/* per tile: GFX_TRANSPARENT/OPAQUE/MIXED */

#define GFX_TRANSPARENT	0
#define GFX_OPAQUE		1
#define GFX_MIXED		2

#define GSTREAM_BLACK_PEN	0x1c00	/* bitmap.fill(0) is true black in MAME */


/***************************************************************************
    Video
***************************************************************************/

static void gstream_set_color(int i)
{
	data32_t d = paletteram32[i >> 1];
	int c = (i & 1) ? (d & 0xffff) : (d >> 16);	/* BGR_565 */
	palette_set_color(i, pal5bit(c), pal6bit(c >> 5), pal5bit(c >> 11));
}

static PALETTE_INIT( gstream )
{
	palette_set_color(GSTREAM_BLACK_PEN, 0, 0, 0);
}

static PALETTE_INIT( x2222 )
{
	int c;
	for (c = 0; c < 0x10000; c++)	/* BGR_565, direct */
		palette_set_color(c, pal5bit(c), pal6bit(c >> 5), pal5bit(c >> 11));
}

static void gstream_drawgfx(struct mame_bitmap *bitmap, const struct rectangle *cliprect,
				int gfxnum, UINT32 code, int color, int destx, int desty)
{
	int size = gfxnum ? 32 : 16;
	int colorbase = gfxnum ? (0x1000 + (gfxnum - 1) * 0x400) : 0;
	int srcx = 0, srcy = 0;
	int destendx = destx + size - 1;
	int destendy = desty + size - 1;
	int x, y, w, flags;
	const pen_t *pens;

	if (destx > cliprect->max_x || destendx < cliprect->min_x)
		return;
	if (desty > cliprect->max_y || destendy < cliprect->min_y)
		return;

	code %= gstream_gfx_elements[gfxnum];
	flags = gstream_gfx_flags[gfxnum][code];
	if (flags == GFX_TRANSPARENT)
		return;

	if (destx < cliprect->min_x) { srcx = cliprect->min_x - destx; destx = cliprect->min_x; }
	if (destendx > cliprect->max_x) destendx = cliprect->max_x;
	if (desty < cliprect->min_y) { srcy = cliprect->min_y - desty; desty = cliprect->min_y; }
	if (destendy > cliprect->max_y) destendy = cliprect->max_y;
	w = destendx - destx + 1;

	if (gstream_is_x2222)
	{
		const UINT16 *src = gstream_gfx16[gfxnum] + code * size * size + srcy * size + srcx;
		pens = Machine->pens;
		for (y = desty; y <= destendy; y++, src += size)
		{
			UINT16 *dest = (UINT16 *)bitmap->line[y] + destx;
			if (flags == GFX_OPAQUE)
				for (x = 0; x < w; x++)
					dest[x] = pens[src[x]];
			else
				for (x = 0; x < w; x++)
				{
					UINT16 c = src[x];
					if (c != 0)
						dest[x] = pens[c];
				}
		}
	}
	else
	{
		const UINT8 *src = gstream_gfx[gfxnum] + code * size * size + srcy * size + srcx;
		pens = Machine->pens + colorbase + color * 256;
		for (y = desty; y <= destendy; y++, src += size)
		{
			UINT16 *dest = (UINT16 *)bitmap->line[y] + destx;
			if (flags == GFX_OPAQUE)
				for (x = 0; x < w; x++)
					dest[x] = pens[src[x]];
			else
				for (x = 0; x < w; x++)
				{
					UINT8 c = src[x];
					if (c != 0)	/* transpen 0 */
						dest[x] = pens[c];
				}
		}
	}
}

/* precompute, for every tile, whether it is fully transparent, fully opaque or mixed */
static void gstream_compute_flags(int gfxnum)
{
	int size = gfxnum ? 32 : 16;
	int pixels = size * size;
	UINT32 code;

	gstream_gfx_flags[gfxnum] = auto_malloc(gstream_gfx_elements[gfxnum]);
	for (code = 0; code < gstream_gfx_elements[gfxnum]; code++)
	{
		int i, opaque = 0;
		for (i = 0; i < pixels; i++)
		{
			int c = gstream_is_x2222 ? gstream_gfx16[gfxnum][code * pixels + i]
			                         : gstream_gfx[gfxnum][code * pixels + i];
			if (c != 0)
				opaque++;
		}
		gstream_gfx_flags[gfxnum][code] = (opaque == 0) ? GFX_TRANSPARENT :
		                                  (opaque == pixels) ? GFX_OPAQUE : GFX_MIXED;
	}
}

static void gstream_draw_bg(struct mame_bitmap *bitmap, const struct rectangle *cliprect, int map, const data32_t *ram)
{
	int scrollx = gstream_scrollx[map] & 0x1ff;
	int scrolly = gstream_scrolly[map] & 0x1ff;
	UINT16 basey = scrolly >> 5;
	int x, y;

	for (y = 0; y < 13; y++)
	{
		UINT16 basex = scrollx >> 5;
		for (x = 0; x < 16; x++)
		{
			int vram_data = (ram[(basex & 0x0f) + ((basey & 0x0f) * 0x10)]) >> 16;
			int pal = (vram_data & 0xc000) >> 14;
			int code = (vram_data & 0x0fff);

			gstream_drawgfx(bitmap, cliprect, map + 1, code, pal,
					(x * 32) - (scrollx & 0x1f) - gstream_xoffset, (y * 32) - (scrolly & 0x1f));
			basex++;
		}
		basey++;
	}
}

static VIDEO_START( gstream )
{
	return 0;
}

static VIDEO_UPDATE( gstream )
{
	/* The tilemaps and sprite are interleaved together.
	   Even Words are tilemap tiles, Odd Words are sprite data */
	int i;
	int clk = 0;
	int clk_max = 432 * 262;	/* total usable cycle count for sprites (MAME) */

	fillbitmap(bitmap, Machine->pens[gstream_is_x2222 ? 0 : GSTREAM_BLACK_PEN], cliprect);

	gstream_draw_bg(bitmap, cliprect, 2, gstream_vram + 0x800 / 4);
	gstream_draw_bg(bitmap, cliprect, 1, gstream_vram + 0x400 / 4);
	gstream_draw_bg(bitmap, cliprect, 0, gstream_vram + 0x000 / 4);

	for (i = 0x0000 / 4; i < 0x4000 / 4; i += 4)
	{
		int code, x, y, col;

		clk += 8 + 128;	/* uses 8 cycle per RAM, 128 cycle per drawing tile */
		if (clk >= clk_max)
			break;

		/* Upper bits are used by the tilemaps */
		code = gstream_vram[i + 0] & 0xffff;
		x = gstream_vram[i + 1] & 0x1ff;
		y = gstream_vram[i + 2] & 0xff;
		col = gstream_vram[i + 3] & 0x1f;

		gstream_drawgfx(bitmap, cliprect, 0, code, col, x - gstream_xoffset, y);
		gstream_drawgfx(bitmap, cliprect, 0, code, col, x - gstream_xoffset, y - 0x100);
		gstream_drawgfx(bitmap, cliprect, 0, code, col, x - gstream_xoffset - 0x200, y);
		gstream_drawgfx(bitmap, cliprect, 0, code, col, x - gstream_xoffset - 0x200, y - 0x100);
	}
}


/***************************************************************************
    Memory handlers
***************************************************************************/

static READ32_HANDLER( gstream_vram_r ) { return gstream_vram[offset]; }
static WRITE32_HANDLER( gstream_vram_w ) { COMBINE_DATA(&gstream_vram[offset]); }

static READ32_HANDLER( gstream_nvram_r ) { return gstream_nvram[offset]; }
static WRITE32_HANDLER( gstream_nvram_w ) { COMBINE_DATA(&gstream_nvram[offset]); }

static READ32_HANDLER( x2222_ram40_r ) { return x2222_ram40[offset]; }
static WRITE32_HANDLER( x2222_ram40_w ) { COMBINE_DATA(&x2222_ram40[offset]); }

static READ32_HANDLER( gstream_palette_r )
{
	return paletteram32[offset];
}

static WRITE32_HANDLER( gstream_palette_w )
{
	COMBINE_DATA(&paletteram32[offset]);
	/* 0x1000 + 0x400 * 3 entries are used */
	if (offset * 2 < 0x1c00)
	{
		if (!(mem_mask & 0xffff0000))
			gstream_set_color(offset * 2);
		if (!(mem_mask & 0x0000ffff))
			gstream_set_color(offset * 2 + 1);
	}
}

/* scroll registers: 16-bit, umask32(0xffff0000) */
#define GSTREAM_SCROLL_W(name, var, layer) \
static WRITE32_HANDLER( name ) \
{ \
	if (!(mem_mask & 0xffff0000)) \
		var[layer] = data >> 16; \
}
GSTREAM_SCROLL_W(gstream_scrollx0_w, gstream_scrollx, 0)
GSTREAM_SCROLL_W(gstream_scrollx1_w, gstream_scrollx, 1)
GSTREAM_SCROLL_W(gstream_scrollx2_w, gstream_scrollx, 2)
GSTREAM_SCROLL_W(gstream_scrolly0_w, gstream_scrolly, 0)
GSTREAM_SCROLL_W(gstream_scrolly1_w, gstream_scrolly, 1)
GSTREAM_SCROLL_W(gstream_scrolly2_w, gstream_scrolly, 2)

static ADDRESS_MAP_START( gstream_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x003fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&gstream_workram)
	AM_RANGE(0x4e000000, 0x4e1fffff) AM_READWRITE(MRA32_BANK2, MWA32_ROM)
	AM_RANGE(0x4f000000, 0x4f000003) AM_WRITE(gstream_scrollx2_w)
	AM_RANGE(0x4f200000, 0x4f200003) AM_WRITE(gstream_scrolly2_w)
	AM_RANGE(0x4f400000, 0x4f406fff) AM_READWRITE(gstream_palette_r, gstream_palette_w)
	AM_RANGE(0x4f800000, 0x4f800003) AM_WRITE(gstream_scrollx0_w)
	AM_RANGE(0x4fa00000, 0x4fa00003) AM_WRITE(gstream_scrolly0_w)
	AM_RANGE(0x4fc00000, 0x4fc00003) AM_WRITE(gstream_scrollx1_w)
	AM_RANGE(0x4fe00000, 0x4fe00003) AM_WRITE(gstream_scrolly1_w)
	AM_RANGE(0x80000000, 0x80003fff) AM_READWRITE(gstream_vram_r, gstream_vram_w)
	AM_RANGE(0xffc00000, 0xffc01fff) AM_READWRITE(gstream_nvram_r, gstream_nvram_w)
	AM_RANGE(0xfff80000, 0xffffffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)
ADDRESS_MAP_END

static ADDRESS_MAP_START( x2222_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x003fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&gstream_workram)
	AM_RANGE(0x40000000, 0x403fffff) AM_READWRITE(x2222_ram40_r, x2222_ram40_w)	/* ?? data gets copied here if present, but game runs without it?? */
	AM_RANGE(0x4fa00000, 0x4fa00003) AM_WRITE(gstream_scrolly2_w)
	AM_RANGE(0x4fb00000, 0x4fb00003) AM_WRITE(gstream_scrollx2_w)
	AM_RANGE(0x4fc00000, 0x4fc00003) AM_WRITE(gstream_scrolly1_w)
	AM_RANGE(0x4fd00000, 0x4fd00003) AM_WRITE(gstream_scrollx1_w)
	AM_RANGE(0x4fe00000, 0x4fe00003) AM_WRITE(gstream_scrolly0_w)
	AM_RANGE(0x4ff00000, 0x4ff00003) AM_WRITE(gstream_scrollx0_w)
	AM_RANGE(0x80000000, 0x80003fff) AM_READWRITE(gstream_vram_r, gstream_vram_w)
	AM_RANGE(0xffc00000, 0xffc01fff) AM_READWRITE(gstream_nvram_r, gstream_nvram_w)	/* Backup RAM (maybe) */
	AM_RANGE(0xfff00000, 0xffffffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)
ADDRESS_MAP_END


/***************************************************************************
    I/O
***************************************************************************/

static READ32_HANDLER( gstream_in0_r ) { return readinputport(0); }

static READ32_HANDLER( gstream_in1_r )
{
	/* bit 15 mirrors the service switch of IN0 */
	return (readinputport(1) & 0x7fff) | (readinputport(0) & 0x8000);
}

static READ32_HANDLER( gstream_in2_r )
{
	/* extra coin switches etc: mirrors of coin, start and service */
	UINT32 in0 = readinputport(0), in1 = readinputport(1);
	UINT32 res = 0xffb0;
	res |= ((in0 & 0x0200) >>  9) << 0;	/* COIN1 */
	res |= ((in1 & 0x0200) >>  9) << 1;	/* COIN2 */
	res |= ((in0 & 0x0400) >> 10) << 2;	/* START1 */
	res |= ((in1 & 0x0400) >> 10) << 3;	/* START2 */
	res |= ((in0 & 0x8000) >> 15) << 6;	/* service */
	return res;
}

static WRITE32_HANDLER( gstream_oki_banking_w )
{
	/* see MAME for the notes on this banking */
	gstream_oki_bank[0] = ((((data >> 6) & 1) & ~((data >> 7) & 1)) << 1) | (((data >> 2) & 1) & ((data >> 3) & 1));
	gstream_oki_bank[1] = ((((data >> 4) & 1) & ~((data >> 5) & 1)) << 1) | (((data >> 0) & 1) & ((data >> 1) & 1));
	OKIM6295_set_bank_base(0, gstream_oki_bank[0] * 0x40000);
	OKIM6295_set_bank_base(1, gstream_oki_bank[1] * 0x40000);
}

static READ32_HANDLER( gstream_oki0_r ) { return OKIM6295_status_0_r(0); }
static READ32_HANDLER( gstream_oki1_r ) { return OKIM6295_status_1_r(0); }

static WRITE32_HANDLER( gstream_oki0_w )
{
	if (!(mem_mask & 0x000000ff))
		OKIM6295_data_0_w(0, data & 0xff);
}

static WRITE32_HANDLER( gstream_oki1_w )
{
	if (!(mem_mask & 0x000000ff))
		OKIM6295_data_1_w(0, data & 0xff);
}

static ADDRESS_MAP_START( gstream_portmap, ADDRESS_SPACE_IO, 32 )
	AM_RANGE(0x4000, 0x4003) AM_READ(gstream_in0_r)
	AM_RANGE(0x4010, 0x4013) AM_READ(gstream_in1_r)
	AM_RANGE(0x4020, 0x4023) AM_READ(gstream_in2_r)
	AM_RANGE(0x4030, 0x4033) AM_WRITE(gstream_oki_banking_w)
	AM_RANGE(0x4040, 0x4043) AM_WRITE(MWA32_NOP)	/* some clocking? */
	AM_RANGE(0x4050, 0x4053) AM_READWRITE(gstream_oki0_r, gstream_oki0_w)
	AM_RANGE(0x4060, 0x4063) AM_READWRITE(gstream_oki1_r, gstream_oki1_w)
ADDRESS_MAP_END

static READ32_HANDLER( x2222_p1_r )  { return readinputport(0); }
static READ32_HANDLER( x2222_p2_r )  { return readinputport(1); }
static READ32_HANDLER( x2222_sys_r ) { return readinputport(2); }
static READ32_HANDLER( x2222_dsw_r ) { return readinputport(3); }

static READ32_HANDLER( x2222_in4_r )
{
	/* bit 7: toggles at each read, or the game hangs when starting
	   (might be a status flag for the sound?) */
	gstream_toggle ^= 0xffff;
	return (readinputport(4) & 0x7f) | ((gstream_toggle & 1) ? 0x00 : 0x80);
}

static ADDRESS_MAP_START( x2222_portmap, ADDRESS_SPACE_IO, 32 )
	AM_RANGE(0x4000, 0x4003) AM_READ(x2222_p1_r)
	AM_RANGE(0x4004, 0x4007) AM_READ(x2222_p2_r)
	AM_RANGE(0x4008, 0x400b) AM_READ(x2222_sys_r)
	AM_RANGE(0x4010, 0x4013) AM_READ(x2222_dsw_r)
	AM_RANGE(0x4028, 0x402b) AM_WRITE(MWA32_NOP)	/* sound */
	AM_RANGE(0x4034, 0x4037) AM_READ(x2222_in4_r)
ADDRESS_MAP_END


/***************************************************************************
    Input ports
***************************************************************************/

INPUT_PORTS_START( gstream )
	PORT_START	/* IN0 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_BIT( 0x7000, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_SERVICE_NO_TOGGLE( 0x8000, IP_ACTIVE_LOW )

	PORT_START	/* IN1 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER2 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER2 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_SERVICE2 )
	PORT_BIT( 0x7000, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_SPECIAL )	/* mirror of the service switch */
INPUT_PORTS_END

INPUT_PORTS_START( x2222 )
	PORT_START	/* P1 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x00c0, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* P2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER2 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER2 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x00c0, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* SYS */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_DIPNAME( 0x0002, 0x0002, "IN1" )
	PORT_DIPSETTING(      0x0002, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_START2 )
	PORT_DIPNAME( 0x0010, 0x0010, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0010, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0020, 0x0020, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0040, 0x0040, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0080, 0x0080, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0080, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )

	PORT_START	/* DSW */
	PORT_DIPNAME( 0x0001, 0x0001, DEF_STR( Free_Play ) )	/* always 99 credits */
	PORT_DIPSETTING(      0x0001, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0006, 0x0004, DEF_STR( Difficulty ) )
	PORT_DIPSETTING(      0x0000, "Easy" )
	PORT_DIPSETTING(      0x0004, "Normal" )
	PORT_DIPSETTING(      0x0002, "Hard" )
	PORT_DIPSETTING(      0x0006, "Very Hard" )
	PORT_DIPNAME( 0x0018, 0x0008, DEF_STR( Lives ) )
	PORT_DIPSETTING(      0x0000, "1" )
	PORT_DIPSETTING(      0x0008, "2" )
	PORT_DIPSETTING(      0x0010, "3" )
	PORT_DIPSETTING(      0x0018, "4" )
	PORT_DIPNAME( 0x00e0, 0x0000, DEF_STR( Coin_A ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( 2C_1C ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( 1C_1C ) )
	PORT_DIPSETTING(      0x0040, "2" )
	PORT_DIPSETTING(      0x0060, "3" )
	PORT_DIPSETTING(      0x0080, "4" )
	PORT_DIPSETTING(      0x00a0, "5" )
	PORT_DIPSETTING(      0x00c0, "6" )
	PORT_DIPSETTING(      0x00e0, "7" )

	PORT_START	/* IN4 */
	PORT_DIPNAME( 0x0001, 0x0001, "IN4" )
	PORT_DIPSETTING(      0x0001, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0002, 0x0002, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0002, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0004, 0x0004, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0004, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0008, 0x0008, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0008, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0010, 0x0010, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0010, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0020, 0x0020, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0040, 0x0040, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_SPECIAL )	/* toggles at each read */
INPUT_PORTS_END


/***************************************************************************
    Machine drivers
***************************************************************************/

static NVRAM_HANDLER( gstream )
{
	if (read_or_write)
		mame_fwrite(file, gstream_nvram, sizeof(gstream_nvram));
	else if (file)
		mame_fread(file, gstream_nvram, sizeof(gstream_nvram));
	else
	{
		/* default: the dumped NVRAM (MAME: region "nvram"). MAME copies it
		   byte by byte into its array of dwords, so the file holds them in
		   the order of a little endian host */
		const UINT8 *src = memory_region(REGION_USER3);
		int i;
		for (i = 0; i < 0x2000 / 4; i++)
			gstream_nvram[i] = src[i*4] | (src[i*4+1] << 8) | (src[i*4+2] << 16) | (src[i*4+3] << 24);
	}
}

static MACHINE_INIT( gstream )
{
	gstream_scrollx[0] = gstream_scrollx[1] = gstream_scrollx[2] = 0;
	gstream_scrolly[0] = gstream_scrolly[1] = gstream_scrolly[2] = 0;
	gstream_oki_bank[0] = gstream_oki_bank[1] = 0;
	if (!gstream_is_x2222)
	{
		OKIM6295_set_bank_base(0, 0);
		OKIM6295_set_bank_base(1, 0);
	}
}

static struct OKIM6295interface gstream_okim6295_interface =
{
	2,
	{ 1000000/132, 1000000/132 },	/* 1 MHz?, pin 7 high */
	{ REGION_SOUND1, REGION_SOUND2 },
	{ 100, 100 }
};

static MACHINE_DRIVER_START( gstream )
	MDRV_CPU_ADD_TAG("main", E132XT, 16000000*4)	/* 4x internal multiplier */
	MDRV_CPU_PROGRAM_MAP(gstream_map, 0)
	MDRV_CPU_IO_MAP(gstream_portmap, 0)
	MDRV_CPU_VBLANK_INT(irq0_line_hold,1)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(0)

	MDRV_MACHINE_INIT(gstream)
	MDRV_NVRAM_HANDLER(gstream)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(320, 240)
	MDRV_VISIBLE_AREA(0, 319, 0, 239)
	MDRV_PALETTE_LENGTH(0x1000 + 0x400 + 0x400 + 0x400 + 1)	/* sprites + 3 bg layers, + black */

	MDRV_PALETTE_INIT(gstream)
	MDRV_VIDEO_START(gstream)
	MDRV_VIDEO_UPDATE(gstream)

	/* sound hardware */
	MDRV_SOUND_ADD(OKIM6295, gstream_okim6295_interface)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( x2222 )
	MDRV_CPU_ADD_TAG("main", E132XT, 16000000*4)	/* 4x internal multiplier */
	MDRV_CPU_PROGRAM_MAP(x2222_map, 0)
	MDRV_CPU_IO_MAP(x2222_portmap, 0)
	MDRV_CPU_VBLANK_INT(irq0_line_hold,1)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(0)

	MDRV_MACHINE_INIT(gstream)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(320, 240)
	MDRV_VISIBLE_AREA(0, 319, 0, 239)
	MDRV_PALETTE_LENGTH(0x10000)

	MDRV_PALETTE_INIT(x2222)
	MDRV_VIDEO_START(gstream)
	MDRV_VIDEO_UPDATE(gstream)

	/* sound hardware: the sound ROM was never dumped */
MACHINE_DRIVER_END


/***************************************************************************
    ROMs
***************************************************************************/

ROM_START( gstream )
	ROM_REGION32_BE( 0x400000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x80000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "gs_prg_01.u56", 0x000000, 0x080000, CRC(0d0c6a38) SHA1(a810bfc1c9158cccc37710d0ea7268e26e520cc2) )

	ROM_REGION32_BE( 0x200000, REGION_USER2, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD16_WORD_SWAP( "gs_prg_02.u197", 0x000000, 0x200000, CRC(2f8a6bea) SHA1(c0a32838f4bd8599f09002139f87562db625c1c5) )

	ROM_REGION( 0x1000000, REGION_GFX1, 0 )  /* sprite tiles (16x16x8) */
	ROM_LOAD32_WORD( "gs_gr_07.u107", 0x000000, 0x200000, CRC(84e66fe1) SHA1(73d828714f9ed9baffdc06998f5bf3298396fe9c) )
	ROM_LOAD32_WORD( "gs_gr_11.u108", 0x000002, 0x200000, CRC(946d71d1) SHA1(516bd3f4d7f5bce59f0593ed6565114dbd5a4ef0) )
	ROM_LOAD32_WORD( "gs_gr_08.u109", 0x400000, 0x200000, CRC(abd0d6aa) SHA1(dd294bbdda05697df84247257f735ab51bc26ca3) )
	ROM_LOAD32_WORD( "gs_gr_12.u110", 0x400002, 0x200000, CRC(94b56e4e) SHA1(7c3877f993e575326dbd4c2e5d7570747277b20d) )
	ROM_LOAD32_WORD( "gs_gr_09.u180", 0x800000, 0x200000, CRC(f2c4fd77) SHA1(284c850688e3c0fd292a91a53e24fe3436dc4076) )
	ROM_LOAD32_WORD( "gs_gr_13.u181", 0x800002, 0x200000, CRC(7daaeff0) SHA1(5766d9a3a8c0931305424e0089108ce8df7dfe41) )
	ROM_LOAD32_WORD( "gs_gr_10.u182", 0xc00000, 0x200000, CRC(d696d15d) SHA1(85aaa5cdb35f3a8d3266bb8debec0558c860cb53) )
	ROM_LOAD32_WORD( "gs_gr_14.u183", 0xc00002, 0x200000, CRC(6bd2a1e1) SHA1(aedca91643f14ececc101a7708255ce9b1d70f68) )

	ROM_REGION( 0x400000, REGION_GFX2, 0 )  /* bg tiles (32x32x8) */
	ROM_LOAD( "gs_gr_01.u120", 0x000000, 0x200000, CRC(b82cfab8) SHA1(08f0eaef5c927fb056c6cc9342e39f445aae9062) )
	ROM_LOAD( "gs_gr_02.u121", 0x200000, 0x200000, CRC(37e19cbd) SHA1(490ebb037fce09100ec4bba3f73ecdf101526641) )

	ROM_REGION( 0x400000, REGION_GFX3, 0 )  /* bg tiles (32x32x8) */
	ROM_LOAD( "gs_gr_03.u125", 0x000000, 0x200000, CRC(1a3b2b11) SHA1(a4b1dc1a9709f8f8f2ab2190d7badc246caa540f) )
	ROM_LOAD( "gs_gr_04.u126", 0x200000, 0x200000, CRC(a4e8906c) SHA1(b285d7697cdaa62014cf65d09a19fcbd6a95bb98) )

	ROM_REGION( 0x400000, REGION_GFX4, 0 )  /* bg tiles (32x32x8) */
	ROM_LOAD( "gs_gr_05.u174", 0x000000, 0x200000, CRC(ef283a73) SHA1(8b598facb344eac33138611abc141a2acb375983) )
	ROM_LOAD( "gs_gr_06.u175", 0x200000, 0x200000, CRC(d4e3a2b2) SHA1(4577c007172c718bf7ca55a8ccee5455c281026c) )

	ROM_REGION( 0x100000, REGION_SOUND1, 0 )
	ROM_LOAD( "gs_snd_01.u192", 0x000000, 0x080000, CRC(79b64d3f) SHA1(b2166210d3a3b85b9ace90749a444c881f69d551) )
	ROM_LOAD( "gs_snd_02.u194", 0x080000, 0x080000, CRC(e49ed92c) SHA1(a3d7b3fe93a786a246acf2657d9056398c793078) )

	ROM_REGION( 0x100000, REGION_SOUND2, 0 )
	ROM_LOAD( "gs_snd_03.u191", 0x000000, 0x080000, CRC(2bfff4ac) SHA1(cce1bb3c78b86722c926854c737f9589806012ba) )
	ROM_LOAD( "gs_snd_04.u193", 0x080000, 0x080000, CRC(b259de3b) SHA1(1a64f41d4344fefad5832332f1a7655e23f6b017) )

	ROM_REGION( 0x2000, REGION_USER3, 0 ) /* default NVRAM */
	ROM_LOAD( "gstream.nv", 0x000000, 0x2000, CRC(895d724b) SHA1(97941102f94923220d9beb270939f0ad9a40fe0e) )
ROM_END

ROM_START( x2222 )
	ROM_REGION32_BE( 0x400000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x100000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "test.bin", 0x000000, 0x100000, CRC(6260421e) SHA1(095e955d029e98e024d4ec5c7f93a6d4845a92a0) )	/* final version - but debug enabled, values on screen */

	ROM_REGION32_BE( 0x0200000, REGION_USER4, 0 ) /* other code */
	ROM_LOAD( "test.hye", 0x000000, 0x0112dda, CRC(c1142b2f) SHA1(5807930820a53604013a6ac66e4d4ebe3628e1fc) )	/* the above binary was built from this */

	ROM_REGION( 0x1000000, REGION_USER5, 0 )  /* sprite tiles (16x16x16) */
	ROM_LOAD( "spr11.bin", 0x000000, 0x200000, CRC(1d15b444) SHA1(27ace509a7e4ec2e62453636acf444a861bb85ce) )
	ROM_LOAD( "spr21.bin", 0x200000, 0x1b8b00, CRC(1c392be2) SHA1(775882f588a8bef33a79fa4f25754a47dc82cb30) )
	ROM_LOAD( "spr12.bin", 0x400000, 0x200000, CRC(73225936) SHA1(50507c52b932198659e08d22d3c0a92e7c69e5ba) )
	ROM_LOAD( "spr22.bin", 0x600000, 0x1b8b00, CRC(cf7ebfa1) SHA1(c968dcf768e5598240f5a131414a5607899b4bef) )
	ROM_LOAD( "spr13.bin", 0x800000, 0x200000, CRC(52595c51) SHA1(a161a5f433aa7aa2f7824ea6b9b70d73ca63b62d) )
	ROM_LOAD( "spr23.bin", 0xa00000, 0x1b8b00, CRC(d894461e) SHA1(14dccfa8c762d928eaea0ac4cfff7d1272b69fdd) )
	ROM_LOAD( "spr14.bin", 0xc00000, 0x200000, CRC(f6cd6599) SHA1(170ea7a9a26fd8038df53fb333357766dabbe7c2) )
	ROM_LOAD( "spr24.bin", 0xe00000, 0x1b8b00, CRC(9542cb08) SHA1(d40c1f0b7d3e9deb12284c2f2c2df0ac43cb6cd2) )
	ROM_REGION( 0x400000, REGION_USER6, 0 )  /* bg tiles (32x32x16) */
	ROM_LOAD16_BYTE( "bg31.bin", 0x000000, 0x11ac00, CRC(12e67bc2) SHA1(18618a8931af3b3aeab34fd50424a7ffb3da6458) )
	ROM_LOAD16_BYTE( "bg32.bin", 0x000001, 0x11ac00, CRC(95afa0da) SHA1(e534bc0874329475ce7efa836000fe29fc76c44c) )
	ROM_REGION( 0x400000, REGION_USER7, 0 )  /* bg tiles (32x32x16) */
	ROM_LOAD16_BYTE( "bg21.bin", 0x000000, 0x1c8400, CRC(a10220f8) SHA1(9aa43a8e23cdf55d8623d2694b04971eaced9ba9) )
	ROM_LOAD16_BYTE( "bg22.bin", 0x000001, 0x1c8400, CRC(966f7c1d) SHA1(4699a3014c7e66d0dabd8d7982f43114b71181b7) )
	ROM_REGION( 0x400000, REGION_USER8, 0 )  /* bg tiles (32x32x16) */
	ROM_LOAD16_BYTE( "bg11.bin", 0x000000, 0x1bc800, CRC(68975462) SHA1(7a2458a3d2465b727f4f5bf45685f35eb4885975) )
	ROM_LOAD16_BYTE( "bg12.bin", 0x000001, 0x1bc800, CRC(feef1240) SHA1(9eb123a19ade74d8b3ce4df0b04ca97c03fb9fdc) )
	ROM_REGION( 0x100000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "x2222_sound", 0x000000, 0x080000, NO_DUMP )	/* probably an oki.. is there a sound cpu too? */
ROM_END

ROM_START( x2222o )
	ROM_REGION32_BE( 0x400000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x100000, REGION_USER1, 0 ) /* Hyperstone CPU Code */
	ROM_LOAD( "older.bin", 0x080000, 0x080000, CRC(d12817bc) SHA1(2458f9d9020598a1646dfc848fddd323eebc5120) )

	ROM_REGION32_BE( 0x0200000, REGION_USER4, 0 ) /* other code */
	ROM_LOAD( "older.hye", 0x000000, 0x010892f, CRC(cf3a004e) SHA1(1cba64cfa235b9540f33a5ee0cc02dfd267e00fc) )	/* this corresponds to the older.bin we're using, for reference */

	/* these sprite ROMs have the Boss tiles in the wrong location for the prototype program rom */
	ROM_REGION( 0x1000000, REGION_USER5, 0 )  /* sprite tiles (16x16x16) */
	ROM_LOAD( "spr11.bin", 0x000000, 0x200000, CRC(1d15b444) SHA1(27ace509a7e4ec2e62453636acf444a861bb85ce) BAD_DUMP )
	ROM_LOAD( "spr21.bin", 0x200000, 0x1b8b00, CRC(1c392be2) SHA1(775882f588a8bef33a79fa4f25754a47dc82cb30) BAD_DUMP )
	ROM_LOAD( "spr12.bin", 0x400000, 0x200000, CRC(73225936) SHA1(50507c52b932198659e08d22d3c0a92e7c69e5ba) BAD_DUMP )
	ROM_LOAD( "spr22.bin", 0x600000, 0x1b8b00, CRC(cf7ebfa1) SHA1(c968dcf768e5598240f5a131414a5607899b4bef) BAD_DUMP )
	ROM_LOAD( "spr13.bin", 0x800000, 0x200000, CRC(52595c51) SHA1(a161a5f433aa7aa2f7824ea6b9b70d73ca63b62d) BAD_DUMP )
	ROM_LOAD( "spr23.bin", 0xa00000, 0x1b8b00, CRC(d894461e) SHA1(14dccfa8c762d928eaea0ac4cfff7d1272b69fdd) BAD_DUMP )
	ROM_LOAD( "spr14.bin", 0xc00000, 0x200000, CRC(f6cd6599) SHA1(170ea7a9a26fd8038df53fb333357766dabbe7c2) BAD_DUMP )
	ROM_LOAD( "spr24.bin", 0xe00000, 0x1b8b00, CRC(9542cb08) SHA1(d40c1f0b7d3e9deb12284c2f2c2df0ac43cb6cd2) BAD_DUMP )
	ROM_REGION( 0x400000, REGION_USER6, 0 )  /* bg tiles (32x32x16) */
	ROM_LOAD16_BYTE( "bg31.bin", 0x000000, 0x11ac00, CRC(12e67bc2) SHA1(18618a8931af3b3aeab34fd50424a7ffb3da6458) )
	ROM_LOAD16_BYTE( "bg32.bin", 0x000001, 0x11ac00, CRC(95afa0da) SHA1(e534bc0874329475ce7efa836000fe29fc76c44c) )
	ROM_REGION( 0x400000, REGION_USER7, 0 )  /* bg tiles (32x32x16) */
	ROM_LOAD16_BYTE( "bg21.bin", 0x000000, 0x1c8400, CRC(a10220f8) SHA1(9aa43a8e23cdf55d8623d2694b04971eaced9ba9) )
	ROM_LOAD16_BYTE( "bg22.bin", 0x000001, 0x1c8400, CRC(966f7c1d) SHA1(4699a3014c7e66d0dabd8d7982f43114b71181b7) )
	ROM_REGION( 0x400000, REGION_USER8, 0 )  /* bg tiles (32x32x16) */
	ROM_LOAD16_BYTE( "bg11.bin", 0x000000, 0x1bc800, CRC(68975462) SHA1(7a2458a3d2465b727f4f5bf45685f35eb4885975) )
	ROM_LOAD16_BYTE( "bg12.bin", 0x000001, 0x1bc800, CRC(feef1240) SHA1(9eb123a19ade74d8b3ce4df0b04ca97c03fb9fdc) )
	ROM_REGION( 0x100000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "x2222_sound", 0x000000, 0x080000, NO_DUMP )	/* probably an oki.. is there a sound cpu too? */
ROM_END


/***************************************************************************
    Driver init
***************************************************************************/

static UINT32 gstream_speedup_addr[2], gstream_speedup_pc[2];

/* the idle loops wait for the vblank interrupt (INT1) to set the variable
   (G-Stream: to 2, X2222: to non zero): sleep until the next interrupt
   instead of eating cycles (MAME: eat 50) */
static void gstream_speedup_check(int which, data32_t v)
{
	if (activecpu_get_pc() == gstream_speedup_pc[which])
	{
		int waiting = gstream_is_x2222 ? (v == 0) : (v != 2);
		if (waiting && !(activecpu_get_reg(E132XS_FCR) & (1 << 28)))
			cpu_spinuntil_int();
		else
			activecpu_adjust_icount(-50);
	}
}

static READ32_HANDLER( gstream_speedup0_r )
{
	data32_t v = gstream_workram[gstream_speedup_addr[0] / 4];
	gstream_speedup_check(0, v);
	return v;
}

static READ32_HANDLER( gstream_speedup1_r )
{
	data32_t v = gstream_workram[gstream_speedup_addr[1] / 4];
	gstream_speedup_check(1, v);
	return v;
}

static void gstream_postload(void)
{
	int i;
	if (gstream_is_x2222)
		return;
	for (i = 0; i < 0x1c00; i++)
		gstream_set_color(i);
	OKIM6295_set_bank_base(0, gstream_oki_bank[0] * 0x40000);
	OKIM6295_set_bank_base(1, gstream_oki_bank[1] * 0x40000);
}

static void gstream_init_common(void)
{
	memset(gstream_vram, 0, sizeof(gstream_vram));
	gstream_toggle = 0;

	state_save_register_UINT32("gstream", 0, "vram", gstream_vram, 0x4000 / 4);
	state_save_register_UINT32("gstream", 0, "nvram", gstream_nvram, 0x2000 / 4);
	state_save_register_UINT32("gstream", 0, "scrollx", gstream_scrollx, 3);
	state_save_register_UINT32("gstream", 0, "scrolly", gstream_scrolly, 3);
	state_save_register_INT32 ("gstream", 0, "oki_bank", gstream_oki_bank, 2);
	state_save_register_int   ("gstream", 0, "toggle", &gstream_toggle);
	state_save_register_func_postload(gstream_postload);
}

static DRIVER_INIT( gstream )
{
	int i;

	gstream_is_x2222 = 0;
	memory_set_bankptr(1, memory_region(REGION_USER1));
	memory_set_bankptr(2, memory_region(REGION_USER2));

	for (i = 0; i < 4; i++)
	{
		gstream_gfx[i] = memory_region(REGION_GFX1 + i);
		gstream_gfx_elements[i] = memory_region_length(REGION_GFX1 + i) / (i ? 32 * 32 : 16 * 16);
		gstream_compute_flags(i);
	}

	paletteram32 = auto_malloc(0x7000);
	memset(paletteram32, 0, 0x7000);
	state_save_register_UINT32("gstream", 0, "palette", paletteram32, 0x7000 / 4);

	gstream_speedup_addr[0] = 0xd1ee0;
	gstream_speedup_pc[0] = 0xc0001592;
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0xd1ee0, 0xd1ee3, 0, 0, gstream_speedup0_r);

	gstream_xoffset = 2;
	gstream_init_common();
}

/* the dword stores of MAME, on a little endian host */
static void x2222_rearrange_sprite_data(const UINT8 *rom, UINT16 *dst)
{
	int i;
	for (i = 0; i < 0x200000; i++)
	{
		dst[i*4+0] = rom[(i * 2) + 0x000000] | (rom[(i * 2) + 0x000001] << 8);
		dst[i*4+1] = rom[(i * 2) + 0x400000] | (rom[(i * 2) + 0x400001] << 8);
		dst[i*4+2] = rom[(i * 2) + 0x800000] | (rom[(i * 2) + 0x800001] << 8);
		dst[i*4+3] = rom[(i * 2) + 0xc00000] | (rom[(i * 2) + 0xc00001] << 8);
	}
}

static void x2222_rearrange_tile_data(const UINT8 *rom, UINT16 *dst)
{
	int i;
	for (i = 0; i < 0x80000; i++)
	{
		dst[i*4+0] = rom[(i * 8) + 0] | (rom[(i * 8) + 2] << 8);
		dst[i*4+1] = rom[(i * 8) + 1] | (rom[(i * 8) + 3] << 8);
		dst[i*4+2] = rom[(i * 8) + 4] | (rom[(i * 8) + 6] << 8);
		dst[i*4+3] = rom[(i * 8) + 5] | (rom[(i * 8) + 7] << 8);
	}
}

static DRIVER_INIT( x2222 )
{
	int i;

	gstream_is_x2222 = 1;
	memory_set_bankptr(1, memory_region(REGION_USER1));

	gstream_gfx16[0] = auto_malloc(0x800000 * 2);
	x2222_rearrange_sprite_data(memory_region(REGION_USER5), gstream_gfx16[0]);
	gstream_gfx_elements[0] = 0x800000 / (16 * 16);
	gstream_compute_flags(0);
	for (i = 1; i < 4; i++)
	{
		gstream_gfx16[i] = auto_malloc(0x200000 * 2);
		x2222_rearrange_tile_data(memory_region(REGION_USER6 + i - 1), gstream_gfx16[i]);
		gstream_gfx_elements[i] = 0x200000 / (32 * 32);
		gstream_compute_flags(i);
	}

	x2222_ram40 = auto_malloc(0x400000);
	memset(x2222_ram40, 0, 0x400000);
	memset(gstream_nvram, 0, sizeof(gstream_nvram));
	state_save_register_UINT32("x2222", 0, "ram40", x2222_ram40, 0x400000 / 4);

	gstream_speedup_addr[0] = 0x7ffac;	/* older */
	gstream_speedup_pc[0] = 0x22064;
	gstream_speedup_addr[1] = 0x84e3c;	/* newer */
	gstream_speedup_pc[1] = 0x23f44;
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0x7ffac, 0x7ffaf, 0, 0, gstream_speedup0_r);
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0x84e3c, 0x84e3f, 0, 0, gstream_speedup1_r);

	gstream_xoffset = 0;
	gstream_init_common();
}


/***************************************************************************
    Game drivers
***************************************************************************/

GAME ( 2002, gstream, 0,     gstream, gstream, gstream, ROT270, "Oriental Soft Japan",    "G-Stream G2020" )
GAMEX( 2000, x2222,   0,     x2222,   x2222,   x2222,   ROT270, "Oriental Soft / Promat", "X2222 (final debug?)", GAME_NO_SOUND )
GAMEX( 2000, x2222o,  x2222, x2222,   x2222,   x2222,   ROT270, "Oriental Soft / Promat", "X2222 (5-level prototype)", GAME_IMPERFECT_GRAPHICS | GAME_NO_SOUND )
