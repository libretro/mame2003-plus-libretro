/********************************************************************

 Hyperstone based games, F-E1-16-0xx and similar boards
 (Danbi, F2 System, SemiCom, Omega System, Sun, Unico, Taff System)

 Ported from current MAME (vamphalf.cpp, driver by Angelo Salese,
 Pierpaolo Prazzoli, David Haywood and others).

 CPU:  Hyperstone E1-16T / GMS30C2116 (16-bit bus), E1-32T or E1-32XN
 Sound: YM2151 + OKI6295 (some games have a banked OKI ROM)
 EEPROM 93C46 (16-bit), backup RAM on Final Godori

 Video is a single list of 16x16 8bpp sprites, drawn in 16 bands of
 16 lines, with a 32768 colour xRGB_555 palette.

 Mission Craft, Wivern Wings / Wyvern Wings and Yori Jori Kuk Kuk have a
 QS1000 wavetable chip (with its own 8052) instead of the YM2151/OKI.

 The Eolith (Hidden Catch, Land Breaker, Raccoon World) and dgPIX (X-Files)
 games that were placeholders here have their own drivers (eolith.c, dgpix.c).

*********************************************************************/

#include "driver.h"
#include "cpu/e132xs/e132xs.h"
#include "machine/eeprom.h"
#include "state.h"
#include "cpu/i8051/i8051.h"
#include "sndhrdw/qs1000.h"

static data16_t *vh_wram16;
static data32_t *vh_wram32;
static data16_t *vh_tiles16;
static data32_t *vh_tiles32;
static data16_t vh_palette[0x8000];

static int vh_palshift;
static int vh_flip_bit;
static int vh_flipscreen;
static int vh_last_flip;
static int vh_has_extra_gfx;
static int vh_is_aoh;
static int vh_bus32;

static int vh_okibank[2];
static int vh_okibanks[2];		/* number of 128KB banks in the original OKI ROM, 0 = not banked */

static int semicom_prot_idx;
static int semicom_prot_which;
static int semicom_prot_data[2];

static int finalgdr_backupram_bank;
static UINT8 *finalgdr_backupram;

/* idle loop skipping, as in MAME: two read addresses at most */
static UINT32 vh_speedup_addr[3];
static UINT32 vh_speedup_pc[3];

/***************************************************************************
    Palette
***************************************************************************/

static void vh_set_palette(int entry)
{
	int data = vh_palette[entry];
	int r = (data >> 10) & 0x1f;
	int g = (data >> 5) & 0x1f;
	int b = data & 0x1f;
	palette_set_color(entry, (r << 3) | (r >> 2), (g << 3) | (g >> 2), (b << 3) | (b >> 2));
}

static READ16_HANDLER( vh_palette16_r )
{
	return vh_palette[offset];
}

static WRITE16_HANDLER( vh_palette16_w )
{
	COMBINE_DATA(&vh_palette[offset]);
	vh_set_palette(offset);
}

static READ32_HANDLER( vh_palette32_r )
{
	return (vh_palette[offset * 2] << 16) | vh_palette[offset * 2 + 1];
}

static WRITE32_HANDLER( vh_palette32_w )
{
	data32_t old = (vh_palette[offset * 2] << 16) | vh_palette[offset * 2 + 1];
	COMBINE_DATA(&old);
	vh_palette[offset * 2] = old >> 16;
	vh_palette[offset * 2 + 1] = old & 0xffff;
	vh_set_palette(offset * 2);
	vh_set_palette(offset * 2 + 1);
}

/***************************************************************************
    EEPROM
***************************************************************************/

static void vh_eeprom_lines(int di, int cs, int clk)
{
	EEPROM_write_bit(di);
	EEPROM_set_cs_line(cs ? CLEAR_LINE : ASSERT_LINE);
	EEPROM_set_clock_line(clk ? ASSERT_LINE : CLEAR_LINE);
}

static READ16_HANDLER( eeprom16_r )
{
	if (offset & 1)
		return EEPROM_read_bit();
	return 0;
}

static WRITE16_HANDLER( eeprom16_w )
{
	if (offset & 1)
		vh_eeprom_lines(data & 0x01, data & 0x04, data & 0x02);
}

static READ32_HANDLER( eeprom32_r )
{
	return EEPROM_read_bit();
}

static WRITE32_HANDLER( eeprom32_w )
{
	vh_eeprom_lines(data & 0x01, data & 0x04, data & 0x02);
}

static WRITE32_HANDLER( finalgdr_eeprom_w )
{
	vh_eeprom_lines((data & 0x4000) >> 14, data & 0x1000, data & 0x2000);
}

static NVRAM_HANDLER( vamphalf )
{
	if (read_or_write)
	{
		EEPROM_save(file);
		if (finalgdr_backupram)
			mame_fwrite(file, finalgdr_backupram, 0x80 * 0x100);
	}
	else
	{
		EEPROM_init(&eeprom_interface_93C46);
		if (file)
		{
			EEPROM_load(file);
			if (finalgdr_backupram)
				mame_fread(file, finalgdr_backupram, 0x80 * 0x100);
		}
		else if (memory_region(REGION_USER1))
			EEPROM_set_data(memory_region(REGION_USER1), 0x80);
	}
}

/***************************************************************************
    Flip screen, protection, misc
***************************************************************************/

static WRITE16_HANDLER( flipscreen16_w )
{
	if (offset & 1)
		vh_flipscreen = data & vh_flip_bit;
}

static WRITE16_HANDLER( jmpbreak_flipscreen_w )
{
	if (offset == 0)	/* MAME's handler is 16-bit, mapped on 0xe0000000-0xe0000003 */
		vh_flipscreen = data & 0x8000;
}

static READ32_HANDLER( finalgdr_prot_r )
{
	semicom_prot_idx--;
	return (semicom_prot_data[semicom_prot_which] & (1 << semicom_prot_idx)) ? 0x8000 : 0;
}

static WRITE32_HANDLER( finalgdr_prot_w )
{
	if (data == 0x41c6 || data == 0x446b)
		semicom_prot_which = 0;
	else
		semicom_prot_which = 1;

	semicom_prot_idx = 8;
}

static WRITE32_HANDLER( finalgdr_backupram_bank_w )
{
	finalgdr_backupram_bank = (data & 0xff000000) >> 24;
}

static READ32_HANDLER( finalgdr_backupram_r )
{
	return finalgdr_backupram[(offset + finalgdr_backupram_bank * 0x80) & 0x7fff] << 24;
}

static WRITE32_HANDLER( finalgdr_backupram_w )
{
	finalgdr_backupram[(offset + finalgdr_backupram_bank * 0x80) & 0x7fff] = data >> 24;
}

/***************************************************************************
    Sound
***************************************************************************/

/*
  MAME maps 0x00000-0x1ffff of the OKI space to the start of the ROM and
  0x20000-0x3ffff to a 128KB bank.  The OKI core of this emulator has a
  single 256KB window, so the ROM is rearranged at init into one 256KB
  block per bank (fixed part + bank) and the bank selects the block.
*/
static void vh_banked_oki_init(int chip)
{
	int region = chip ? REGION_SOUND2 : REGION_SOUND1;
	UINT8 *rom = memory_region(region);
	int size = memory_region_length(region) / 2;	/* the ROM region is twice the ROM size */
	int banks = size / 0x20000;
	UINT8 *tmp;
	int i;

	if (size <= 0x40000)
	{
		vh_okibanks[chip] = 0;
		return;
	}

	tmp = malloc(size);
	if (!tmp)
		return;
	memcpy(tmp, rom, size);
	for (i = 0; i < banks; i++)
	{
		memcpy(rom + i * 0x40000, tmp, 0x20000);
		memcpy(rom + i * 0x40000 + 0x20000, tmp + i * 0x20000, 0x20000);
	}
	free(tmp);

	vh_okibanks[chip] = banks;
	vh_okibank[chip] = 0;
	OKIM6295_set_bank_base(chip, 0);
}

static void vh_set_okibank(int chip, int bank)
{
	if (!vh_okibanks[chip])
		return;
	bank %= vh_okibanks[chip];
	vh_okibank[chip] = bank;
	OKIM6295_set_bank_base(chip, bank * 0x40000);
}

/* 16-bit bus: chips on the low byte of the second word of a dword */
static READ16_HANDLER( oki16_r )
{
	if (offset & 1)
		return OKIM6295_status_0_r(0);
	return 0;
}

static WRITE16_HANDLER( oki16_w )
{
	if (offset & 1)
		OKIM6295_data_0_w(0, data & 0xff);
}

static WRITE16_HANDLER( ym_addr16_w )
{
	YM2151_register_port_0_w(0, data & 0xff);
}

static READ16_HANDLER( ym_status16_r )
{
	return YM2151_status_port_0_r(0);
}

static WRITE16_HANDLER( ym_data16_w )
{
	YM2151_data_port_0_w(0, data & 0xff);
}

static READ16_HANDLER( ym_status16_odd_r )
{
	if (offset & 1)
		return YM2151_status_port_0_r(0);
	return 0;
}

static WRITE16_HANDLER( ym_addr16_odd_w )
{
	if (offset & 1)
		YM2151_register_port_0_w(0, data & 0xff);
}

static WRITE16_HANDLER( ym_data16_odd_w )
{
	if (offset & 1)
		YM2151_data_port_0_w(0, data & 0xff);
}

static WRITE16_HANDLER( mrkicker_oki_bank_w )
{
	if (offset & 1)
		vh_set_okibank(0, data & 3);
}

static WRITE16_HANDLER( boonggab_oki_bank_w )
{
	if (offset & 1)
		vh_set_okibank(0, data & 7);
}

/* 32-bit bus: chips on bits 8-15 */
static READ32_HANDLER( ym32_r )
{
	if (offset & 1)
		return YM2151_status_port_0_r(0) << 8;
	return 0xff00;
}

static WRITE32_HANDLER( ym32_w )
{
	if (offset & 1)
		YM2151_data_port_0_w(0, (data >> 8) & 0xff);
	else
		YM2151_register_port_0_w(0, (data >> 8) & 0xff);
}

static READ32_HANDLER( oki32_0_r )
{
	return OKIM6295_status_0_r(0) << 8;
}

static WRITE32_HANDLER( oki32_0_w )
{
	if (!(mem_mask & 0x0000ff00))
		OKIM6295_data_0_w(0, (data >> 8) & 0xff);
}

static READ32_HANDLER( oki32_1_r )
{
	return OKIM6295_status_1_r(0) << 8;
}

static WRITE32_HANDLER( oki32_1_w )
{
	if (!(mem_mask & 0x0000ff00))
		OKIM6295_data_1_w(0, (data >> 8) & 0xff);
}

static WRITE32_HANDLER( finalgdr_oki_bank_w )
{
	vh_set_okibank(0, (data & 0x300) >> 8);
}

static WRITE32_HANDLER( aoh_oki_bank_w )
{
	vh_set_okibank(1, data & 3);
}

/***************************************************************************
    Inputs
***************************************************************************/

static READ16_HANDLER( in0_16_r ) { return readinputport(0); }	/* P1_P2 */
static READ16_HANDLER( in1_16_r ) { return readinputport(1); }	/* SYSTEM */

static READ16_HANDLER( boonggab_in0_r )
{
	static const UINT16 photo_sensors_table[8] = { 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01, 0x00 };
	int res = readinputport(2) & 0x7f;
	int idx = 0;

	switch (res)
	{
		case 0x01: idx = 1; break;
		case 0x02: idx = 2; break;
		case 0x04: idx = 3; break;
		case 0x08: idx = 4; break;
		case 0x10: idx = 5; break;
		case 0x20: idx = 6; break;
		case 0x40: idx = 7; break;
	}

	return (readinputport(0) & ~0x3800) | (photo_sensors_table[idx] << 11);
}

static READ32_HANDLER( in0_32_r ) { return readinputport(0) << 16; }
static READ32_HANDLER( in1_32_r ) { return readinputport(1) << 16; }

static READ32_HANDLER( aoh_in0_r )
{
	return (readinputport(0) << 16) | readinputport(1);
}

static READ32_HANDLER( aoh_in1_r )
{
	return (readinputport(2) << 16) | (readinputport(3) & ~0x10) | (EEPROM_read_bit() << 4);
}

/***************************************************************************
    Idle loop skipping
***************************************************************************/

static int vh_irq_active(void)
{
	return !(activecpu_get_reg(E132XS_FCR) & (1 << 29));	/* INT2 not inhibited */
}

static void vh_speedup_check(int which)
{
	if (activecpu_get_pc() == vh_speedup_pc[which])
	{
		if (vh_irq_active())
			cpu_spinuntil_int();
		else
			activecpu_adjust_icount(-50);
	}
}

static READ16_HANDLER( speedup16_0_r )
{
	vh_speedup_check(0);
	return vh_wram16[vh_speedup_addr[0] / 2];
}

static READ16_HANDLER( speedup16_1_r )
{
	vh_speedup_check(1);
	return vh_wram16[vh_speedup_addr[1] / 2];
}

static READ32_HANDLER( speedup32_0_r )
{
	vh_speedup_check(0);
	return vh_wram32[vh_speedup_addr[0] / 4];
}

static READ32_HANDLER( speedup32_1_r )
{
	vh_speedup_check(1);
	return vh_wram32[vh_speedup_addr[1] / 4];
}

static READ32_HANDLER( speedup32_2_r )
{
	vh_speedup_check(2);
	return vh_wram32[vh_speedup_addr[2] / 4];
}

static READ32_HANDLER( aoh_speedup_r )
{
	UINT32 pc = activecpu_get_pc();
	if (pc == vh_speedup_pc[0] || pc == vh_speedup_pc[1])
		activecpu_adjust_icount(-500);
	return vh_wram32[0x28a09c / 4];
}

static void vh_speedup16(int which, UINT32 addr, UINT32 pc)
{
	vh_speedup_addr[which] = addr;
	vh_speedup_pc[which] = pc;
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, addr, addr + 1, 0, 0, which ? speedup16_1_r : speedup16_0_r);
}

static void vh_speedup32n(int which, UINT32 addr, UINT32 pc)
{
	static const read32_handler h[3] = { speedup32_0_r, speedup32_1_r, speedup32_2_r };
	vh_speedup_addr[which] = addr;
	vh_speedup_pc[which] = pc;
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, addr, addr + 3, 0, 0, h[which]);
}

static void vh_speedup32(UINT32 addr, UINT32 pc)
{
	vh_speedup32n(0, addr, pc);
}

/***************************************************************************
    QS1000 sound (Mission Craft, Wyvern Wings, Yori Jori Kuk Kuk)
***************************************************************************/

static int qs_latch;
static int qs_latch_pending;

static void qs_latch_cb(int data)
{
	qs_latch = data & 0xff;
	qs_latch_pending = 1;
	qs1000_set_irq(1);
}

static void qs_latch_w(int data)
{
	timer_set(TIME_NOW, data & 0xff, qs_latch_cb);
}

static WRITE16_HANDLER( qs_latch16_w )
{
	qs_latch_w(data & 0xff);	/* umask16 0x00ff */
}

static WRITE32_HANDLER( wyvernwg_latch_w )
{
	if (!(mem_mask & 0x000000ff))
		qs_latch_w(data & 0xff);
}

static WRITE32_HANDLER( yorijori_latch_w )
{
	if (!(mem_mask & 0x0000ff00))
		qs_latch_w((data >> 8) & 0xff);
}

static READ8_HANDLER( qs_p1_r )
{
	return qs_latch;
}

static READ8_HANDLER( qs_p0_r )
{
	return 0;
}

static WRITE8_HANDLER( qs_p3_w )
{
	if (!(data & 0x20))
	{
		qs_latch_pending = 0;
		qs1000_set_irq(0);
	}
	qs1000_set_bank(data & 7);
}

static ADDRESS_MAP_START( qs1000_map, ADDRESS_SPACE_PROGRAM, 8 )
	AM_RANGE(0x0000, 0x7fff) AM_READWRITE(MRA8_ROM, MWA8_ROM)
ADDRESS_MAP_END

static ADDRESS_MAP_START( qs1000_portmap, ADDRESS_SPACE_IO, 8 )
	AM_RANGE(I8051_P0, I8051_P0) AM_READ(qs_p0_r)
	AM_RANGE(I8051_P1, I8051_P1) AM_READ(qs_p1_r)
	AM_RANGE(I8051_P2, I8051_P3) AM_READ(qs_p0_r)
	AM_RANGE(I8051_P0, I8051_P2) AM_WRITE(MWA8_NOP)
	AM_RANGE(I8051_P3, I8051_P3) AM_WRITE(qs_p3_w)
ADDRESS_MAP_END

static void vh_qs1000_init(void)
{
	qs_latch = 0;
	qs_latch_pending = 0;
	qs1000_init(1, REGION_CPU2, REGION_SOUND1, 0x8000 - 0x100);
	state_save_register_int("vamphalf", 0, "qs_latch", &qs_latch);
	state_save_register_int("vamphalf", 0, "qs_latch_pending", &qs_latch_pending);
}

/* SemiCom protection of Wyvern Wings */
static READ32_HANDLER( wyvernwg_prot_r )
{
	semicom_prot_idx--;
	return (semicom_prot_data[semicom_prot_which] & (1 << semicom_prot_idx)) >> semicom_prot_idx;
}

static WRITE32_HANDLER( wyvernwg_prot_w )
{
	semicom_prot_which = data & 1;
	semicom_prot_idx = 8;
}

static WRITE32_HANDLER( flipscreen32_w )
{
	vh_flipscreen = data & vh_flip_bit;
}

static WRITE32_HANDLER( yorijori_eeprom_w )
{
	vh_eeprom_lines((data & 0x1000) >> 12, data & 0x4000, data & 0x2000);
}

static READ32_HANDLER( in0_32lo_r ) { return readinputport(0); }
static READ32_HANDLER( in1_32lo_r ) { return readinputport(1); }

/***************************************************************************
    Video
***************************************************************************/

static UINT8 *vh_gfx;
static UINT32 vh_gfx_tiles;

INLINE UINT16 vh_tile(int i)
{
	if (vh_bus32)
		return (i & 1) ? (vh_tiles32[i >> 1] & 0xffff) : (vh_tiles32[i >> 1] >> 16);
	return vh_tiles16[i];
}

#define VH_TILE_TRANSPARENT	0
#define VH_TILE_OPAQUE		1
#define VH_TILE_MIXED		2
static UINT8 *vh_gfx_flags;

static void vh_drawtile(struct mame_bitmap *bitmap, const struct rectangle *clip,
	UINT32 code, int color, int fx, int fy, int sx, int sy)
{
	const UINT8 *src;
	const pen_t *pens = Machine->pens + color * 256;
	int row, col, opaque;
	int x0 = sx, x1 = sx + 15;

	code %= vh_gfx_tiles;
	if (vh_gfx_flags[code] == VH_TILE_TRANSPARENT)
		return;
	opaque = (vh_gfx_flags[code] == VH_TILE_OPAQUE);
	src = vh_gfx + code * 256;

	if (x0 < clip->min_x) x0 = clip->min_x;
	if (x1 > clip->max_x) x1 = clip->max_x;
	if (x0 > x1)
		return;

	for (row = 0; row < 16; row++)
	{
		int dy = sy + row;
		const UINT8 *s;
		UINT16 *dest;

		if (dy < clip->min_y || dy > clip->max_y)
			continue;

		s = src + (fy ? 15 - row : row) * 16;
		dest = (UINT16 *)bitmap->line[dy];

		if (opaque)
		{
			if (fx)
				for (col = x0; col <= x1; col++)
					dest[col] = pens[s[15 - (col - sx)]];
			else
				for (col = x0; col <= x1; col++)
					dest[col] = pens[s[col - sx]];
		}
		else if (fx)
		{
			for (col = x0; col <= x1; col++)
			{
				int p = s[15 - (col - sx)];
				if (p)
					dest[col] = pens[p];
			}
		}
		else
		{
			for (col = x0; col <= x1; col++)
			{
				int p = s[col - sx];
				if (p)
					dest[col] = pens[p];
			}
		}
	}
}

/*
Sprite list:

Offset+0
-------- xxxxxxxx Y offs
-------x -------- Don't draw the sprite (aoh: ------xx -------- Sprite number hi bits)
x------- -------- Flip X                (aoh: -----x-- -------- Flip X)
-x------ -------- Flip Y

Offset+1
xxxxxxxx xxxxxxxx Sprite number

Offset+2
-------- -xxxxxxx Color
or
-xxxxxxx -------- Color

Offset+3
-------x xxxxxxxx X offs
*/
static void vh_draw_sprites(struct mame_bitmap *bitmap, const struct rectangle *cliprect)
{
	struct rectangle clip;
	int y;

	for (y = (cliprect->min_y & ~15); y <= (cliprect->max_y | 15); y += 16)
	{
		int block, cnt;

		clip = *cliprect;
		clip.min_y = y;
		clip.max_y = y + 15;

		if (vh_flipscreen)
			block = (y / 16) * 0x800;
		else
			block = (16 - (y / 16)) * 0x800;

		if (clip.min_y < cliprect->min_y)
			clip.min_y = cliprect->min_y;
		if (clip.max_y > cliprect->max_y)
			clip.max_y = cliprect->max_y;

		for (cnt = 0; cnt < 0x800; cnt += 8)
		{
			int offs = (block + cnt) / 2;
			UINT16 w0 = vh_tile(offs);
			UINT32 code;
			int color, x, sy, fx, fy;

			if (vh_is_aoh)
			{
				code = vh_tile(offs + 1) | ((w0 & 0x300) << 8);
				fx = w0 & 0x400;
				fy = 0;
			}
			else
			{
				if (w0 & 0x0100)
					continue;
				code = vh_tile(offs + 1);
				if (vh_has_extra_gfx)
					code |= (vh_tile(offs + 2) & 0x100) << 8;
				fx = w0 & 0x8000;
				fy = w0 & 0x4000;
			}

			color = (vh_tile(offs + 2) >> vh_palshift) & 0x7f;
			x = vh_tile(offs + 3) & 0x01ff;
			sy = 256 - (w0 & 0x00ff);

			if (vh_flipscreen)
			{
				fx = !fx;
				fy = !fy;
				x = 366 - x;
				sy = 256 - sy;
			}

			vh_drawtile(bitmap, &clip, code, color, fx, fy, x, sy);
		}
	}
}

static VIDEO_START( vamphalf )
{
	vh_gfx = memory_region(REGION_GFX1);
	vh_gfx_tiles = memory_region_length(REGION_GFX1) / 256;

	/* for every tile: fully transparent (skipped), fully opaque or mixed */
	vh_gfx_flags = auto_malloc(vh_gfx_tiles);
	if (!vh_gfx_flags)
		return 1;
	{
		UINT32 t;
		for (t = 0; t < vh_gfx_tiles; t++)
		{
			const UINT8 *p = vh_gfx + t * 256;
			int i, n = 0;
			for (i = 0; i < 256; i++)
				if (p[i])
					n++;
			vh_gfx_flags[t] = (n == 0) ? VH_TILE_TRANSPARENT : (n == 256) ? VH_TILE_OPAQUE : VH_TILE_MIXED;
		}
	}
	vh_flipscreen = 0;
	vh_last_flip = 0;
	return 0;
}

static VIDEO_UPDATE( vamphalf )
{
	/* MAME moves the visible area by 4 lines when the screen is flipped */
	if (!vh_is_aoh && (vh_flipscreen != 0) != vh_last_flip)
	{
		vh_last_flip = (vh_flipscreen != 0);
		if (vh_last_flip)
			set_visible_area(31, 350, 20, 255);
		else
			set_visible_area(31, 350, 16, 251);
	}

	fillbitmap(bitmap, Machine->pens[0], cliprect);
	vh_draw_sprites(bitmap, cliprect);
}

/***************************************************************************
    Memory maps
***************************************************************************/

/* E1-16T / GMS30C2116: 16-bit data bus */

static ADDRESS_MAP_START( common_map, ADDRESS_SPACE_PROGRAM, 16 )
	AM_RANGE(0x00000000, 0x001fffff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&vh_wram16)
	AM_RANGE(0x40000000, 0x4003ffff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&vh_tiles16)
	AM_RANGE(0x80000000, 0x8000ffff) AM_READWRITE(vh_palette16_r, vh_palette16_w)
	AM_RANGE(0xfff00000, 0xffffffff) AM_READWRITE(MRA16_BANK1, MWA16_ROM)
ADDRESS_MAP_END

/* E1-32T: 32-bit data bus */

static ADDRESS_MAP_START( common32_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x001fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&vh_wram32)
	AM_RANGE(0x40000000, 0x4003ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&vh_tiles32)
	AM_RANGE(0x80000000, 0x8000ffff) AM_READWRITE(vh_palette32_r, vh_palette32_w)
	AM_RANGE(0xfff00000, 0xffffffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)
ADDRESS_MAP_END

/* E1-32XN: Age of Heroes */

static ADDRESS_MAP_START( aoh_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x003fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&vh_wram32)
	AM_RANGE(0x40000000, 0x4003ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&vh_tiles32)
	AM_RANGE(0x80000000, 0x8000ffff) AM_READWRITE(vh_palette32_r, vh_palette32_w)
	AM_RANGE(0x80210000, 0x80210003) AM_READ(aoh_in1_r)
	AM_RANGE(0x80220000, 0x80220003) AM_READ(aoh_in0_r)
	AM_RANGE(0xffc00000, 0xffffffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)
ADDRESS_MAP_END

/* Yori Jori Kuk Kuk: 2MB program ROM */

static ADDRESS_MAP_START( yorijori_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x001fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&vh_wram32)
	AM_RANGE(0x40000000, 0x4003ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&vh_tiles32)
	AM_RANGE(0x80000000, 0x8000ffff) AM_READWRITE(vh_palette32_r, vh_palette32_w)
	AM_RANGE(0xffe00000, 0xffffffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)
ADDRESS_MAP_END

/***************************************************************************
    I/O maps (port address = (address >> 11) & 0x7ffc)
***************************************************************************/

static ADDRESS_MAP_START( vamphalf_portmap, ADDRESS_SPACE_IO, 16 )
	AM_RANGE(0x0c0, 0x0c3) AM_READWRITE(oki16_r, oki16_w)
	AM_RANGE(0x140, 0x143) AM_WRITE(ym_addr16_w)
	AM_RANGE(0x144, 0x147) AM_READWRITE(ym_status16_odd_r, ym_data16_odd_w)
	AM_RANGE(0x1c0, 0x1c3) AM_READ(eeprom16_r)
	AM_RANGE(0x240, 0x243) AM_WRITE(flipscreen16_w)
	AM_RANGE(0x600, 0x603) AM_READ(in1_16_r)
	AM_RANGE(0x604, 0x607) AM_READ(in0_16_r)
	AM_RANGE(0x608, 0x60b) AM_WRITE(eeprom16_w)
ADDRESS_MAP_END

static ADDRESS_MAP_START( coolmini_portmap, ADDRESS_SPACE_IO, 16 )
	AM_RANGE(0x200, 0x203) AM_WRITE(flipscreen16_w)
	AM_RANGE(0x300, 0x303) AM_READ(in1_16_r)
	AM_RANGE(0x304, 0x307) AM_READ(in0_16_r)
	AM_RANGE(0x308, 0x30b) AM_WRITE(eeprom16_w)
	AM_RANGE(0x4c0, 0x4c3) AM_READWRITE(oki16_r, oki16_w)
	AM_RANGE(0x540, 0x543) AM_WRITE(ym_addr16_w)
	AM_RANGE(0x544, 0x547) AM_READWRITE(ym_status16_r, ym_data16_w)
	AM_RANGE(0x7c0, 0x7c3) AM_READ(eeprom16_r)
ADDRESS_MAP_END

static ADDRESS_MAP_START( mrkicker_portmap, ADDRESS_SPACE_IO, 16 )
	AM_RANGE(0x000, 0x003) AM_WRITE(mrkicker_oki_bank_w)
	AM_RANGE(0x200, 0x203) AM_WRITE(flipscreen16_w)
	AM_RANGE(0x300, 0x303) AM_READ(in1_16_r)
	AM_RANGE(0x304, 0x307) AM_READ(in0_16_r)
	AM_RANGE(0x308, 0x30b) AM_WRITE(eeprom16_w)
	AM_RANGE(0x4c0, 0x4c3) AM_READWRITE(oki16_r, oki16_w)
	AM_RANGE(0x540, 0x543) AM_WRITE(ym_addr16_w)
	AM_RANGE(0x544, 0x547) AM_READWRITE(ym_status16_r, ym_data16_w)
	AM_RANGE(0x7c0, 0x7c3) AM_READ(eeprom16_r)
ADDRESS_MAP_END

static ADDRESS_MAP_START( suplup_portmap, ADDRESS_SPACE_IO, 16 )
	AM_RANGE(0x020, 0x023) AM_WRITE(eeprom16_w)
	AM_RANGE(0x040, 0x043) AM_READ(in0_16_r)
	AM_RANGE(0x060, 0x063) AM_READ(in1_16_r)
	AM_RANGE(0x080, 0x083) AM_READWRITE(oki16_r, oki16_w)
	AM_RANGE(0x0c0, 0x0c3) AM_WRITE(ym_addr16_w)
	AM_RANGE(0x0c4, 0x0c7) AM_READWRITE(ym_status16_r, ym_data16_w)
	AM_RANGE(0x100, 0x103) AM_READ(eeprom16_r)
ADDRESS_MAP_END

static ADDRESS_MAP_START( jmpbreak_portmap, ADDRESS_SPACE_IO, 16 )
	AM_RANGE(0x0c0, 0x0c3) AM_READWRITE(MRA16_NOP, MWA16_NOP)
	AM_RANGE(0x100, 0x103) AM_WRITE(MWA16_NOP)
	AM_RANGE(0x240, 0x243) AM_READ(in0_16_r)
	AM_RANGE(0x280, 0x283) AM_WRITE(eeprom16_w)
	AM_RANGE(0x2c0, 0x2c3) AM_READ(eeprom16_r)
	AM_RANGE(0x440, 0x443) AM_READWRITE(oki16_r, oki16_w)
	AM_RANGE(0x540, 0x543) AM_READ(in1_16_r)
	AM_RANGE(0x680, 0x683) AM_WRITE(ym_addr16_w)
	AM_RANGE(0x684, 0x687) AM_READWRITE(ym_status16_r, ym_data16_w)
ADDRESS_MAP_END

static ADDRESS_MAP_START( worldadv_portmap, ADDRESS_SPACE_IO, 16 )
	AM_RANGE(0x180, 0x183) AM_WRITE(eeprom16_w)
	AM_RANGE(0x280, 0x283) AM_READ(in0_16_r)
	AM_RANGE(0x340, 0x343) AM_READ(in1_16_r)
	AM_RANGE(0x640, 0x643) AM_READWRITE(oki16_r, oki16_w)
	AM_RANGE(0x700, 0x703) AM_WRITE(ym_addr16_w)
	AM_RANGE(0x704, 0x707) AM_READWRITE(ym_status16_r, ym_data16_w)
	AM_RANGE(0x780, 0x783) AM_READ(eeprom16_r)
ADDRESS_MAP_END

static ADDRESS_MAP_START( solitaire_portmap, ADDRESS_SPACE_IO, 16 )
	AM_RANGE(0x000, 0x003) AM_READ(eeprom16_r)
	AM_RANGE(0x0c0, 0x0c3) AM_READ(in0_16_r)
	AM_RANGE(0x140, 0x143) AM_READWRITE(oki16_r, oki16_w)
	AM_RANGE(0x440, 0x443) AM_READ(in1_16_r)
	AM_RANGE(0x504, 0x50b) AM_WRITE(MWA16_NOP)	/* lamps */
	AM_RANGE(0x580, 0x583) AM_WRITE(ym_addr16_w)
	AM_RANGE(0x584, 0x587) AM_READWRITE(ym_status16_r, ym_data16_w)
	AM_RANGE(0x680, 0x683) AM_WRITE(eeprom16_w)
ADDRESS_MAP_END

static ADDRESS_MAP_START( mrdig_portmap, ADDRESS_SPACE_IO, 16 )
	AM_RANGE(0x080, 0x083) AM_READWRITE(oki16_r, oki16_w)
	AM_RANGE(0x0c0, 0x0c3) AM_WRITE(ym_addr16_w)
	AM_RANGE(0x0c4, 0x0c7) AM_READWRITE(ym_status16_r, ym_data16_w)
	AM_RANGE(0x180, 0x183) AM_READ(eeprom16_r)
	AM_RANGE(0x280, 0x283) AM_READ(in1_16_r)
	AM_RANGE(0x3c0, 0x3c3) AM_WRITE(eeprom16_w)
	AM_RANGE(0x500, 0x503) AM_READ(in0_16_r)
ADDRESS_MAP_END

static ADDRESS_MAP_START( boonggab_portmap, ADDRESS_SPACE_IO, 16 )
	AM_RANGE(0x0c0, 0x0c3) AM_READ(eeprom16_r)
	AM_RANGE(0x200, 0x203) AM_READWRITE(MRA16_NOP, MWA16_NOP)
	AM_RANGE(0x300, 0x303) AM_WRITE(flipscreen16_w)
	AM_RANGE(0x400, 0x403) AM_READ(in1_16_r)
	AM_RANGE(0x404, 0x407) AM_READ(boonggab_in0_r)
	AM_RANGE(0x408, 0x40b) AM_WRITE(eeprom16_w)
	AM_RANGE(0x410, 0x41b) AM_WRITE(MWA16_NOP)	/* prize, lamps */
	AM_RANGE(0x600, 0x603) AM_WRITE(boonggab_oki_bank_w)
	AM_RANGE(0x700, 0x703) AM_READWRITE(oki16_r, oki16_w)
	AM_RANGE(0x740, 0x743) AM_WRITE(ym_addr16_odd_w)
	AM_RANGE(0x744, 0x747) AM_READWRITE(ym_status16_odd_r, ym_data16_odd_w)
ADDRESS_MAP_END

static ADDRESS_MAP_START( misncrft_portmap, ADDRESS_SPACE_IO, 16 )
	AM_RANGE(0x100, 0x103) AM_WRITE(flipscreen16_w)
	AM_RANGE(0x200, 0x203) AM_READ(in0_16_r)
	AM_RANGE(0x240, 0x243) AM_READ(in1_16_r)
	AM_RANGE(0x3c0, 0x3c3) AM_WRITE(eeprom16_w)
	AM_RANGE(0x400, 0x403) AM_WRITE(qs_latch16_w)
	AM_RANGE(0x580, 0x583) AM_READ(eeprom16_r)
ADDRESS_MAP_END

static ADDRESS_MAP_START( wyvernwg_portmap, ADDRESS_SPACE_IO, 32 )
	AM_RANGE(0x1800, 0x1803) AM_READWRITE(wyvernwg_prot_r, wyvernwg_prot_w)
	AM_RANGE(0x2000, 0x2003) AM_WRITE(flipscreen32_w)
	AM_RANGE(0x2800, 0x2803) AM_READ(in0_32lo_r)
	AM_RANGE(0x3000, 0x3003) AM_READ(in1_32lo_r)
	AM_RANGE(0x5400, 0x5403) AM_WRITE(wyvernwg_latch_w)
	AM_RANGE(0x7000, 0x7003) AM_WRITE(eeprom32_w)
	AM_RANGE(0x7c00, 0x7c03) AM_READ(eeprom32_r)
ADDRESS_MAP_END

static ADDRESS_MAP_START( yorijori_portmap, ADDRESS_SPACE_IO, 32 )
	AM_RANGE(0x2400, 0x2403) AM_READ(finalgdr_prot_r)
	AM_RANGE(0x3400, 0x3403) AM_READ(in0_32_r)
	AM_RANGE(0x3800, 0x3803) AM_WRITE(yorijori_latch_w)
	AM_RANGE(0x3c00, 0x3c03) AM_READ(in1_32_r)
	AM_RANGE(0x4400, 0x4403) AM_READ(eeprom32_r)
	AM_RANGE(0x6000, 0x6003) AM_READWRITE(MRA32_NOP, yorijori_eeprom_w)
	AM_RANGE(0x6040, 0x6043) AM_WRITE(finalgdr_prot_w)
ADDRESS_MAP_END

static ADDRESS_MAP_START( finalgdr_portmap, ADDRESS_SPACE_IO, 32 )
	AM_RANGE(0x2400, 0x2403) AM_READ(finalgdr_prot_r)
	AM_RANGE(0x2800, 0x2803) AM_WRITE(finalgdr_backupram_bank_w)
	AM_RANGE(0x2c00, 0x2dff) AM_READWRITE(finalgdr_backupram_r, finalgdr_backupram_w)
	AM_RANGE(0x3000, 0x3007) AM_READWRITE(ym32_r, ym32_w)
	AM_RANGE(0x3400, 0x3403) AM_READWRITE(oki32_0_r, oki32_0_w)
	AM_RANGE(0x3800, 0x3803) AM_READ(in0_32_r)
	AM_RANGE(0x3c00, 0x3c03) AM_READ(in1_32_r)
	AM_RANGE(0x4400, 0x4403) AM_READ(eeprom32_r)
	AM_RANGE(0x6000, 0x6003) AM_READWRITE(MRA32_NOP, finalgdr_eeprom_w)
	AM_RANGE(0x6040, 0x6043) AM_WRITE(finalgdr_prot_w)
	AM_RANGE(0x6060, 0x6063) AM_WRITE(MWA32_NOP)	/* prize */
	AM_RANGE(0x60a0, 0x60a3) AM_WRITE(finalgdr_oki_bank_w)
ADDRESS_MAP_END

static ADDRESS_MAP_START( mrkickera_portmap, ADDRESS_SPACE_IO, 32 )
	AM_RANGE(0x2400, 0x2403) AM_READ(eeprom32_r)
	AM_RANGE(0x4000, 0x4003) AM_READWRITE(MRA32_NOP, finalgdr_eeprom_w)
	AM_RANGE(0x4040, 0x4043) AM_WRITE(finalgdr_prot_w)
	AM_RANGE(0x4084, 0x4087) AM_WRITE(MWA32_NOP)
	AM_RANGE(0x40a0, 0x40a3) AM_WRITE(finalgdr_oki_bank_w)
	AM_RANGE(0x6400, 0x6403) AM_READ(finalgdr_prot_r)
	AM_RANGE(0x7000, 0x7007) AM_READWRITE(ym32_r, ym32_w)
	AM_RANGE(0x7400, 0x7403) AM_READWRITE(oki32_0_r, oki32_0_w)
	AM_RANGE(0x7800, 0x7803) AM_READ(in0_32_r)
	AM_RANGE(0x7c00, 0x7c03) AM_READ(in1_32_r)
ADDRESS_MAP_END

static ADDRESS_MAP_START( aoh_portmap, ADDRESS_SPACE_IO, 32 )
	AM_RANGE(0x0480, 0x0483) AM_WRITE(eeprom32_w)
	AM_RANGE(0x0620, 0x0623) AM_READWRITE(oki32_1_r, oki32_1_w)
	AM_RANGE(0x0640, 0x0647) AM_READWRITE(ym32_r, ym32_w)
	AM_RANGE(0x0660, 0x0663) AM_READWRITE(oki32_0_r, oki32_0_w)
	AM_RANGE(0x0680, 0x0683) AM_WRITE(aoh_oki_bank_w)
ADDRESS_MAP_END

/***************************************************************************
    Input ports
***************************************************************************/

#define VH_SYSTEM_COMMON \
	PORT_START	/* SYSTEM */ \
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 ) \
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_SERVICE1 ) \
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN2 ) \
	PORT_BITX(0x0008, IP_ACTIVE_LOW, IPT_SERVICE, "Test", KEYCODE_F1, IP_JOY_NONE ) \
	PORT_SERVICE_NO_TOGGLE( 0x0010, IP_ACTIVE_LOW ) \
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_UNKNOWN )

INPUT_PORTS_START( common )
	PORT_START	/* P1_P2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER2 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )

	VH_SYSTEM_COMMON
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_UNKNOWN )
INPUT_PORTS_END

/* only the upper 16 bits are used: the handlers shift these ports up */
INPUT_PORTS_START( finalgdr )
	PORT_START	/* P1_P2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER2 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_START2 )

	PORT_START	/* SYSTEM */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x003c, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_SERVICE_NO_TOGGLE( 0x0080, IP_ACTIVE_LOW )
	PORT_BIT( 0xff00, IP_ACTIVE_HIGH, IPT_UNUSED )
INPUT_PORTS_END

/* only the upper 16 bits are used: the handlers shift these ports up */
INPUT_PORTS_START( yorijori )
	PORT_START	/* P1_P2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )	/* also acts as start */
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER2 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )	/* also acts as start */
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )

	PORT_START	/* SYSTEM */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x003c, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_SERVICE_NO_TOGGLE( 0x0080, IP_ACTIVE_LOW )
	PORT_BIT( 0xff00, IP_ACTIVE_HIGH, IPT_UNUSED )
INPUT_PORTS_END

/* aoh: port 0/2 are the upper 16 bits, 1/3 the lower 16 bits */
INPUT_PORTS_START( aoh )
	PORT_START	/* P1_P2 high: player 1 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_UNKNOWN )

	PORT_START	/* P1_P2 low: player 2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER2 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER2 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_UNKNOWN )

	PORT_START	/* SYSTEM high */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x000c, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_SERVICE_NO_TOGGLE( 0x0010, IP_ACTIVE_LOW )
	PORT_BIT( 0xffe0, IP_ACTIVE_LOW, IPT_UNKNOWN )

	PORT_START	/* SYSTEM low, bit 4 = EEPROM */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0x000c, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0010, IP_ACTIVE_HIGH, IPT_SPECIAL )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_BIT( 0xffc0, IP_ACTIVE_LOW, IPT_UNKNOWN )
INPUT_PORTS_END

INPUT_PORTS_START( boonggab )
	PORT_START	/* P1_P2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x00f0, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_SPECIAL )	/* sensor 1 */
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_SPECIAL )	/* sensor 2 */
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_SPECIAL )	/* sensor 3 */
	PORT_BIT( 0x3800, IP_ACTIVE_HIGH, IPT_SPECIAL )	/* photo sensors 1, 2 and 3 (from the PHOTO_SENSORS port) */
	PORT_BIT( 0xc000, IP_ACTIVE_LOW, IPT_UNUSED )

	VH_SYSTEM_COMMON
	PORT_BIT( 0x00c0, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_UNKNOWN )

	PORT_START	/* PHOTO_SENSORS: how hard the target is hit */
	PORT_BITX(0x0001, IP_ACTIVE_HIGH, IPT_BUTTON1 | IPF_PLAYER1, "Hit 5-7 points", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0002, IP_ACTIVE_HIGH, IPT_BUTTON2 | IPF_PLAYER1, "Hit 8-10 points", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0004, IP_ACTIVE_HIGH, IPT_BUTTON3 | IPF_PLAYER1, "Hit 11-13 points", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0008, IP_ACTIVE_HIGH, IPT_BUTTON4 | IPF_PLAYER1, "Hit 14-16 points", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0010, IP_ACTIVE_HIGH, IPT_BUTTON5 | IPF_PLAYER1, "Hit 17-19 points", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0020, IP_ACTIVE_HIGH, IPT_BUTTON6 | IPF_PLAYER1, "Hit 20-22 points", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0040, IP_ACTIVE_HIGH, IPT_BUTTON7 | IPF_PLAYER1, "Hit 23-25 points", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
INPUT_PORTS_END

INPUT_PORTS_START( solitaire )
	PORT_START	/* P1_P2: when there are no more moves, hold "Turn Up Card" and "Register" to end the round */
	PORT_BITX(0x0001, IP_ACTIVE_LOW, IPT_BUTTON1, "Column 1 / 2 Credit Start", KEYCODE_Z, IP_JOY_DEFAULT )
	PORT_BITX(0x0002, IP_ACTIVE_LOW, IPT_BUTTON2, "Column 2 / 3 Credit Start", KEYCODE_X, IP_JOY_DEFAULT )
	PORT_BITX(0x0004, IP_ACTIVE_LOW, IPT_BUTTON3, "Column 3 / 4 Credit Start", KEYCODE_C, IP_JOY_DEFAULT )
	PORT_BITX(0x0008, IP_ACTIVE_LOW, IPT_BUTTON4, "Column 4", KEYCODE_V, IP_JOY_DEFAULT )
	PORT_BITX(0x0010, IP_ACTIVE_LOW, IPT_BUTTON5, "Column 5", KEYCODE_B, IP_JOY_DEFAULT )
	PORT_BITX(0x0020, IP_ACTIVE_LOW, IPT_BUTTON6, "Column 6", KEYCODE_N, IP_JOY_DEFAULT )
	PORT_BITX(0x0040, IP_ACTIVE_LOW, IPT_BUTTON7, "Column 7", KEYCODE_M, IP_JOY_DEFAULT )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BITX(0x0100, IP_ACTIVE_LOW, IPT_BUTTON8, "Turn Up Card", KEYCODE_A, IP_JOY_DEFAULT )
	PORT_BITX(0x0200, IP_ACTIVE_LOW, IPT_BUTTON9, "Select Turned Up Card", KEYCODE_S, IP_JOY_DEFAULT )
	PORT_BITX(0x0400, IP_ACTIVE_LOW, IPT_BUTTON10, "Register", KEYCODE_D, IP_JOY_DEFAULT )
	PORT_BITX(0x0800, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2, "Gift", KEYCODE_F, IP_JOY_DEFAULT )
	PORT_BIT( 0xf000, IP_ACTIVE_LOW, IPT_UNKNOWN )

	VH_SYSTEM_COMMON
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_UNKNOWN )
INPUT_PORTS_END

/***************************************************************************
    Sound interfaces
***************************************************************************/

static struct YM2151interface ym2151_interface_28mhz =
{
	1,
	28000000/8,		/* 3.5 MHz */
	{ YM3012_VOL(100,MIXER_PAN_LEFT,100,MIXER_PAN_RIGHT) },
	{ 0 }
};

static struct YM2151interface ym2151_interface_14mhz =
{
	1,
	14318181/4,		/* 3.579545 MHz */
	{ YM3012_VOL(100,MIXER_PAN_LEFT,100,MIXER_PAN_RIGHT) },
	{ 0 }
};

static struct YM2151interface ym2151_interface_aoh =
{
	1,
	3579545,
	{ YM3012_VOL(100,MIXER_PAN_LEFT,100,MIXER_PAN_RIGHT) },
	{ 0 }
};

static struct OKIM6295interface okim6295_interface_28mhz =
{
	1,
	{ 28000000/16/132 },	/* 1.75 MHz, pin 7 high */
	{ REGION_SOUND1 },
	{ 100 }
};

static struct OKIM6295interface okim6295_interface_14mhz =
{
	1,
	{ 14318181/8/132 },	/* 1.79 MHz, pin 7 high */
	{ REGION_SOUND1 },
	{ 100 }
};

static struct OKIM6295interface okim6295_interface_aoh =
{
	2,
	{ 32000000/8/132, 32000000/32/132 },	/* 4 MHz and 1 MHz, pin 7 high */
	{ REGION_SOUND1, REGION_SOUND2 },
	{ 100, 100 }
};

/***************************************************************************
    Machine drivers
***************************************************************************/

static MACHINE_DRIVER_START( common )
	MDRV_CPU_ADD_TAG("main", E116T, 50000000)	/* 50 MHz */
	MDRV_CPU_PROGRAM_MAP(common_map, 0)
	MDRV_CPU_IO_MAP(vamphalf_portmap, 0)
	MDRV_CPU_VBLANK_INT(irq1_line_hold,1)

	MDRV_FRAMES_PER_SECOND(59)
	MDRV_VBLANK_DURATION(0)

	MDRV_NVRAM_HANDLER(vamphalf)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(512, 256)
	MDRV_VISIBLE_AREA(31, 350, 16, 251)
	MDRV_PALETTE_LENGTH(0x8000)

	MDRV_VIDEO_START(vamphalf)
	MDRV_VIDEO_UPDATE(vamphalf)

	/* sound hardware */
	MDRV_SOUND_ATTRIBUTES(SOUND_SUPPORTS_STEREO)
	MDRV_SOUND_ADD_TAG("ym", YM2151, ym2151_interface_28mhz)
	MDRV_SOUND_ADD_TAG("oki", OKIM6295, okim6295_interface_28mhz)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( vamphalf )
	MDRV_IMPORT_FROM(common)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( coolmini )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_MODIFY("main")
	MDRV_CPU_IO_MAP(coolmini_portmap, 0)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( mrkicker )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_MODIFY("main")
	MDRV_CPU_IO_MAP(mrkicker_portmap, 0)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( suplup )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_MODIFY("main")
	MDRV_CPU_IO_MAP(suplup_portmap, 0)

	/* 14.31818MHz instead of 28MHz */
	MDRV_SOUND_REPLACE("ym", YM2151, ym2151_interface_14mhz)
	MDRV_SOUND_REPLACE("oki", OKIM6295, okim6295_interface_14mhz)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( jmpbreak )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_MODIFY("main")
	MDRV_CPU_IO_MAP(jmpbreak_portmap, 0)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( solitaire )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_MODIFY("main")
	MDRV_CPU_IO_MAP(solitaire_portmap, 0)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( newxpang )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_MODIFY("main")
	MDRV_CPU_IO_MAP(mrdig_portmap, 0)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( worldadv )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_MODIFY("main")
	MDRV_CPU_IO_MAP(worldadv_portmap, 0)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( mrdig )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_REPLACE("main", GMS30C2116, 50000000)	/* 50 MHz */
	MDRV_CPU_IO_MAP(mrdig_portmap, 0)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( boonggab )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_MODIFY("main")
	MDRV_CPU_IO_MAP(boonggab_portmap, 0)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( finalgdr )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_REPLACE("main", E132T, 50000000)	/* 50 MHz */
	MDRV_CPU_PROGRAM_MAP(common32_map, 0)
	MDRV_CPU_IO_MAP(finalgdr_portmap, 0)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( mrkickera )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_REPLACE("main", E132T, 50000000)	/* 50 MHz */
	MDRV_CPU_PROGRAM_MAP(common32_map, 0)
	MDRV_CPU_IO_MAP(mrkickera_portmap, 0)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( sound_qs1000 )
	MDRV_CPU_ADD_TAG("qs1000", I8052, 24000000 / I8051_CLOCK_DIVIDER)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU)
	MDRV_CPU_PROGRAM_MAP(qs1000_map, 0)
	MDRV_CPU_DATA_MAP(qs1000_data_map, 0)
	MDRV_CPU_IO_MAP(qs1000_portmap, 0)

	MDRV_SOUND_REMOVE("ym")
	MDRV_SOUND_REMOVE("oki")
	MDRV_SOUND_ADD(CUSTOM, qs1000_custom_interface)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( misncrft )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_REPLACE("main", GMS30C2116, 50000000)	/* 50 MHz */
	MDRV_CPU_IO_MAP(misncrft_portmap, 0)
	MDRV_IMPORT_FROM(sound_qs1000)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( wyvernwg )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_REPLACE("main", E132T, 50000000)	/* 50 MHz */
	MDRV_CPU_PROGRAM_MAP(common32_map, 0)
	MDRV_CPU_IO_MAP(wyvernwg_portmap, 0)
	MDRV_IMPORT_FROM(sound_qs1000)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( yorijori )
	MDRV_IMPORT_FROM(common)
	MDRV_CPU_REPLACE("main", E132T, 50000000)	/* 50 MHz */
	MDRV_CPU_PROGRAM_MAP(yorijori_map, 0)
	MDRV_CPU_IO_MAP(yorijori_portmap, 0)
	MDRV_CPU_VBLANK_INT(irq2_line_hold,1)
	MDRV_IMPORT_FROM(sound_qs1000)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( aoh )
	MDRV_CPU_ADD_TAG("main", E132XN, 20000000*4)	/* 4x internal multiplier */
	MDRV_CPU_PROGRAM_MAP(aoh_map, 0)
	MDRV_CPU_IO_MAP(aoh_portmap, 0)
	MDRV_CPU_VBLANK_INT(irq1_line_hold,1)

	MDRV_FRAMES_PER_SECOND(59.185)
	MDRV_VBLANK_DURATION(0)

	MDRV_NVRAM_HANDLER(vamphalf)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(512, 512)
	MDRV_VISIBLE_AREA(64, 511-64, 16, 255-16)
	MDRV_PALETTE_LENGTH(0x8000)

	MDRV_VIDEO_START(vamphalf)
	MDRV_VIDEO_UPDATE(vamphalf)

	/* sound hardware */
	MDRV_SOUND_ATTRIBUTES(SOUND_SUPPORTS_STEREO)
	MDRV_SOUND_ADD(YM2151, ym2151_interface_aoh)
	MDRV_SOUND_ADD(OKIM6295, okim6295_interface_aoh)
MACHINE_DRIVER_END

/***************************************************************************
    ROMs
***************************************************************************/

ROM_START( vamphalf )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* 0 - 0x80000 empty */
	ROM_LOAD( "prg.rom1", 0x80000, 0x80000, CRC(9b1fc6c5) SHA1(acf10a50d2119ac893b6cbd494911982a9352350) ) /* at 0x16554: Europe Version 1.1.0908 */

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "eur.roml00", 0x000000, 0x200000, CRC(bdee9a46) SHA1(7e240b07377201afbe0cd0911ccee4ad52a74079) )
	ROM_LOAD32_WORD( "eur.romu00", 0x000002, 0x200000, CRC(fa79e8ea) SHA1(feaba99f0a863bc5d27ad91d206168684976b4c2) )
	ROM_LOAD32_WORD( "eur.roml01", 0x400000, 0x200000, CRC(a7995b06) SHA1(8b789b6a00bc177c3329ee4a31722fc65376b975) )
	ROM_LOAD32_WORD( "eur.romu01", 0x400002, 0x200000, CRC(e269f5fe) SHA1(70f1308f11e147dd20f8bd45b91aefc9fd653da6) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "snd.vrom1", 0x00000, 0x40000, CRC(ee9e371e) SHA1(3ead5333121a77d76e4e40a0e0bf0dbc75f261eb) )
ROM_END

ROM_START( vamphalfr1 )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* 0 - 0x80000 empty */
	ROM_LOAD( "ws1-01201.rom1", 0x80000, 0x80000, CRC(afa75c19) SHA1(5dac104d1b3c026b6fce4d1f9126c048ebb557ef) ) /* at 0x162B8: Europe Version 1.0.0903 */

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "elc.roml01", 0x000000, 0x400000, CRC(19df4056) SHA1(8b05769d8e245f8b25bf92013b98c9d7e5ab4548) ) /* only 2 ROMs, though twice as big as other sets */
	ROM_LOAD32_WORD( "evi.romu01", 0x000002, 0x400000, CRC(f9803923) SHA1(adc1d4fa2c6283bc24829f924b58fbd9d1bacdd2) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "ws1-01202.vrom1", 0x00000, 0x40000, CRC(ee9e371e) SHA1(3ead5333121a77d76e4e40a0e0bf0dbc75f261eb) ) /* same data as other sets */
ROM_END

ROM_START( vamphalfk )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* 0 - 0x80000 empty */
	ROM_LOAD( "prom1", 0x80000, 0x80000, CRC(f05e8e96) SHA1(c860e65c811cbda2dc70300437430fb4239d3e2d) ) /* at 0x1653C: Korean Version 1.1.0908 */

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(cc075484) SHA1(6496d94740457cbfdac3d918dce2e52957341616) )
	ROM_LOAD32_WORD( "romu00", 0x000002, 0x200000, CRC(711c8e20) SHA1(1ef7f500d6f5790f5ae4a8b58f96ee9343ef8d92) )
	ROM_LOAD32_WORD( "roml01", 0x400000, 0x200000, CRC(626c9925) SHA1(c90c72372d145165a8d3588def12e15544c6223b) )
	ROM_LOAD32_WORD( "romu01", 0x400002, 0x200000, CRC(d5be3363) SHA1(dbdd0586909064e015f190087f338f37bbf205d2) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "snd.vrom1", 0x00000, 0x40000, CRC(ee9e371e) SHA1(3ead5333121a77d76e4e40a0e0bf0dbc75f261eb) )
ROM_END

ROM_START( suplup ) /* version 4.0 / 990518 - also has 'Puzzle Bang Bang' title but it can't be selected */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "suplup-rom1.bin", 0x00000, 0x80000, CRC(61fb2dbe) SHA1(21cb8f571b2479de6779b877b656d1ffe5b3516f) )
	ROM_LOAD( "suplup-rom2.bin", 0x80000, 0x80000, CRC(0c176c57) SHA1(f103a1afc528c01cbc18639273ab797fb9afacb1) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "suplup-roml00.bin", 0x000000, 0x200000, CRC(7848e183) SHA1(1db8f0ea8f73f42824423d382b37b4d75fa3e54c) )
	ROM_LOAD32_WORD( "suplup-romu00.bin", 0x000002, 0x200000, CRC(13e3ab7f) SHA1(d5b6b15ca5aef2e2788d2b81e0418062f42bf2f2) )
	ROM_LOAD32_WORD( "suplup-roml01.bin", 0x400000, 0x200000, CRC(15769f55) SHA1(2c13e8da2682ccc7878218aaebe3c3c67d163fd2) )
	ROM_LOAD32_WORD( "suplup-romu01.bin", 0x400002, 0x200000, CRC(6687bc6f) SHA1(cf842dfb2bcdfda0acc0859985bdba91d4a80434) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(34a56987) SHA1(4d8983648a7f0acf43ff4c9c8aa6c8640ee2bbfe) )

	ROM_REGION( 0x80, REGION_USER1, 0 ) /* Default EEPROM */
	ROM_LOAD( "eeprom-suplup.bin", 0x0000, 0x0080, CRC(e60c9883) SHA1(662dd8fb85eb97a8a4d53886198b269a5f6a6268) )
ROM_END

ROM_START( luplup ) /* version 3.0 / 990128 */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "luplup-rom1.v30", 0x00000, 0x80000, CRC(9ea67f87) SHA1(73d16c056a8d64743181069a01559a43fee529a3) )
	ROM_LOAD( "luplup-rom2.v30", 0x80000, 0x80000, CRC(99840155) SHA1(e208f8731c06b634e84fb73e04f6cdbb8b504b94) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "luplup-roml00",   0x000000, 0x200000, CRC(08b2aa75) SHA1(7577b3ab79c54980307a83186dd1500f044c1bc8) )
	ROM_LOAD32_WORD( "luplup-romu00",   0x000002, 0x200000, CRC(b57f4ca5) SHA1(b968c44a0ceb3274e066fa1d057fb6b017bb3fd3) )
	ROM_LOAD32_WORD( "luplup30-roml01", 0x400000, 0x200000, CRC(40e85f94) SHA1(531e67eb4eedf47b0dded52ba2f4942b12cbbe2f) ) /* This one changed between v2.9 & v3.0 */
	ROM_LOAD32_WORD( "luplup30-romu01", 0x400002, 0x200000, CRC(f2645b78) SHA1(b54c3047346c0f40dba0ba23b0d607cc53384edb) ) /* This one changed between v2.9 & v3.0 */

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(34a56987) SHA1(4d8983648a7f0acf43ff4c9c8aa6c8640ee2bbfe) )

	ROM_REGION( 0x400, REGION_USER3, ROMREGION_DISPOSE )
	ROM_LOAD( "gal22v10b.gal1", 0x0000, 0x02e5, NO_DUMP ) /* GAL is read protected */
ROM_END

ROM_START( luplup29 ) /* version 2.9 / 990108 */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "luplup-rom1.v29", 0x00000, 0x80000, CRC(36a8b8c1) SHA1(fed3eb2d83adc1b071a12ce5d49d4cab0ca20cc7) )
	ROM_LOAD( "luplup-rom2.v29", 0x80000, 0x80000, CRC(50dac70f) SHA1(0e313114a988cb633a89508fda17eb09023827a2) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "luplup-roml00", 0x000000, 0x200000, CRC(08b2aa75) SHA1(7577b3ab79c54980307a83186dd1500f044c1bc8) )
	ROM_LOAD32_WORD( "luplup-romu00", 0x000002, 0x200000, CRC(b57f4ca5) SHA1(b968c44a0ceb3274e066fa1d057fb6b017bb3fd3) )
	ROM_LOAD32_WORD( "luplup-roml01", 0x400000, 0x200000, CRC(41c7ca8c) SHA1(55704f9d54f31bbaa044cd9d10ac2d9cb5e8fb70) )
	ROM_LOAD32_WORD( "luplup-romu01", 0x400002, 0x200000, CRC(16746158) SHA1(a5036a7aaa717fde89d62b7ff7a3fded8b7f5cda) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(34a56987) SHA1(4d8983648a7f0acf43ff4c9c8aa6c8640ee2bbfe) )
ROM_END

ROM_START( luplup10 ) /* version 1.05 / 981214 */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "p0_rom1.rom1", 0x00000, 0x80000, CRC(a2684e3c) SHA1(9178ab6e7695cfb5bcdac3f3b8f3ea2a86372018) )
	ROM_LOAD( "p1_rom2.rom2", 0x80000, 0x80000, CRC(1043ce44) SHA1(13a23f35ff2335d837f682761f774a70e298e77a) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00.roml00", 0x000000, 0x200000, CRC(e2eeb61e) SHA1(5261cf29cd7e10d86c0dd4bc640ad9c3db99cec3) )
	ROM_LOAD32_WORD( "romu00.romu00", 0x000002, 0x200000, CRC(9ee855b9) SHA1(a51b268a640b667d88a8ceab562607a811602fff) )
	ROM_LOAD32_WORD( "roml01.roml01", 0x400000, 0x200000, CRC(7182864c) SHA1(48789b20d9b8f41d7c9f5690f4f44bc6f15b8cfe) )
	ROM_LOAD32_WORD( "romu01.romu01", 0x400002, 0x200000, CRC(44f76640) SHA1(6a49ed4d5584ecd0496b9ce19aefd5f4e0126da7) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(34a56987) SHA1(4d8983648a7f0acf43ff4c9c8aa6c8640ee2bbfe) )

	ROM_REGION( 0x400, REGION_USER3, ROMREGION_DISPOSE )
	ROM_LOAD( "gal22v10b.gal1",  0x0000, 0x02e5, CRC(776c5137) SHA1(f6ced83ef803549cc61c14c276f914f267e91ce6) ) /* GAL22V10B at GAL1 */
ROM_END

ROM_START( puzlbang ) /* version 2.9 / 990108 - Korea only, cannot select title, language and limited selection of background choices, EI: censored  */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "pbb-rom1.v29", 0x00000, 0x80000, CRC(eb829586) SHA1(1f8a6af7c51c715724f5a242f4e22f7f6fb1f0ee) )
	ROM_LOAD( "pbb-rom2.v29", 0x80000, 0x80000, CRC(fb84c793) SHA1(a2d27caecdae457d12b48d88d19ce417f69507c6) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "luplup-roml00", 0x000000, 0x200000, CRC(08b2aa75) SHA1(7577b3ab79c54980307a83186dd1500f044c1bc8) )
	ROM_LOAD32_WORD( "luplup-romu00", 0x000002, 0x200000, CRC(b57f4ca5) SHA1(b968c44a0ceb3274e066fa1d057fb6b017bb3fd3) )
	ROM_LOAD32_WORD( "luplup-roml01", 0x400000, 0x200000, CRC(41c7ca8c) SHA1(55704f9d54f31bbaa044cd9d10ac2d9cb5e8fb70) )
	ROM_LOAD32_WORD( "luplup-romu01", 0x400002, 0x200000, CRC(16746158) SHA1(a5036a7aaa717fde89d62b7ff7a3fded8b7f5cda) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(34a56987) SHA1(4d8983648a7f0acf43ff4c9c8aa6c8640ee2bbfe) )
ROM_END

ROM_START( puzlbanga ) /* version 2.8 / 990106 - Korea only, cannot select title, language or change background selection, EI: censored */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "pbb-rom1.v28", 0x00000, 0x80000, CRC(fd21c5ff) SHA1(bc6314bbb2495c140788025153c893d5fd00bdc1) )
	ROM_LOAD( "pbb-rom2.v28", 0x80000, 0x80000, CRC(490ecaeb) SHA1(2b0f25e3d681ddf95b3c65754900c046b5b50b09) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "luplup-roml00", 0x000000, 0x200000, CRC(08b2aa75) SHA1(7577b3ab79c54980307a83186dd1500f044c1bc8) )
	ROM_LOAD32_WORD( "luplup-romu00", 0x000002, 0x200000, CRC(b57f4ca5) SHA1(b968c44a0ceb3274e066fa1d057fb6b017bb3fd3) )
	ROM_LOAD32_WORD( "luplup-roml01", 0x400000, 0x200000, CRC(41c7ca8c) SHA1(55704f9d54f31bbaa044cd9d10ac2d9cb5e8fb70) )
	ROM_LOAD32_WORD( "luplup-romu01", 0x400002, 0x200000, CRC(16746158) SHA1(a5036a7aaa717fde89d62b7ff7a3fded8b7f5cda) )
	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(34a56987) SHA1(4d8983648a7f0acf43ff4c9c8aa6c8640ee2bbfe) )
ROM_END

ROM_START( jmpbreak ) /* Released February 1999 */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "rom1.bin", 0x00000, 0x80000, CRC(7e237f7d) SHA1(042e672be34644311eefc7b998bcdf6a9ea2c28a) )
	ROM_LOAD( "rom2.bin", 0x80000, 0x80000, CRC(c722f7be) SHA1(d8b3c6b5fd0942147e0a61169c3eb6334a3b5a40) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00.bin", 0x000000, 0x200000, CRC(4b99190a) SHA1(30af068f7d9f9f349db5696c19ab53ac33304271) )
	ROM_LOAD32_WORD( "romu00.bin", 0x000002, 0x200000, CRC(e93762f8) SHA1(cc589b59e3ab7aa7092e96a1ff8a9de8a499b257) )
	ROM_LOAD32_WORD( "roml01.bin", 0x400000, 0x200000, CRC(6796a104) SHA1(3f7352cd37f78c1b01f7df45344ee7800db110f9) )
	ROM_LOAD32_WORD( "romu01.bin", 0x400002, 0x200000, CRC(0cc907c8) SHA1(86029eca0870f3b7dd4f1ee8093ccb09077cc00b) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(1b6e3671) SHA1(bd601460387b56c989785ae03d5bb3c6cdb30a50) )
ROM_END

ROM_START( jmpbreaka ) /* PCB has a New Impeuropex sticker, so sold in the Italian market. There also an hand-written IMP 28.04.99 */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 )
	ROM_LOAD( "2.rom1", 0x00000, 0x80000, CRC(553af133) SHA1(e2ae803e8f58426417093cc4b3784dee858f41ef) )
	ROM_LOAD( "3.rom2", 0x80000, 0x80000, CRC(bd0a5eed) SHA1(9aaf83e4dcd4d02fb9b1c3156264c013a6873972) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* these were not dumped for this set */
	ROM_LOAD32_WORD( "roml00.bin", 0x000000, 0x200000, BAD_DUMP CRC(4b99190a) SHA1(30af068f7d9f9f349db5696c19ab53ac33304271) )
	ROM_LOAD32_WORD( "romu00.bin", 0x000002, 0x200000, BAD_DUMP CRC(e93762f8) SHA1(cc589b59e3ab7aa7092e96a1ff8a9de8a499b257) )
	ROM_LOAD32_WORD( "roml01.bin", 0x400000, 0x200000, BAD_DUMP CRC(6796a104) SHA1(3f7352cd37f78c1b01f7df45344ee7800db110f9) )
	ROM_LOAD32_WORD( "romu01.bin", 0x400002, 0x200000, BAD_DUMP CRC(0cc907c8) SHA1(86029eca0870f3b7dd4f1ee8093ccb09077cc00b) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 )
	ROM_LOAD( "1.vrom1", 0x00000, 0x40000, CRC(1b6e3671) SHA1(bd601460387b56c989785ae03d5bb3c6cdb30a50) )

	ROM_REGION( 0x2dd, REGION_USER3, ROMREGION_DISPOSE )
	ROM_LOAD( "palce22v10h.gal1", 0x000, 0x2dd, CRC(0ff86470) SHA1(0cc2bd2958c71d0bb58081a8f88327b09e92e2ea) )
ROM_END

ROM_START( poosho ) /* Released November 1999 - Updated sequel to Jumping Break for Korean market */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "rom1.bin", 0x00000, 0x80000, CRC(2072c120) SHA1(cf066cd277840fdbb7a854a052a80b2fbb582278) )
	ROM_LOAD( "rom2.bin", 0x80000, 0x80000, CRC(80e70d7a) SHA1(cdafce4bfe7370978414a12aaf482e07a1c89ff8) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00.bin", 0x000000, 0x200000, CRC(9efb0673) SHA1(3aeae96e591a415c27942dce90fc64c11287097d) )
	ROM_LOAD32_WORD( "romu00.bin", 0x000002, 0x200000, CRC(fe1d6a02) SHA1(4d451cfc6457f56a98bcec7998713757dbefa2b5) )
	ROM_LOAD32_WORD( "roml01.bin", 0x400000, 0x200000, CRC(05e81ca0) SHA1(22c6b78e3a0f27195142221bd179a4ecac819684) )
	ROM_LOAD32_WORD( "romu01.bin", 0x400002, 0x200000, CRC(fd2d02c7) SHA1(cc4fb765c6083e36a49f32f0d4e77792eb354f44) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(1b6e3671) SHA1(bd601460387b56c989785ae03d5bb3c6cdb30a50) )

	ROM_REGION( 0x400, REGION_USER3, ROMREGION_DISPOSE )
	ROM_LOAD( "gal1.bin",  0x0000, 0x02e5, CRC(90352c93) SHA1(cb72e52313dcd9fc0c8b794a1745d54af76a6129) )
ROM_END

ROM_START( newxpang ) /* Released January 1999 */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* ROM1 empty */
	ROM_LOAD( "rom2.bin", 0x80000, 0x80000, CRC(6d69c799) SHA1(e8c9b8c00056c4d019b44918a2e03e18cf68b833) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00.bin", 0x000000, 0x200000, CRC(4f8253d3) SHA1(0a4d5db879da6412326bff3edc3007402883fb02) )
	ROM_LOAD32_WORD( "romu00.bin", 0x000002, 0x200000, CRC(0ac8f8e4) SHA1(af89b1bb422faa42f5a0980a999803150e7d9f39) )
	ROM_LOAD32_WORD( "roml01.bin", 0x400000, 0x200000, CRC(66e6e05e) SHA1(032fa6155590bea879ce09ce8d08101c9eed8b7b) )
	ROM_LOAD32_WORD( "romu01.bin", 0x400002, 0x200000, CRC(73907b33) SHA1(63320131f9c1c07ab537c98cf5f31a077fb70799) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(0f339d68) SHA1(9dc128aa35d37c84c2caee839f69bd0d090bae8f) )
ROM_END

ROM_START( newxpanga ) /* F-E1-16-002, too, but uses jmpbreak I/O map */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* ROM1 empty */
	ROM_LOAD( "rom2.bin", 0x80000, 0x80000, CRC(325c2c4f) SHA1(8019032cb714d85f182bb15650f9dad4fe89d8f0) ) /* sldh */

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 sprites, not dumped for this set, seem to work fine */
	ROM_LOAD32_WORD( "roml00.bin", 0x000000, 0x200000, BAD_DUMP CRC(4f8253d3) SHA1(0a4d5db879da6412326bff3edc3007402883fb02) )
	ROM_LOAD32_WORD( "romu00.bin", 0x000002, 0x200000, BAD_DUMP CRC(0ac8f8e4) SHA1(af89b1bb422faa42f5a0980a999803150e7d9f39) )
	ROM_LOAD32_WORD( "roml01.bin", 0x400000, 0x200000, BAD_DUMP CRC(66e6e05e) SHA1(032fa6155590bea879ce09ce8d08101c9eed8b7b) )
	ROM_LOAD32_WORD( "romu01.bin", 0x400002, 0x200000, BAD_DUMP CRC(73907b33) SHA1(63320131f9c1c07ab537c98cf5f31a077fb70799) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 )
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(0f339d68) SHA1(9dc128aa35d37c84c2caee839f69bd0d090bae8f) )
ROM_END

ROM_START( worldadv ) /* Developed April 1999 */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "rom1.bin", 0x00000, 0x80000, CRC(1855c235) SHA1(b4f7488365474248be8473c61bd2545e59132e44) )
	ROM_LOAD( "rom2.bin", 0x80000, 0x80000, CRC(671ddbb0) SHA1(07f856ae33105440e08e4ae353952db4df65ad9f) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00.bin", 0x000000, 0x200000, CRC(fe422890) SHA1(98c52f924345718a3b86d49b42b8c6fbba596da7) )
	ROM_LOAD32_WORD( "romu00.bin", 0x000002, 0x200000, CRC(dd1066f5) SHA1(bf10217404eebbddc8bc639e86ca77f935e0b148) )
	ROM_LOAD32_WORD( "roml01.bin", 0x400000, 0x200000, CRC(9ab76649) SHA1(ba4ae12638e1b25e77e7b7d20e6518bf9ce6bd1b) )
	ROM_LOAD32_WORD( "romu01.bin", 0x400002, 0x200000, CRC(62132228) SHA1(7588fa90424ce4e557d1f43d3944cb89e007d63b) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(c87cce3b) SHA1(0b189fee8fb87c8fb06a67ae9d901732b89fbf38) )
ROM_END

ROM_START( mrdig )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "rom1.bin", 0x00000, 0x80000, CRC(5b960320) SHA1(adf5499a39987041fc93e409bdb5fd07dacec4f9) )
	ROM_LOAD( "rom2.bin", 0x80000, 0x80000, CRC(75d48b64) SHA1(c9c492fb9cabafcf0bc05f44bf80ee6df3c21a1b) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00.bin", 0x000000, 0x200000, CRC(f6b161ea) SHA1(c417a4c877ffa2fdf5857ecc9c78ffc0c09dc516) )
	ROM_LOAD32_WORD( "romh00.bin", 0x000002, 0x200000, CRC(5477efed) SHA1(e4991ee1b41d512eaa508351b6a78261dfde5a3d) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(5fd9e1c6) SHA1(fef82ef816af69f31d12fc4634d06d825e8b7416) )
ROM_END

ROM_START( solitaire ) /* Version 2.5 */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* 0 - 0x80000 empty */
	ROM_LOAD( "rom2.bin",               0x080000, 0x080000, CRC(304e4338) SHA1(6b2817d7505c943ca7cdfa9176c9504e30936235) ) /* 27c040 */

	ROM_REGION( 0x800000, REGION_GFX1, 0 )  /* gfx data, all mx29f1610mc */
	ROM_LOAD32_WORD( "romu00.bin", 0x000002, 0x200000, CRC(7fee63ac) SHA1(ef22145da9ce3100c8736e9a77e59da4f984aaba) )
	ROM_LOAD32_WORD( "roml00.bin", 0x000000, 0x200000, CRC(0d973625) SHA1(b482a97732a6117d9c1c7507118e111ac4f7f3f1) )
	ROM_LOAD32_WORD( "romu01.bin", 0x400002, 0x200000, CRC(f3f3f3e5) SHA1(9a0d91351903b70049fbbc76a9ccff1a382ecbfd) )
	ROM_LOAD32_WORD( "roml01.bin", 0x400000, 0x200000, CRC(5bba95b8) SHA1(6d884a694cbbad6768e606afd5b234a07a3b5b50) )

	ROM_REGION( 0x80000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin",              0x000000, 0x040000, CRC(bbbf4ac8) SHA1(b37f945143a9ed7a372a953ef93dbea01c4fcce4) ) /* 27c020 */

	ROM_REGION( 0x2dd, REGION_USER3, ROMREGION_DISPOSE )
	ROM_LOAD( "palce22v10.gal1",        0x000000, 0x0002dd, NO_DUMP ) /* Protected */
ROM_END

ROM_START( coolmini )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "cm-rom1", 0x00000, 0x80000, CRC(9688fa98) SHA1(d5ebeb1407980072f689c3b3a5161263c7082e9a) )
	ROM_LOAD( "cm-rom2", 0x80000, 0x80000, CRC(9d588fef) SHA1(7b6b0ba074c7fa0aecda2b55f411557b015522b6) )

	ROM_REGION( 0x1000000, REGION_GFX1, 0 )  /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(4b141f31) SHA1(cf4885789b0df67d00f9f3659c445248c4e72446) )
	ROM_LOAD32_WORD( "romu00", 0x000002, 0x200000, CRC(9b2fb12a) SHA1(8dce367c4c2cab6e84f586bd8dfea3ea0b6d7225) )
	ROM_LOAD32_WORD( "roml01", 0x400000, 0x200000, CRC(1e3a04bb) SHA1(9eb84b6a0172a8868f440065c30b4519e0c3fe33) )
	ROM_LOAD32_WORD( "romu01", 0x400002, 0x200000, CRC(06dd1a6c) SHA1(8c707d388848bc5826fbfc48c3035fdaf5018515) )
	ROM_LOAD32_WORD( "roml02", 0x800000, 0x200000, CRC(1e8c12cb) SHA1(f57489e81eb1e476939148cfc8d03f3df03b2a84) )
	ROM_LOAD32_WORD( "romu02", 0x800002, 0x200000, CRC(4551d4fc) SHA1(4ec102120ab99e324d9574bfce93837d8334da06) )
	ROM_LOAD32_WORD( "roml03", 0xc00000, 0x200000, CRC(231650bf) SHA1(065f742a37d5476ec6f72f0bd8ba2cfbe626b872) )
	ROM_LOAD32_WORD( "romu03", 0xc00002, 0x200000, CRC(273d5654) SHA1(0ae3d1c4c4862a8642dbebd7c955b29df29c4938) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "cm-vrom1", 0x00000, 0x40000, CRC(fcc28081) SHA1(44031df0ee28ca49df12bcb73c83299fac205e21) )
ROM_END

ROM_START( coolminii )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "cm-rom1.040", 0x00000, 0x80000, CRC(aa94bb86) SHA1(f1d75bf54b75f234cc872779c5b1ff6679778841) )
	ROM_LOAD( "cm-rom2.040", 0x80000, 0x80000, CRC(be7d02c8) SHA1(4897f3c890dd66f94d7a29f7a73c59857e4af218) )

	ROM_REGION( 0x1000000, REGION_GFX1, 0 )  /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00",     0x000000, 0x200000, CRC(4b141f31) SHA1(cf4885789b0df67d00f9f3659c445248c4e72446) )
	ROM_LOAD32_WORD( "romu00",     0x000002, 0x200000, CRC(9b2fb12a) SHA1(8dce367c4c2cab6e84f586bd8dfea3ea0b6d7225) )
	ROM_LOAD32_WORD( "roml01",     0x400000, 0x200000, CRC(1e3a04bb) SHA1(9eb84b6a0172a8868f440065c30b4519e0c3fe33) )
	ROM_LOAD32_WORD( "romu01",     0x400002, 0x200000, CRC(06dd1a6c) SHA1(8c707d388848bc5826fbfc48c3035fdaf5018515) )
	ROM_LOAD32_WORD( "roml02",     0x800000, 0x200000, CRC(1e8c12cb) SHA1(f57489e81eb1e476939148cfc8d03f3df03b2a84) )
	ROM_LOAD32_WORD( "romu02",     0x800002, 0x200000, CRC(4551d4fc) SHA1(4ec102120ab99e324d9574bfce93837d8334da06) )
	ROM_LOAD32_WORD( "roml03.l03", 0xc00000, 0x200000, CRC(30a7fe2f) SHA1(f2c56728fcbe656bf22239763884518b01b3697c) ) /* only these two changed for the Italian version */
	ROM_LOAD32_WORD( "romu03.u03", 0xc00002, 0x200000, CRC(eb7c943d) SHA1(2a3207dea482a71d7cce017c429a2915ae99fdb1) ) /* only these two changed for the Italian version */

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "cm-vrom1", 0x00000, 0x40000, CRC(fcc28081) SHA1(44031df0ee28ca49df12bcb73c83299fac205e21) )
ROM_END

ROM_START( dquizgo2 )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "rom1",         0x00000, 0x080000, CRC(81eef038) SHA1(9c925d1ef261ea85069925ccd1a5aeb939f55d5a) )
	ROM_LOAD( "rom2",         0x80000, 0x080000, CRC(e8789d8a) SHA1(1ee26c26cc7024c5df9d0da630b326021ece9f41) )

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(de811dd7) SHA1(bf31e165440ed2e3cdddd2174521b15afd8b2e69) )
	ROM_LOAD32_WORD( "romu00", 0x000002, 0x200000, CRC(2bdbfc6b) SHA1(8e755574e3c9692bd8f82c7351fe3623a31ec136) )
	ROM_LOAD32_WORD( "roml01", 0x400000, 0x200000, CRC(f574a2a3) SHA1(c6a8aca75bd3a4e4109db5095f3a3edb9b1e6657) )
	ROM_LOAD32_WORD( "romu01", 0x400002, 0x200000, CRC(d05cf02f) SHA1(624316d4ee42c6257bc64747e4260a0d3950f9cd) )
	ROM_LOAD32_WORD( "roml02", 0x800000, 0x200000, CRC(43ca2cff) SHA1(02ad7cce42d917dbefdba2e4e8886fc883b1dc60) )
	ROM_LOAD32_WORD( "romu02", 0x800002, 0x200000, CRC(b8218222) SHA1(1e1aa60e0de9c02b841896512a1163dda280c845) )
	/* roml03 empty */
	/* romu03 empty */

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1", 0x00000, 0x40000, CRC(24d5b55f) SHA1(cb4d3a22440831e37df0a7fe5433bea708d60f31) )
ROM_END

ROM_START( dtfamily )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "rom1",         0x00000, 0x080000, CRC(738636d2) SHA1(ba7906df99764ee7e1f505c319d364c64c605ff0) )
	ROM_LOAD( "rom2",         0x80000, 0x080000, CRC(0953f5e4) SHA1(ee8b3c4f9c9301c9815747eab5435e006ec84ca1) )

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(7e2a7520) SHA1(0ff157fe34ff31cd8636af821fe14c12242d757f) )
	ROM_LOAD32_WORD( "romu00", 0x000002, 0x200000, CRC(c170755f) SHA1(019d24979071f0ab2b3c93a5ec9327e6a0b2afa2) )
	ROM_LOAD32_WORD( "roml01", 0x400000, 0x200000, CRC(3d487ffe) SHA1(c5608423d608922c0e1ac8bdfaa0de062b2c9821) )
	ROM_LOAD32_WORD( "romu01", 0x400002, 0x200000, CRC(716efedb) SHA1(fb468d93817a49173698872c49a289c257f77a92) )
	ROM_LOAD32_WORD( "roml02", 0x800000, 0x200000, CRC(c3dd3c96) SHA1(2707f690b5850685f782fc04a7dbd1d91f443223) )
	ROM_LOAD32_WORD( "romu02", 0x800002, 0x200000, CRC(80830961) SHA1(b318e9e3a4d1d7dca61d7d4c9ee01f605e2b2f4a) )
	/* roml03 empty */
	/* romu03 empty */

	/* $00000-$20000 stays the same in all sound banks, */
	/* the second half of the bank is what gets switched */
	ROM_REGION( 0x100000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1", 0x00000, 0x80000, CRC(4aacaef3) SHA1(c079170dc0ba0b91b1780cd175dc38151d640ff0) )
ROM_END

ROM_START( toyland )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* ROM1 empty */
	ROM_LOAD( "rom2.bin",         0x80000, 0x080000, CRC(e3455002) SHA1(5ad7884f82fb125d70829accec02f238e7d9593c) )

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "roml00.bin", 0x000000, 0x200000, CRC(06f5673d) SHA1(23769015fc9a37d36b0fe4924964650aeca77573) )
	ROM_LOAD32_WORD( "romu00.bin", 0x000002, 0x200000, CRC(8c3db0e4) SHA1(6101ec550ae165338333fb04e0762edee65ca253) )
	ROM_LOAD32_WORD( "roml01.bin", 0x400000, 0x200000, CRC(076a84e1) SHA1(f58cb4cd874e1f3f266a5ccbf8ffb5e0111034d3) )
	ROM_LOAD32_WORD( "romu01.bin", 0x400002, 0x200000, CRC(1bc33d01) SHA1(a2a3e6b473cefe463dbd60bda98cb5a4df2bc81b) )
	/* roml02 empty */
	/* romu02 empty */
	/* roml03 empty */
	/* romu03 empty */

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "vrom1.bin", 0x00000, 0x40000, CRC(d7e6fc5d) SHA1(ab5bca4035299214d98b222320276fbcaedb0898) )

	ROM_REGION( 0x80, REGION_USER1, 0 ) /* Default EEPROM */
	ROM_LOAD( "epr1.ic3", 0x0000, 0x0080, CRC(812f3d87) SHA1(744919ff4b44eaa3c4dcc75a1cc2f231ccbb4a3e) )
ROM_END

ROM_START( wivernwg )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "rom1", 0x000000, 0x080000, CRC(83eb9a36) SHA1(d9c3b2facf42c137abc2923bbaeae300964ca4a0) ) /* ST 27C4000D with no labels */
	ROM_LOAD( "rom2", 0x080000, 0x080000, CRC(5d657055) SHA1(21baa81b80f28aec4a6be9eaf69709958bf2a129) )

	ROM_REGION( 0x80000, REGION_CPU2, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u7",  0x00000, 0x20000, CRC(00a3f705) SHA1(f0a6bafd16bea53d4c05c8cc108983cbd41e5757) ) /* ST 27C1001 with no labels */
	ROM_RELOAD(      0x20000, 0x20000 )
	ROM_RELOAD(      0x40000, 0x20000 )
	ROM_RELOAD(      0x60000, 0x20000 )

	ROM_REGION( 0x1000000, REGION_GFX1, 0 )  /* gfx data */
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(fb3541b6) SHA1(4f569ac7bde92c5febf005ab73f76552421ec223) ) /* MX 29F1610MC-16 flash ROMs with no labels */
	ROM_LOAD32_WORD( "romh00", 0x000002, 0x200000, CRC(516aca48) SHA1(42cf5678eb4c0ee7da2ab0bd66e4e34b2735c75a) )
	ROM_LOAD32_WORD( "roml01", 0x400000, 0x200000, CRC(1c764f95) SHA1(ba6ac1376e837b491bc0269f2a1d10577a3d40cb) )
	ROM_LOAD32_WORD( "romh01", 0x400002, 0x200000, CRC(fee42c63) SHA1(a27b5cbca0defa9be85fee91dde1273f445d3372) )
	ROM_LOAD32_WORD( "roml02", 0x800000, 0x200000, CRC(fc846707) SHA1(deaee15ab71927f644dcf576959e2ceaa55bfd44) )
	ROM_LOAD32_WORD( "romh02", 0x800002, 0x200000, CRC(86141c7d) SHA1(22a82cc7d44d655b03867503a83e81f7c82d6c91) )
	ROM_LOAD32_WORD( "l03",    0xc00000, 0x200000, CRC(85aa8db8) SHA1(8ad067f92ff161683ac962ffc5391504145a3d4a) )
	ROM_LOAD32_WORD( "h03",    0xc00002, 0x200000, CRC(ade8af9f) SHA1(05cdc1b38dec9d8a86302f2de794391fd3e376a5) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* Music data / QDSP samples (SFX) */
	ROM_LOAD( "romsnd.u15a", 0x000000, 0x200000, CRC(fc89eedc) SHA1(2ce28bdb773cfa5b5660e4c0a9ef454cb658f2da) ) /* MX 29F1610MC-16 flash ROM with no label */
	ROM_LOAD( "qs1001a",     0x200000, 0x080000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( wyvernwg )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "rom1.bin", 0x000000, 0x080000, CRC(66bf3a5c) SHA1(037d5e7a6ef6f5b4ac08a9c811498c668a9d2522) ) /* ST 27c4000D with no labels */
	ROM_LOAD( "rom2.bin", 0x080000, 0x080000, CRC(fd9b5911) SHA1(a01e8c6e5a9009024af385268ba3ba90e1ebec50) )

	ROM_REGION( 0x80000, REGION_CPU2, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u7",  0x00000, 0x20000, CRC(00a3f705) SHA1(f0a6bafd16bea53d4c05c8cc108983cbd41e5757) ) /* ST 27C1001 with no labels */
	ROM_RELOAD(      0x20000, 0x20000 )
	ROM_RELOAD(      0x40000, 0x20000 )
	ROM_RELOAD(      0x60000, 0x20000 )

	ROM_REGION( 0x1000000, REGION_GFX1, 0 )  /* gfx data */
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(fb3541b6) SHA1(4f569ac7bde92c5febf005ab73f76552421ec223) ) /* MX 29F1610MC-16 flash ROMs with no labels */
	ROM_LOAD32_WORD( "romh00", 0x000002, 0x200000, CRC(516aca48) SHA1(42cf5678eb4c0ee7da2ab0bd66e4e34b2735c75a) )
	ROM_LOAD32_WORD( "roml01", 0x400000, 0x200000, CRC(1c764f95) SHA1(ba6ac1376e837b491bc0269f2a1d10577a3d40cb) )
	ROM_LOAD32_WORD( "romh01", 0x400002, 0x200000, CRC(fee42c63) SHA1(a27b5cbca0defa9be85fee91dde1273f445d3372) )
	ROM_LOAD32_WORD( "roml02", 0x800000, 0x200000, CRC(fc846707) SHA1(deaee15ab71927f644dcf576959e2ceaa55bfd44) )
	ROM_LOAD32_WORD( "romh02", 0x800002, 0x200000, CRC(86141c7d) SHA1(22a82cc7d44d655b03867503a83e81f7c82d6c91) )
	ROM_LOAD32_WORD( "roml03", 0xc00000, 0x200000, CRC(b10bf37c) SHA1(6af835b1e2573f0bb2c17057e016a7aecc8fcde8) )
	ROM_LOAD32_WORD( "romh03", 0xc00002, 0x200000, CRC(e01c2a92) SHA1(f53c2db92d62f595d473b1835c46d426f0dbe6b3) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* Music data / QDSP samples (SFX) */
	ROM_LOAD( "romsnd.u15a", 0x000000, 0x200000, CRC(fc89eedc) SHA1(2ce28bdb773cfa5b5660e4c0a9ef454cb658f2da) ) /* MX 29F1610MC-16 flash ROM with no label */
	ROM_LOAD( "qs1001a",     0x200000, 0x080000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( wyvernwga )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "rom1.rom", 0x000000, 0x080000, CRC(586881fd) SHA1(d335bbd91def8fa4935eb2375c9b00471a1f40eb) ) /* ST 27c4000D with no labels */
	ROM_LOAD( "rom2.rom", 0x080000, 0x080000, CRC(938049ec) SHA1(cc10944c99ceb388dd4aafc93377c40540861d14) )

	ROM_REGION( 0x80000, REGION_CPU2, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "u7",  0x00000, 0x20000, CRC(00a3f705) SHA1(f0a6bafd16bea53d4c05c8cc108983cbd41e5757) ) /* ST 27C1001 with no labels */
	ROM_RELOAD(      0x20000, 0x20000 )
	ROM_RELOAD(      0x40000, 0x20000 )
	ROM_RELOAD(      0x60000, 0x20000 )

	ROM_REGION( 0x1000000, REGION_GFX1, 0 )  /* gfx data */
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(fb3541b6) SHA1(4f569ac7bde92c5febf005ab73f76552421ec223) ) /* MX 29F1610MC-16 flash ROMs with no labels */
	ROM_LOAD32_WORD( "romh00", 0x000002, 0x200000, CRC(516aca48) SHA1(42cf5678eb4c0ee7da2ab0bd66e4e34b2735c75a) )
	ROM_LOAD32_WORD( "roml01", 0x400000, 0x200000, CRC(1c764f95) SHA1(ba6ac1376e837b491bc0269f2a1d10577a3d40cb) )
	ROM_LOAD32_WORD( "romh01", 0x400002, 0x200000, CRC(fee42c63) SHA1(a27b5cbca0defa9be85fee91dde1273f445d3372) )
	ROM_LOAD32_WORD( "roml02", 0x800000, 0x200000, CRC(fc846707) SHA1(deaee15ab71927f644dcf576959e2ceaa55bfd44) )
	ROM_LOAD32_WORD( "romh02", 0x800002, 0x200000, CRC(86141c7d) SHA1(22a82cc7d44d655b03867503a83e81f7c82d6c91) )
	ROM_LOAD32_WORD( "roml03", 0xc00000, 0x200000, CRC(b10bf37c) SHA1(6af835b1e2573f0bb2c17057e016a7aecc8fcde8) )
	ROM_LOAD32_WORD( "romh03", 0xc00002, 0x200000, CRC(e01c2a92) SHA1(f53c2db92d62f595d473b1835c46d426f0dbe6b3) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* Music data / QDSP samples (SFX) */
	ROM_LOAD( "romsnd.u15a", 0x000000, 0x200000, CRC(fc89eedc) SHA1(2ce28bdb773cfa5b5660e4c0a9ef454cb658f2da) ) /* MX 29F1610MC-16 flash ROM with no label */
	ROM_LOAD( "qs1001a",     0x200000, 0x080000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( misncrft ) /* Version 2.7 */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* 0 - 0x80000 empty */
	ROM_LOAD( "prg-rom2.bin", 0x80000, 0x80000, CRC(04d22da6) SHA1(1c5be430000a31f21204fb756fadf2523a546b8b) )

	ROM_REGION( 0x80000, REGION_CPU2, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "snd-rom2.us1", 0x00000, 0x20000, CRC(8821e5b9) SHA1(4b8df97bc61b48aa16ed411614fcd7ed939cac33) )
	ROM_RELOAD(      0x20000, 0x20000 )
	ROM_RELOAD(      0x40000, 0x20000 )
	ROM_RELOAD(      0x60000, 0x20000 )

	ROM_REGION( 0x800000, REGION_GFX1, 0 )
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(748c5ae5) SHA1(28005f655920e18c82eccf05c0c449dac16ee36e) )
	ROM_LOAD32_WORD( "romh00", 0x000002, 0x200000, CRC(f34ae697) SHA1(2282e3ef2d100f3eea0167b25b66b35a64ddb0f8) )
	ROM_LOAD32_WORD( "roml01", 0x400000, 0x200000, CRC(e37ece7b) SHA1(744361bb73905bc0184e6938be640d3eda4b758d) )
	ROM_LOAD32_WORD( "romh01", 0x400002, 0x200000, CRC(71fe4bc3) SHA1(08110b02707e835bf428d343d5112b153441e255) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 )
	ROM_LOAD( "snd-rom1.u15", 0x000000, 0x80000, CRC(fb381da9) SHA1(2b1a5447ed856ab92e44d000f27a04d981e3ac52) )
	ROM_LOAD( "qs1001a.u17",  0x200000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )

	ROM_REGION( 0x80, REGION_USER1, 0 )
	ROM_LOAD( "93c46-eeprom-misncrft", 0x0000, 0x0080, CRC(83c813eb) SHA1(fe09ea1b4ad959c11fd904e55f7072dc12235491) )
ROM_END

ROM_START( misncrfta ) /* Version 2.4 */
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* 0 - 0x80000 empty */
	ROM_LOAD( "prg-rom2.bin", 0x80000, 0x80000, CRC(059ae8c1) SHA1(2c72fcf560166cb17cd8ad665beae302832d551c) ) /* sldh */

	ROM_REGION( 0x80000, REGION_CPU2, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "snd-rom2.us1", 0x00000, 0x20000, CRC(8821e5b9) SHA1(4b8df97bc61b48aa16ed411614fcd7ed939cac33) )
	ROM_RELOAD(      0x20000, 0x20000 )
	ROM_RELOAD(      0x40000, 0x20000 )
	ROM_RELOAD(      0x60000, 0x20000 )

	ROM_REGION( 0x800000, REGION_GFX1, 0 )
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(748c5ae5) SHA1(28005f655920e18c82eccf05c0c449dac16ee36e) )
	ROM_LOAD32_WORD( "romh00", 0x000002, 0x200000, CRC(f34ae697) SHA1(2282e3ef2d100f3eea0167b25b66b35a64ddb0f8) )
	ROM_LOAD32_WORD( "roml01", 0x400000, 0x200000, CRC(e37ece7b) SHA1(744361bb73905bc0184e6938be640d3eda4b758d) )
	ROM_LOAD32_WORD( "romh01", 0x400002, 0x200000, CRC(71fe4bc3) SHA1(08110b02707e835bf428d343d5112b153441e255) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 )
	ROM_LOAD( "snd-rom1.u15", 0x000000, 0x80000, CRC(fb381da9) SHA1(2b1a5447ed856ab92e44d000f27a04d981e3ac52) )
	ROM_LOAD( "qs1001a.u17",  0x200000, 0x80000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )

	ROM_REGION( 0x80, REGION_USER1, 0 )
	ROM_LOAD( "93c46-eeprom-misncrfta", 0x0000, 0x0080, CRC(9ad27077) SHA1(7f0e98eff9cf6e1b60c19fc1016b888e50b087e0) )
ROM_END

ROM_START( yorijori )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x200000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD( "prg1", 0x000000, 0x200000, CRC(0e04eb40) SHA1(0cec9dc91aaf9cf7c459c7baac200cf0fcfddc18) )

	ROM_REGION( 0x80000, REGION_CPU2, 0 ) /* QDSP (8052) Code */
	ROM_LOAD( "snd5", 0x00000, 0x20000, CRC(79067367) SHA1(a8f0c02dd616ff8c5fb49dea1a116fea2aced19c) )
	ROM_RELOAD(       0x20000, 0x20000 )
	ROM_RELOAD(       0x40000, 0x20000 )
	ROM_RELOAD(       0x60000, 0x20000 )

	ROM_REGION( 0x800000, REGION_GFX1, 0 )
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(9299ce36) SHA1(cd8a9e2619da93e2015704230e8189a6ae52de69) )
	ROM_LOAD32_WORD( "romh00", 0x000002, 0x200000, CRC(16584ff2) SHA1(69dce8c33b246b4327b330233116c1b72a8b7e84) )
	ROM_LOAD32_WORD( "roml01", 0x400000, 0x200000, CRC(b5d1892f) SHA1(20afcd00a506ec0fd1c4fffb2d9c853c8dc61e2e) )
	ROM_LOAD32_WORD( "romh01", 0x400002, 0x200000, CRC(fe0485ef) SHA1(bd1a26aa386803df8e8e137ea5d5a2cdd6ad1197) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 )
	ROM_LOAD( "snd2",         0x000000, 0x200000, CRC(8d9a8795) SHA1(482acb3beafc9baa43284c54ac36086c57098465) )
	ROM_LOAD( "qs1001a.snd3", 0x200000, 0x080000, CRC(d13c6407) SHA1(57b14f97c7d4f9b5d9745d3571a0b7115fbe3176) )
ROM_END

ROM_START( finalgdr ) /* version 2.20.5915, Korea only */
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* rom0 empty */
	ROM_LOAD( "rom1", 0x080000, 0x080000, CRC(45815931) SHA1(80ba7a366994e40a1f520ea18fad82e6b068b279) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 )  /* gfx data */
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(8334459d) SHA1(70ad560dada8aa8ce192e5307bd805744b82fcfe) )
	ROM_LOAD32_WORD( "romh00", 0x000002, 0x200000, CRC(f28578a5) SHA1(a5c7b17aff101f1f4f52657d0567a6c9d12a178d) )
	/* roml01 empty */
	/* romh01 empty */

	/* $00000-$20000 stays the same in all sound banks, */
	/* the second half of the bank is what gets switched */
	ROM_REGION( 0x100000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "u7", 0x000000, 0x080000, CRC(080f61f8) SHA1(df3764b1b07f9fc38685e3706b0f834f62088727) )
ROM_END

ROM_START( mrkickera )
	ROM_REGION32_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* rom0 empty */
	ROM_LOAD( "2-semicom.rom1", 0x080000, 0x080000, CRC(d3da29ca) SHA1(b843c650096a1c6d50f99e354ec0c93eb4406c5b) ) /* SEMICOM-003b PCB */

	ROM_REGION( 0x800000, REGION_GFX1, 0 )  /* gfx data */
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(c677aac3) SHA1(356073a29260e8e6c29dd12b2113b30140c6108c) )
	ROM_LOAD32_WORD( "romh00", 0x000002, 0x200000, CRC(b6337d4a) SHA1(2f46e2933af7fd0f71083900d5e6e4f602ab4c66) )
	/* roml01 empty */
	/* romh01 empty */

	/* $00000-$20000 stays the same in all sound banks, */
	/* the second half of the bank is what gets switched */
	ROM_REGION( 0x100000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "at27c040.u7", 0x000000, 0x080000, CRC(e8141fcd) SHA1(256fd1987030e0a1df0a66a228c1fea996cda686) ) /* Mask ROM */

	ROM_REGION( 0x80, REGION_USER1, 0 ) /* Default EEPROM (it doesn't boot without and the game code crashes) (game also refuses to boot if program attempts to rewrite it, CPU bug or protection?) */
	ROM_LOAD( "eeprom-mrkicker.bin", 0x0000, 0x0080, CRC(87afb8f7) SHA1(444203b793c1d7929fc5916f18b510198719cd38) )
ROM_END

ROM_START( mrkicker )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* rom1 empty */
	ROM_LOAD( "3-semicom.rom2", 0x080000, 0x080000, CRC(3f7fa08b) SHA1(dbffd44d8387e6ed1a4b5ec85ccf64d69a108d88) ) /* F-E1-16-010 PCB */

	ROM_REGION( 0x800000, REGION_GFX1, 0 )  /* gfx data */
	ROM_LOAD32_WORD( "roml00", 0x000000, 0x200000, CRC(c677aac3) SHA1(356073a29260e8e6c29dd12b2113b30140c6108c) )
	ROM_LOAD32_WORD( "romh00", 0x000002, 0x200000, CRC(b6337d4a) SHA1(2f46e2933af7fd0f71083900d5e6e4f602ab4c66) )
	/* roml01 empty */
	/* romh01 empty */
	/* roml02 empty */
	/* romh02 empty */
	/* roml03 empty */
	/* romh03 empty */

	/* $00000-$20000 stays the same in all sound banks, */
	/* the second half of the bank is what gets switched */
	ROM_REGION( 0x100000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "11-semicom.vrom1", 0x000000, 0x080000, CRC(e8141fcd) SHA1(256fd1987030e0a1df0a66a228c1fea996cda686) ) /* same data as above */
ROM_END

ROM_START( aoh )
	ROM_REGION32_BE( 0x400000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION32_BE( 0x400000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	ROM_LOAD16_WORD_SWAP( "rom1", 0x000000, 0x200000, CRC(2e55ff55) SHA1(b2b7605b87ee609dfbc7c21dfae0ef8d847019f0) )
	ROM_LOAD16_WORD_SWAP( "rom2", 0x200000, 0x200000, CRC(50f8a409) SHA1(a8171b7cf59dd01de1e512ab21607b4f330f40b8) )

	ROM_REGION( 0x4000000, REGION_GFX1, 0 ) /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "g05", 0x0000002, 0x800000, CRC(64c8f493) SHA1(d487a74c813abbd0a612f8346eed8a7c3ff3e84e) )
	ROM_LOAD32_WORD( "g09", 0x0000000, 0x800000, CRC(c359febb) SHA1(7955385748e24dd076bc4f954b193a53c0a729c5) )
	ROM_LOAD32_WORD( "g06", 0x1000002, 0x800000, CRC(ffbc9fe5) SHA1(5e0e5cfdf6af23db0733c9fedee9c5f9ccde1109) )
	ROM_LOAD32_WORD( "g10", 0x1000000, 0x800000, CRC(08217573) SHA1(10cecdfc3a1ef835a62325b023d3bca8d0aea67d) )
	ROM_LOAD32_WORD( "g07", 0x2000002, 0x800000, CRC(5cb3c86a) SHA1(2e89f467c1a220f2510977677215e040295c3dd0) )
	ROM_LOAD32_WORD( "g11", 0x2000000, 0x800000, CRC(5f0461b8) SHA1(a0ac37d9a357e69367b8fee68bc358bfea5ecca0) )
	ROM_LOAD32_WORD( "g08", 0x3000002, 0x800000, CRC(1fd08aa0) SHA1(376a91220cd6e63418b04d590b232bb1079a40c7) )
	ROM_LOAD32_WORD( "g12", 0x3000000, 0x800000, CRC(e437b35f) SHA1(411d2926d619fba057476864f0e580f608830522) )

	ROM_REGION( 0x40000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "rom3", 0x00000, 0x40000, CRC(db8cb455) SHA1(6723b4018208d554bd1bf1e0640b72d2f4f47302) )

	/* $00000-$20000 stays the same in all sound banks, */
	/* the second half of the bank is what gets switched */
	ROM_REGION( 0x100000, REGION_SOUND2, 0 ) /* Oki Samples */
	ROM_LOAD( "rom4", 0x00000, 0x80000, CRC(bba47755) SHA1(e6eeb5f64eaa88a74536119b731a76921e79f8ff) )
ROM_END

ROM_START( boonggab )
	ROM_REGION16_BE( 0x200000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x100000, REGION_USER2, ROMREGION_ERASE00 ) /* Hyperstone CPU Code */
	/* rom2 empty */
	/* rom3 empty */
	ROM_LOAD( "2.rom0",       0x80000, 0x80000, CRC(3395541b) SHA1(4e822a52d6070bde232285e7ad8fbe74594bbf28) )
	ROM_LOAD( "1.rom1",       0x00000, 0x80000, CRC(50522da1) SHA1(28f92fc818513d7a4934b9f8e5d39243d720cc80) )

	ROM_REGION( 0x2000000, REGION_GFX1, ROMREGION_ERASE00 )  /* 16x16x8 Sprites */
	ROM_LOAD32_WORD( "boong-ga.roml00", 0x0000000, 0x200000, CRC(18be5f92) SHA1(abccc578e5e9652a7829165b485776671938b9d9) )
	ROM_LOAD32_WORD( "boong-ga.romu00", 0x0000002, 0x200000, CRC(0158ba9e) SHA1(b6cb699f0779b26d578043c42a0ce14a59fd8ac5) )
	ROM_LOAD32_WORD( "boong-ga.roml05", 0x0400000, 0x200000, CRC(76d60553) SHA1(13a47aed2e7213be98e55a938887a3c2fb314fbe) )
	ROM_LOAD32_WORD( "boong-ga.romu05", 0x0400002, 0x200000, CRC(35ee8fb5) SHA1(79bd1775087bfaf7624978cec4e912553ca1f027) )
	ROM_LOAD32_WORD( "boong-ga.roml01", 0x0800000, 0x200000, CRC(636e9d5d) SHA1(d478ec905d6e56e4c46889430d8c32de98e9dc14) )
	ROM_LOAD32_WORD( "boong-ga.romu01", 0x0800002, 0x200000, CRC(b8dcf6b7) SHA1(8ea590f92832e6b6a4c27fb1f2aa18bb000f41e0) )
	ROM_LOAD32_WORD( "boong-ga.roml06", 0x0c00000, 0x200000, CRC(8dc521b7) SHA1(37021bb05a582b80a4883bddf677c1d41e6777d2) )
	ROM_LOAD32_WORD( "boong-ga.romu06", 0x0c00002, 0x200000, CRC(f6b83270) SHA1(7971fdb99987ac701c76958a626b0cb75ba31451) )
	ROM_LOAD32_WORD( "boong-ga.roml02", 0x1000000, 0x200000, CRC(d0661c69) SHA1(94f95df19b448565642db8c5aafb2532c0febc37) )
	ROM_LOAD32_WORD( "boong-ga.romu02", 0x1000002, 0x200000, CRC(eac01eb8) SHA1(c730078d8422d566378d6a4b0deb42d2814f0dab) )
	ROM_LOAD32_WORD( "boong-ga.roml07", 0x1400000, 0x200000, CRC(3301813a) SHA1(61997f07ca516eb77c9d9478b42950fd6fc42ac5) )
	ROM_LOAD32_WORD( "boong-ga.romu07", 0x1400002, 0x200000, CRC(3f1c3682) SHA1(969491b0d3be054ddc199db2ced38c76c8f561ee) )
	ROM_LOAD32_WORD( "boong-ga.roml03", 0x1800000, 0x200000, CRC(4d4260b3) SHA1(11a5d0b472b783094d44a5c931ee1cbe816b2a05) )
	ROM_LOAD32_WORD( "boong-ga.romu03", 0x1800002, 0x200000, CRC(4ba00032) SHA1(de9e0640e80204f4906576b20eeaa17f03694b3f) )
	/* roml08 empty */
	/* romu08 empty */
	/* roml04 empty */
	/* romu04 empty */
	/* roml09 empty */
	/* romu09 empty */

	/* $00000-$20000 stays the same in all sound banks, */
	/* the second half of the bank is what gets switched */
	ROM_REGION( 0x200000, REGION_SOUND1, 0 ) /* Oki Samples */
	ROM_LOAD( "3.vrom1",      0x00000, 0x80000, CRC(0696bfcb) SHA1(bba61f3cae23271215bbbf8214ce3b73459d5da5) )
	ROM_LOAD( "4.vrom2",      0x80000, 0x80000, CRC(305c2b16) SHA1(fa199c4cd4ebb952d934e3863fca8740eeba9294) )
ROM_END

/***************************************************************************
    Driver init
***************************************************************************/

static void vh_postload(void)
{
	int i;
	for (i = 0; i < 0x8000; i++)
		vh_set_palette(i);
	if (vh_okibanks[0])
		OKIM6295_set_bank_base(0, vh_okibank[0] * 0x40000);
	if (vh_okibanks[1])
		OKIM6295_set_bank_base(1, vh_okibank[1] * 0x40000);
}

static void vh_init(int palshift, int flip_bit, int bus32)
{
	memory_set_bankptr(1, memory_region(REGION_USER2));

	vh_palshift = palshift;
	vh_flip_bit = flip_bit;
	vh_bus32 = bus32;
	vh_has_extra_gfx = 0;
	vh_is_aoh = 0;
	vh_flipscreen = 0;
	vh_okibanks[0] = vh_okibanks[1] = 0;
	vh_okibank[0] = vh_okibank[1] = 0;
	vh_speedup_pc[0] = vh_speedup_pc[1] = 0xffffffff;
	semicom_prot_idx = 8;
	semicom_prot_which = 0;
	semicom_prot_data[0] = semicom_prot_data[1] = 0;
	finalgdr_backupram = NULL;
	finalgdr_backupram_bank = 1;
	memset(vh_palette, 0, sizeof(vh_palette));

	state_save_register_int   ("vamphalf", 0, "flipscreen", &vh_flipscreen);
	state_save_register_UINT16("vamphalf", 0, "palette", vh_palette, 0x8000);
	state_save_register_int   ("vamphalf", 0, "okibank0", &vh_okibank[0]);
	state_save_register_int   ("vamphalf", 0, "okibank1", &vh_okibank[1]);
	state_save_register_int   ("vamphalf", 0, "prot_idx", &semicom_prot_idx);
	state_save_register_int   ("vamphalf", 0, "prot_which", &semicom_prot_which);
	state_save_register_func_postload(vh_postload);
}

static void vh_init_backupram(void)
{
	finalgdr_backupram = auto_malloc(0x80 * 0x100);
	memset(finalgdr_backupram, 0, 0x80 * 0x100);
	finalgdr_backupram_bank = 1;
	state_save_register_int  ("vamphalf", 0, "backupram_bank", &finalgdr_backupram_bank);
	state_save_register_UINT8("vamphalf", 0, "backupram", finalgdr_backupram, 0x80 * 0x100);
}

static void vh_install_jmpbreak_flip(void)
{
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0xe0000000, 0xe0000003, 0, 0, jmpbreak_flipscreen_w);
}

static DRIVER_INIT( vamphalf )   { vh_init(0, 0x80, 0); vh_speedup16(0, 0x4a7b8, 0x82ec); }
static DRIVER_INIT( vamphalfr1 ) { vh_init(0, 0x80, 0); vh_speedup16(0, 0x4a468, 0x82ec); }
static DRIVER_INIT( vamphafk )   { vh_init(0, 0x80, 0); vh_speedup16(0, 0x4a648, 0x82ec); }
static DRIVER_INIT( coolmini )   { vh_init(0, 1, 0); vh_speedup16(0, 0xd2df8, 0x75f88); }
static DRIVER_INIT( coolminii )  { vh_init(0, 1, 0); vh_speedup16(0, 0xd30a8, 0x76024); }
static DRIVER_INIT( dquizgo2 )   { vh_init(0, 1, 0); vh_speedup16(0, 0xcdde8, 0xaa630); }
static DRIVER_INIT( toyland )    { vh_init(0, 1, 0); vh_speedup16(0, 0x780d8, 0x130c2); }
static DRIVER_INIT( mrkicker )   { vh_init(0, 1, 0); vh_banked_oki_init(0); vh_speedup16(0, 0x63fc0, 0x41ec6); }
static DRIVER_INIT( dtfamily )   { vh_init(0, 1, 0); vh_banked_oki_init(0); vh_speedup16(0, 0xcc2a8, 0x12fa6); }
static DRIVER_INIT( suplup )     { vh_init(8, 0, 0); vh_speedup16(0, 0x11605c, 0xaf184); }
static DRIVER_INIT( luplup )     { vh_init(8, 0, 0); vh_speedup16(0, 0x115e84, 0xaefac); }
static DRIVER_INIT( luplup29 )   { vh_init(8, 0, 0); vh_speedup16(0, 0x113f08, 0xae6c0); }
static DRIVER_INIT( luplup10 )   { vh_init(8, 0, 0); vh_speedup16(0, 0x113b78, 0xb1128); }
static DRIVER_INIT( puzlbang )   { vh_init(8, 0, 0); vh_speedup16(0, 0x113f14, 0xae6cc); vh_speedup16(1, 0x113ecc, 0xae6cc); }
static DRIVER_INIT( jmpbreak )   { vh_init(0, 0, 0); vh_install_jmpbreak_flip(); vh_speedup16(0, 0x906f4, 0x984a); }
static DRIVER_INIT( jmpbreaka )  { vh_init(0, 0, 0); vh_install_jmpbreak_flip(); vh_speedup16(0, 0xe1dfc, 0x909ac); }
static DRIVER_INIT( mrdig )      { vh_init(0, 0, 0); vh_install_jmpbreak_flip(); vh_speedup16(0, 0xe0768, 0xae38); }
static DRIVER_INIT( poosho )     { vh_init(0, 0, 0); vh_install_jmpbreak_flip(); vh_speedup16(0, 0xc8b58, 0xa8c78); }
static DRIVER_INIT( newxpang )   { vh_init(0, 0, 0); vh_install_jmpbreak_flip(); vh_speedup16(0, 0x61218, 0x8b8e); }
/* not in MAME: the idle loop copies the vblank counter at 0x82ada to 0x82ad8
   and waits for the vblank interrupt to change it */
static READ16_HANDLER( newxpanga_speedup_r )
{
	if (activecpu_get_pc() == 0x86ec && vh_wram16[0x82ad8 / 2] == vh_wram16[0x82ada / 2] && vh_irq_active())
		cpu_spinuntil_int();
	return vh_wram16[0x82ad8 / 2];
}

static DRIVER_INIT( newxpanga )
{
	vh_init(0, 0, 0);
	vh_install_jmpbreak_flip();
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x82ad8, 0x82ad9, 0, 0, newxpanga_speedup_r);
}
static DRIVER_INIT( worldadv )   { vh_init(0, 0, 0); vh_install_jmpbreak_flip(); vh_speedup16(0, 0xc5e78, 0x93ae); }
static DRIVER_INIT( solitaire )  { vh_init(0, 0, 0); vh_speedup16(0, 0x5d1c0, 0x8810); }

static DRIVER_INIT( boonggab )
{
	vh_init(0, 1, 0);
	vh_banked_oki_init(0);
	vh_has_extra_gfx = 1;
	vh_speedup16(0, 0xf1b74, 0x131a6);
}

static DRIVER_INIT( finalgdr )
{
	vh_init(0, 1, 1);
	vh_banked_oki_init(0);
	vh_init_backupram();
	semicom_prot_data[0] = 2;
	semicom_prot_data[1] = 3;
	vh_speedup32(0x5e870, 0x1c20c);
}

static DRIVER_INIT( mrkickera )
{
	vh_init(0, 1, 1);
	vh_banked_oki_init(0);
	semicom_prot_data[0] = 2;
	semicom_prot_data[1] = 3;
	vh_speedup32(0x701a0, 0x46a30);
}

static DRIVER_INIT( misncrft )
{
	vh_init(0, 1, 0);
	vh_qs1000_init();
	vh_speedup16(0, 0x741e8, 0xff5a);
	vh_speedup16(1, 0x72e2c, 0xecd6);
}

static DRIVER_INIT( wyvernwg )
{
	vh_init(0, 1, 1);
	vh_qs1000_init();
	semicom_prot_data[0] = 2;
	semicom_prot_data[1] = 1;
	vh_speedup32n(0, 0xb4cc4, 0x10766);
	vh_speedup32n(1, 0xb56f4, 0x10766);
	vh_speedup32n(2, 0xb74f0, 0x10766);
}

/* not in MAME: the idle loop runs the task list (count at 0x5c3fc) and waits
   for the vblank interrupt (INT3) to change the counter at 0x5c404 from its
   copy at 0x5c400; sleep until then when there are no tasks */
static READ32_HANDLER( yorijori_speedup_r )
{
	if (activecpu_get_pc() == 0x1224c && vh_wram32[0x5c3fc / 4] == 0 &&
		vh_wram32[0x5c400 / 4] == vh_wram32[0x5c404 / 4] &&
		!(activecpu_get_reg(E132XS_FCR) & (1 << 30)))
		cpu_spinuntil_int();
	return vh_wram32[0x5c400 / 4];
}

static DRIVER_INIT( yorijori )
{
	UINT8 *romx = memory_region(REGION_USER2);

	vh_init(0, 1, 1);
	vh_qs1000_init();
	semicom_prot_data[0] = 2;
	semicom_prot_data[1] = 3;

	/* prevent code dying after a trap 33 by patching it out (as in MAME) */
	romx[BYTE4_XOR_BE(0x8ff0)] = 3;
	romx[BYTE4_XOR_BE(0x8ff1)] = 0;

	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0x5c400, 0x5c403, 0, 0, yorijori_speedup_r);
}

static DRIVER_INIT( aoh )
{
	vh_init(0, 0, 1);
	vh_is_aoh = 1;
	vh_banked_oki_init(1);
	vh_speedup_pc[0] = 0xb994;
	vh_speedup_pc[1] = 0xba40;
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0x28a09c, 0x28a09f, 0, 0, aoh_speedup_r);
}

/***************************************************************************
    Game drivers
***************************************************************************/

/*    YEAR  NAME        PARENT    MACHINE    INPUT      INIT        MONITOR COMPANY                          FULLNAME                                                           FLAGS */
GAME( 1999, coolmini,   0,        coolmini,  common,    coolmini,   ROT0,   "SemiCom",                       "Cool Minigame Collection" )
GAME( 1999, coolminii,  coolmini, coolmini,  common,    coolminii,  ROT0,   "SemiCom",                       "Cool Minigame Collection (Italy)" )
GAME( 1999, jmpbreak,   0,        jmpbreak,  common,    jmpbreak,   ROT0,   "F2 System",                     "Jumping Break (set 1)" )
GAME( 1999, jmpbreaka,  jmpbreak, jmpbreak,  common,    jmpbreaka,  ROT0,   "F2 System",                     "Jumping Break (set 2)" )
GAME( 1999, poosho,     0,        jmpbreak,  common,    poosho,     ROT0,   "F2 System",                     "Poosho Poosho" )
GAME( 1999, newxpang,   0,        newxpang,  common,    newxpang,   ROT0,   "F2 System",                     "New Cross Pang (set 1)" )
GAME( 1999, newxpanga,  newxpang, jmpbreak,  common,    newxpanga,  ROT0,   "F2 System",                     "New Cross Pang (set 2)" )
GAMEX(1999, worldadv,   0,        worldadv,  common,    worldadv,   ROT0,   "Logic / F2 System",             "World Adventure", GAME_NOT_WORKING ) /* stalls for several seconds at a time after running for a while (as in MAME) */
GAME( 1999, solitaire,  0,        solitaire, solitaire, solitaire,  ROT0,   "F2 System",                     "Solitaire (version 2.5)" )
GAME( 1999, suplup,     0,        suplup,    common,    suplup,     ROT0,   "Omega System",                  "Super Lup Lup Puzzle / Zhuan Zhuan Puzzle (version 4.0 / 990518)" )
GAME( 1999, luplup,     suplup,   suplup,    common,    luplup,     ROT0,   "Omega System",                  "Lup Lup Puzzle / Zhuan Zhuan Puzzle (version 3.0 / 990128)" )
GAME( 1999, luplup29,   suplup,   suplup,    common,    luplup29,   ROT0,   "Omega System",                  "Lup Lup Puzzle / Zhuan Zhuan Puzzle (version 2.9 / 990108)" )
GAME( 1999, luplup10,   suplup,   suplup,    common,    luplup10,   ROT0,   "Omega System (Adko license)",   "Lup Lup Puzzle / Zhuan Zhuan Puzzle (version 1.05 / 981214)" )
GAME( 1999, puzlbang,   suplup,   suplup,    common,    puzlbang,   ROT0,   "Omega System",                  "Puzzle Bang Bang (Korea, version 2.9 / 990108)" )
GAME( 1999, puzlbanga,  suplup,   suplup,    common,    puzlbang,   ROT0,   "Omega System",                  "Puzzle Bang Bang (Korea, version 2.8 / 990106)" )
GAME( 1999, vamphalf,   0,        vamphalf,  common,    vamphalf,   ROT0,   "Danbi / F2 System",             "Vamf x1/2 (Europe, version 1.1.0908)" )
GAME( 1999, vamphalfr1, vamphalf, vamphalf,  common,    vamphalfr1, ROT0,   "Danbi / F2 System",             "Vamf x1/2 (Europe, version 1.0.0903)" )
GAME( 1999, vamphalfk,  vamphalf, vamphalf,  common,    vamphafk,   ROT0,   "Danbi / F2 System",             "Vamp x1/2 (Korea, version 1.1.0908)" )
GAME( 2000, dquizgo2,   0,        coolmini,  common,    dquizgo2,   ROT0,   "SemiCom",                       "Date Quiz Go Go Episode 2" )
GAMEX(2000, misncrft,   0,        misncrft,  common,    misncrft,   ROT90,  "Sun",                           "Mission Craft (version 2.7)", GAME_NOT_WORKING ) /* stalls for several seconds at a time after a while (as in MAME) */
GAMEX(2000, misncrfta,  misncrft, misncrft,  common,    misncrft,   ROT90,  "Sun",                           "Mission Craft (version 2.4)", GAME_NOT_WORKING )
GAME( 2000, mrdig,      0,        mrdig,     common,    mrdig,      ROT0,   "Sun",                           "Mr. Dig" )
GAME( 2001, dtfamily,   0,        mrkicker,  common,    dtfamily,   ROT0,   "SemiCom",                       "Diet Family" )
GAME( 2001, finalgdr,   0,        finalgdr,  finalgdr,  finalgdr,   ROT0,   "SemiCom",                       "Final Godori (Korea, version 2.20.5915)" )
GAME( 2001, mrkicker,   0,        mrkicker,  common,    mrkicker,   ROT0,   "SemiCom",                       "Mr. Kicker (F-E1-16-010 PCB)" )
GAMEX(2001, mrkickera,  mrkicker, mrkickera, finalgdr,  mrkickera,  ROT0,   "SemiCom",                       "Mr. Kicker (SEMICOM-003b PCB)", GAME_NOT_WORKING ) /* corrupts its EEPROM and then won't boot (as in MAME) */
GAME( 2001, toyland,    0,        coolmini,  common,    toyland,    ROT0,   "SemiCom",                       "Toy Land Adventure" )
GAMEX(2001, wivernwg,   0,        wyvernwg,  common,    wyvernwg,   ROT270, "SemiCom",                       "Wivern Wings", GAME_UNEMULATED_PROTECTION ) /* protection error after a number of plays / coins? (as in MAME) */
GAMEX(2001, wyvernwg,   wivernwg, wyvernwg,  common,    wyvernwg,   ROT270, "SemiCom (Game Vision license)", "Wyvern Wings (set 1)", GAME_UNEMULATED_PROTECTION )
GAMEX(2001, wyvernwga,  wivernwg, wyvernwg,  common,    wyvernwg,   ROT270, "SemiCom (Game Vision license)", "Wyvern Wings (set 2)", GAME_UNEMULATED_PROTECTION )
GAME( 2001, aoh,        0,        aoh,       aoh,       aoh,        ROT0,   "Unico",                         "Age Of Heroes - Silkroad 2 (v0.63 - 2001/02/07)" )
GAME( 2001, boonggab,   0,        boonggab,  boonggab,  boonggab,   ROT270, "Taff System",                   "Boong-Ga Boong-Ga (Spank'em!)" )

GAMEX(2002, yorijori,   0,        yorijori,  yorijori,  yorijori,   ROT0,   "Golden Bell Entertainment",     "Yori Jori Kuk Kuk", GAME_NOT_WORKING | GAME_IMPERFECT_SOUND ) /* ROM patch needed to boot (as in MAME) */
