/*
    Gals Panic 3
    (c) Kaneko 1995

    Driver by David Haywood, early progress by Sebastien Volpe,
    ported to MAME 2003-Plus from current MAME (kaneko/galpani3.cpp,
    kaneko_grap2.cpp, kaneko_toybox.cpp).

    68000 + YMZ280B
    Sprites: the Super Kaneko Nova sprite chip (CG24173 / CG24143),
             drawn with the suprnova sprite code
    Backgrounds: 3 x GRAP2, each a 512x512 8bpp framebuffer filled by an
                 RLE blitter from the background ROMs, with its own palette
    Priority / mask layer: a 512x512 buffer written by the 68000
    MCU: TBSOP01 "ToyBox" (NEC uPD78324), simulated (EEPROM, DSW and the
         table copies of command 0x04 from the data ROM)
*/

#include "driver.h"
#include "state.h"
#include "sound/ymz280b.h"

void skns_drawsprites_ex( struct mame_bitmap *bitmap, const struct rectangle *cliprect, data32_t *spriteram_source, int spriteram_bytes, data32_t *spc_regs, int region, int pri_bits );
void skns_sprite_kludge(int x, int y);

static data16_t *galpani3_mcuram;
static data16_t *galpani3_priority_buffer;
static data16_t *galpani3_spriteram;
static data16_t *galpani3_sprregs;
static data16_t *galpani3_paletteram;

static UINT16 priority_buffer_scrollx, priority_buffer_scrolly;
static data32_t galpani3_spriteram32[0x4000 / 4];
static data32_t galpani3_spc_regs[0x40 / 4];
static UINT32 sprite_rgb[0x4000];
static struct mame_bitmap *sprite_bitmap;


/***************************************************************************

    GRAP2 (RLE blitter / framebuffer), 3 of them

***************************************************************************/

struct grap2
{
	UINT16 *framebuffer;		/* 512 x 512, one 8 bit pixel per word */
	UINT16 palette[0x101];		/* 0x100 = the background colour */
	UINT32 rgb[0x101];
	UINT16 scrollx, scrolly, enable;
	UINT16 bright1, bright2;
	UINT16 regs1_i;
	UINT16 address[2];
	UINT16 regs2;
	UINT16 unk1[0x200], unk2[0x200];
};

static struct grap2 grap2_chip[3];

static UINT32 xgrb555_to_rgb(UINT16 data)
{
	int r = (data >> 5) & 0x1f, g = (data >> 10) & 0x1f, b = data & 0x1f;
	r = (r << 3) | (r >> 2);
	g = (g << 3) | (g >> 2);
	b = (b << 3) | (b >> 2);
	return (r << 16) | (g << 8) | b;
}

static void grap2_do_rle(struct grap2 *chip, UINT32 address, UINT32 dstaddress)
{
	const UINT8 *rom = memory_region(REGION_GFX2);
	UINT32 mask = memory_region_length(REGION_GFX2) - 1;
	int rle_count = 0, normal_count = 0;
	UINT8 data = 0;

	while (dstaddress < 0x40000)
	{
		if (rle_count == 0 && normal_count == 0)	/* a new code byte */
		{
			data = rom[address++ & mask];
			if (data & 0x80)	/* a stream of normal bytes follows */
				normal_count = (data & 0x7f) + 1;
			else				/* rle block */
			{
				rle_count = (data & 0x7f) + 1;
				data = rom[address++ & mask];
			}
		}
		else if (rle_count)
		{
			chip->framebuffer[dstaddress++] = data;
			rle_count--;
		}
		else
		{
			data = rom[address++ & mask];
			chip->framebuffer[dstaddress++] = data;
			normal_count--;
		}
	}
}

/* offset in words inside the 0x200000 bytes of one chip */
static data16_t grap2_r(int n, offs_t offset)
{
	struct grap2 *chip = &grap2_chip[n];

	if (offset >= 0x80000 / 2 && offset < 0x100000 / 2)
		return (offset < (0x80000 + 0x200) / 2) ? chip->palette[offset - 0x80000 / 2] : 0;
	if (offset >= 0x100000 / 2 && offset < 0x180000 / 2)
		return chip->framebuffer[offset - 0x100000 / 2];
	if (offset < 0x400 / 2)
		return chip->unk1[offset];
	if (offset >= 0x800 / 2 && offset < 0xc00 / 2)
		return chip->unk2[offset - 0x800 / 2];
	if (offset >= 0xc00 / 2 && offset < 0xc20 / 2)
	{
		switch (offset - 0xc00 / 2)
		{
			case 0x2:
				return chip->enable;
			case 0xb:
				chip->regs1_i ^= 1;
				return 0xfffe | ((~chip->regs1_i) & 1);
		}
	}
	return 0;
}

static void grap2_w(int n, offs_t offset, data16_t data, data16_t mem_mask)
{
	struct grap2 *chip = &grap2_chip[n];

	if (offset >= 0x80000 / 2 && offset < (0x80000 + 0x200) / 2)
	{
		offset -= 0x80000 / 2;
		COMBINE_DATA(&chip->palette[offset]);
		chip->rgb[offset] = xgrb555_to_rgb(chip->palette[offset]);
		return;
	}
	if (offset >= 0x100000 / 2 && offset < 0x180000 / 2)
	{
		COMBINE_DATA(&chip->framebuffer[offset - 0x100000 / 2]);
		return;
	}
	if (offset < 0x400 / 2)
	{
		COMBINE_DATA(&chip->unk1[offset]);
		return;
	}
	if (offset >= 0x800 / 2 && offset < 0xc00 / 2)
	{
		COMBINE_DATA(&chip->unk2[offset - 0x800 / 2]);
		return;
	}
	switch (offset)
	{
		case 0x400 / 2:	chip->scrollx = data;	break;
		case 0xc00 / 2:	chip->scrolly = data;	break;
		case 0xc02 / 2:	chip->enable = data;	break;
		case 0xc06 / 2:	/* the background colour (cycling, used for the girls) */
			COMBINE_DATA(&chip->palette[0x100]);
			chip->rgb[0x100] = xgrb555_to_rgb(chip->palette[0x100]);
			break;
		case 0xc10 / 2:	COMBINE_DATA(&chip->bright1);	break;
		case 0xc12 / 2:	COMBINE_DATA(&chip->bright2);	break;
		case 0xc18 / 2:	COMBINE_DATA(&chip->address[0]);	break;
		case 0xc1a / 2:	COMBINE_DATA(&chip->address[1]);	break;
		case 0xc1c / 2:	COMBINE_DATA(&chip->regs2);	break;
		case 0xc1e / 2:	/* go */
		{
			UINT32 address = chip->address[1] | (chip->address[0] << 16);
			UINT32 dstaddress = (data & 0x1ff) | ((chip->regs2 & 0x1ff) << 9);
			if ((data & 0xf000) == 0x3000)
				grap2_do_rle(chip, address, dstaddress);
			break;
		}
	}
}

static READ16_HANDLER( grap2_0_r )  { return grap2_r(0, offset); }
static READ16_HANDLER( grap2_1_r )  { return grap2_r(1, offset); }
static READ16_HANDLER( grap2_2_r )  { return grap2_r(2, offset); }
static WRITE16_HANDLER( grap2_0_w ) { grap2_w(0, offset, data, mem_mask); }
static WRITE16_HANDLER( grap2_1_w ) { grap2_w(1, offset, data, mem_mask); }
static WRITE16_HANDLER( grap2_2_w ) { grap2_w(2, offset, data, mem_mask); }


/***************************************************************************

    ToyBox MCU simulation

***************************************************************************/

static const UINT8 galpani3_toybox_table[0x100] = {
0x7b,0x82,0xf0,0xbc,0x7f,0x1d,0xa2,0xc5,0x2a,0xfa,0x55,0xee,0x1a,0xd0,0x59,0x76,
0x5e,0x75,0x79,0x16,0xa5,0xf6,0x84,0xed,0x0f,0x2e,0xf2,0x36,0x61,0xac,0xcd,0xab,
0x01,0x3b,0x01,0x87,0x73,0xab,0xce,0x5d,0xd4,0x1d,0x68,0x2a,0x35,0xea,0x13,0x27,
0x00,0xaa,0x46,0x36,0x6e,0x65,0x80,0x7e,0x19,0xe2,0x96,0xab,0xac,0xa5,0x6c,0x63,
0x4a,0x6f,0x87,0xf6,0x6a,0xac,0x38,0xe2,0x1f,0x87,0xf9,0xaa,0xf5,0x41,0x60,0xa6,
0x42,0xb9,0x30,0xf2,0xc3,0x1c,0x4e,0x4b,0x08,0x10,0x42,0x32,0xbf,0xb2,0xc5,0x0f,
0x7a,0xab,0x97,0xf6,0xe7,0xb3,0x46,0xf8,0xec,0x2b,0x7d,0x5f,0xb1,0x10,0x03,0xe4,
0x0f,0x22,0xdf,0x8d,0x10,0x66,0xa7,0x7e,0x96,0xbd,0x5a,0xaf,0xaa,0x43,0xdf,0x10,
0x7c,0x04,0xe2,0x9d,0x66,0xd7,0xf0,0x02,0x58,0x8a,0x55,0x17,0x16,0xe2,0xe2,0x52,
0xaf,0xd9,0xf9,0x0d,0x59,0x70,0x86,0x3c,0x05,0xd1,0x52,0xa7,0xf0,0xbf,0x17,0xd0,
0x23,0x15,0xfe,0x23,0xf2,0x80,0x60,0x6f,0x95,0x89,0x67,0x65,0xc9,0x0e,0xfc,0x16,
0xd6,0x8a,0x9f,0x25,0x2c,0x0f,0x2d,0xe4,0x51,0xb2,0xa8,0x18,0x3a,0x5d,0x66,0xa0,
0x9f,0xb0,0x58,0xea,0x78,0x72,0x08,0x6a,0x90,0xb6,0xa4,0xf5,0x08,0x19,0x60,0x4e,
0x92,0xbd,0xf1,0x05,0x67,0x4f,0x24,0x99,0x69,0x1d,0x0c,0x6d,0xe7,0x74,0x88,0x22,
0x2d,0x15,0x7a,0xa2,0x37,0xa9,0xa0,0xb0,0x2c,0xfb,0x27,0xe5,0x4f,0xb6,0xcd,0x75,
0xdc,0x39,0xce,0x6f,0x1f,0xfe,0xcc,0xb5,0xe6,0xda,0xd8,0xee,0x85,0xee,0x2f,0x04,
};

static UINT8 *mcu_data;			/* the data ROM, byte swapped (as current MAME loads it) and decrypted */
static UINT16 mcu_com[4];
static UINT16 galpani3_eeprom[0x40];	/* the 93C46 behind the MCU, 64 x 16 bits */

static void galpani3_mcu_run(void)
{
	UINT16 mcu_command = galpani3_mcuram[0x0010/2];
	UINT16 mcu_offset  = galpani3_mcuram[0x0012/2] / 2;
	UINT16 mcu_param   = galpani3_mcuram[0x0014/2];
	int i;

	switch (mcu_command >> 8)
	{
		case 0x02:	/* read from NVRAM: the 68000 sees each EEPROM word byte swapped */
			for (i = 0; i < 0x40; i++)
			{
				UINT16 dat = galpani3_eeprom[i];
				galpani3_mcuram[(mcu_offset + i) & 0x7fff] = (dat >> 8) | ((dat & 0xff) << 8);
			}
			break;

		case 0x42:	/* write to NVRAM */
			for (i = 0; i < 0x40; i++)
			{
				UINT16 dat = galpani3_mcuram[(mcu_offset + i) & 0x7fff];
				galpani3_eeprom[i] = (dat >> 8) | ((dat & 0xff) << 8);
			}
			break;

		case 0x03:	/* DSW */
			galpani3_mcuram[mcu_offset & 0x7fff] = readinputport(3);
			break;

		case 0x04:	/* protection: copy a table of the data ROM to the shared RAM */
		{
			const UINT8 *src = mcu_data + 0x10000;
			int offs = (mcu_param & 0x3f) * 8;
			UINT16 romstart  = src[offs + 2] | (src[offs + 3] << 8);
			UINT16 romlength = src[offs + 4] | (src[offs + 5] << 8);
			UINT16 ramdest   = galpani3_mcuram[0x0012/2];
			UINT8 *dst = (UINT8 *)galpani3_mcuram;

			for (i = 0; i < romlength; i++)
				dst[BYTE_XOR_LE((ramdest + i) & 0xffff)] = src[(romstart + i) & 0xffff];
			break;
		}
	}
}

static void galpani3_mcu_com_w(int n, data16_t data, data16_t mem_mask)
{
	COMBINE_DATA(&mcu_com[n]);
	if (mcu_com[0] != 0xffff || mcu_com[1] != 0xffff || mcu_com[2] != 0xffff || mcu_com[3] != 0xffff)
		return;
	memset(mcu_com, 0, sizeof(mcu_com));
	galpani3_mcu_run();
}

static WRITE16_HANDLER( mcu_com0_w ) { galpani3_mcu_com_w(0, data, mem_mask); }
static WRITE16_HANDLER( mcu_com1_w ) { galpani3_mcu_com_w(1, data, mem_mask); }
static WRITE16_HANDLER( mcu_com2_w ) { galpani3_mcu_com_w(2, data, mem_mask); }
static WRITE16_HANDLER( mcu_com3_w ) { galpani3_mcu_com_w(3, data, mem_mask); }
static READ16_HANDLER( mcu_status_r ) { return 0; }	/* bit 0 set = failure */

static NVRAM_HANDLER( galpani3 )
{
	UINT8 buf[0x80];
	int i;

	if (read_or_write)
	{
		for (i = 0; i < 0x40; i++)
		{
			buf[i * 2] = galpani3_eeprom[i] >> 8;
			buf[i * 2 + 1] = galpani3_eeprom[i] & 0xff;
		}
		mame_fwrite(file, buf, 0x80);
	}
	else
	{
		for (i = 0; i < 0x40; i++)
			galpani3_eeprom[i] = 0xffff;
		if (file && mame_fread(file, buf, 0x80) == 0x80)
			for (i = 0; i < 0x40; i++)
				galpani3_eeprom[i] = (buf[i * 2] << 8) | buf[i * 2 + 1];
	}
}


/***************************************************************************

    Video

***************************************************************************/

static WRITE16_HANDLER( galpani3_palette_w )
{
	COMBINE_DATA(&galpani3_paletteram[offset]);
	sprite_rgb[offset] = xgrb555_to_rgb(galpani3_paletteram[offset]);
}

static WRITE16_HANDLER( galpani3_spriteram_w )
{
	COMBINE_DATA(&galpani3_spriteram[offset]);
	offset >>= 1;
	galpani3_spriteram32[offset] = (galpani3_spriteram[offset * 2 + 1] << 16) | galpani3_spriteram[offset * 2];
}

static WRITE16_HANDLER( galpani3_sprregs_w )
{
	COMBINE_DATA(&galpani3_sprregs[offset]);
	offset >>= 1;
	galpani3_spc_regs[offset] = (galpani3_sprregs[offset * 2 + 1] << 16) | galpani3_sprregs[offset * 2];
}

static WRITE16_HANDLER( priority_buffer_scrollx_w ) { priority_buffer_scrollx = data; }
static WRITE16_HANDLER( priority_buffer_scrolly_w ) { priority_buffer_scrolly = data; }

static void galpani3_postload(void)
{
	int i, n;
	for (i = 0; i < 0x4000; i++)
		sprite_rgb[i] = xgrb555_to_rgb(galpani3_paletteram[i]);
	for (n = 0; n < 3; n++)
		for (i = 0; i < 0x101; i++)
			grap2_chip[n].rgb[i] = xgrb555_to_rgb(grap2_chip[n].palette[i]);
}

VIDEO_START( galpani3 )
{
	int n;
	sprite_bitmap = auto_bitmap_alloc_depth(Machine->drv->screen_width, Machine->drv->screen_height, 16);
	if (!sprite_bitmap)
		return 1;
	for (n = 0; n < 3; n++)
	{
		memset(&grap2_chip[n], 0, sizeof(grap2_chip[n]));
		grap2_chip[n].framebuffer = auto_malloc(0x40000 * sizeof(UINT16));
		if (!grap2_chip[n].framebuffer)
			return 1;
		memset(grap2_chip[n].framebuffer, 0, 0x40000 * sizeof(UINT16));

		state_save_register_UINT16("grap2", n, "framebuffer", grap2_chip[n].framebuffer, 0x40000);
		state_save_register_UINT16("grap2", n, "palette", grap2_chip[n].palette, 0x101);
		state_save_register_UINT16("grap2", n, "unk1", grap2_chip[n].unk1, 0x200);
		state_save_register_UINT16("grap2", n, "unk2", grap2_chip[n].unk2, 0x200);
		state_save_register_UINT16("grap2", n, "scrollx", &grap2_chip[n].scrollx, 1);
		state_save_register_UINT16("grap2", n, "scrolly", &grap2_chip[n].scrolly, 1);
		state_save_register_UINT16("grap2", n, "enable", &grap2_chip[n].enable, 1);
		state_save_register_UINT16("grap2", n, "bright1", &grap2_chip[n].bright1, 1);
		state_save_register_UINT16("grap2", n, "bright2", &grap2_chip[n].bright2, 1);
		state_save_register_UINT16("grap2", n, "regs1_i", &grap2_chip[n].regs1_i, 1);
		state_save_register_UINT16("grap2", n, "address", grap2_chip[n].address, 2);
		state_save_register_UINT16("grap2", n, "regs2", &grap2_chip[n].regs2, 1);
	}
	memset(galpani3_spriteram32, 0, sizeof(galpani3_spriteram32));
	memset(galpani3_spc_regs, 0, sizeof(galpani3_spc_regs));
	memset(sprite_rgb, 0, sizeof(sprite_rgb));
	priority_buffer_scrollx = priority_buffer_scrolly = 0;

	state_save_register_UINT16("galpani3", 0, "pri_scrollx", &priority_buffer_scrollx, 1);
	state_save_register_UINT16("galpani3", 0, "pri_scrolly", &priority_buffer_scrolly, 1);
	state_save_register_UINT32("galpani3", 0, "spriteram32", galpani3_spriteram32, 0x4000 / 4);
	state_save_register_UINT32("galpani3", 0, "spc_regs", galpani3_spc_regs, 0x40 / 4);
	state_save_register_func_postload(galpani3_postload);
	return 0;
}

INLINE UINT32 gp3_alpha_blend(UINT32 d, UINT32 s, UINT8 level)
{
	return ((((s & 0x0000ff) * level + (d & 0x0000ff) * (256 - level)) >> 8)) |
	       ((((s & 0x00ff00) * level + (d & 0x00ff00) * (256 - level)) >> 8) & 0x00ff00) |
	       ((((s & 0xff0000) * level + (d & 0xff0000) * (256 - level)) >> 8) & 0xff0000);
}

/* a sprite pixel of priority pri (0x0000, 0x4000, 0x8000 or 0xc000) */
#define SPRITE_PIXEL(pri) \
	if (((sprdat & 0xc000) == (pri)) && ((sprdat & 0xff) != 0)) \
		*dst = sprite_rgb[sprdat & 0x3fff];

/* a pixel of framebuffer c; the highest palette bit selects the brightness register */
#define FB_PIXEL(c, pixel) \
	{ \
		struct grap2 *chip = &grap2_chip[c]; \
		int alpha = (chip->palette[pixel] & 0x8000) ? (chip->bright2 & 0xff) : (chip->bright1 & 0xff); \
		if (alpha) \
			*dst = (alpha == 0xff) ? chip->rgb[pixel] : gp3_alpha_blend(*dst, chip->rgb[pixel], alpha); \
	}

VIDEO_UPDATE( galpani3 )
{
	struct grap2 *g0 = &grap2_chip[0], *g1 = &grap2_chip[1], *g2 = &grap2_chip[2];
	int drawy, drawx;

	fillbitmap(bitmap, 0, cliprect);
	fillbitmap(sprite_bitmap, 0, cliprect);
	skns_drawsprites_ex(sprite_bitmap, cliprect, galpani3_spriteram32, 0x4000, galpani3_spc_regs, REGION_GFX1, 1);

	for (drawy = cliprect->min_y; drawy <= cliprect->max_y; drawy++)
	{
		const UINT16 *sprline  = (UINT16 *)sprite_bitmap->line[drawy];
		const UINT16 *srcline1 = g0->framebuffer + ((drawy + g0->scrolly + 11) & 0x1ff) * 0x200;
		const UINT16 *srcline2 = g1->framebuffer + ((drawy + g1->scrolly + 11) & 0x1ff) * 0x200;
		const UINT16 *srcline3 = g2->framebuffer + ((drawy + g2->scrolly + 11) & 0x1ff) * 0x200;
		const UINT16 *priline  = galpani3_priority_buffer + ((drawy + priority_buffer_scrolly + 11) & 0x1ff) * 0x200;
		UINT32 *dstline = (UINT32 *)bitmap->line[drawy];

		for (drawx = cliprect->min_x; drawx <= cliprect->max_x; drawx++)
		{
			UINT32 *dst = &dstline[drawx];
			UINT16 sprdat = sprline[drawx];
			UINT8 dat1 = srcline1[(drawx + g0->scrollx + 67) & 0x1ff];
			UINT8 dat2 = srcline2[(drawx + g1->scrollx + 67) & 0x1ff];
			UINT8 dat3 = srcline3[(drawx + g2->scrollx + 67) & 0x1ff];
			UINT8 pridat = priline[(drawx + priority_buffer_scrollx + 66) & 0x1ff];

			if (pridat == 0x0f)		/* the area you've drawn over */
			{
				SPRITE_PIXEL(0x0000)
				if (g2->enable) FB_PIXEL(2, dat3)
				SPRITE_PIXEL(0x4000)
				if (dat1 && g0->enable) FB_PIXEL(0, dat1)
				SPRITE_PIXEL(0x8000)
				if (dat2 && g1->enable) FB_PIXEL(1, dat2)
				SPRITE_PIXEL(0xc000)
			}
			else if (pridat == 0xcf)	/* the girl */
			{
				SPRITE_PIXEL(0x0000)
				if (g0->enable) FB_PIXEL(0, 0x100)
				SPRITE_PIXEL(0x4000)
				if (g1->enable) FB_PIXEL(1, 0x100)
				SPRITE_PIXEL(0x8000)
				if (dat3 && g2->enable) FB_PIXEL(2, dat3)
				SPRITE_PIXEL(0xc000)
			}
			else if (pridat == 0x30)	/* the 'gals boxes' of the intro */
			{
				SPRITE_PIXEL(0x0000)
				if (g1->enable) FB_PIXEL(1, dat2)
				SPRITE_PIXEL(0x4000)
				if (dat1 && g0->enable) FB_PIXEL(0, dat1)
				SPRITE_PIXEL(0x8000)
				if (dat3 && g2->enable) FB_PIXEL(2, dat3)
				SPRITE_PIXEL(0xc000)
			}
			else
			{
				SPRITE_PIXEL(0x0000)
				if (g0->enable) FB_PIXEL(0, dat1)
				SPRITE_PIXEL(0x4000)
				if (dat2 && g1->enable) FB_PIXEL(1, dat2)
				SPRITE_PIXEL(0x8000)
				if (dat3 && g2->enable) FB_PIXEL(2, dat3)
				SPRITE_PIXEL(0xc000)
			}
		}
	}
}


/***************************************************************************

    Memory map, interrupts

***************************************************************************/

static WRITE16_HANDLER( galpani3_ymz_w )
{
	if (ACCESSING_LSB)
	{
		if (offset & 1)
			YMZ280B_data_0_w(0, data & 0xff);
		else
			YMZ280B_register_0_w(0, data & 0xff);
	}
}

static ADDRESS_MAP_START( galpani3_map, ADDRESS_SPACE_PROGRAM, 16 )
	AM_RANGE(0x000000, 0x17ffff) AM_ROM
	AM_RANGE(0x200000, 0x20ffff) AM_RAM								/* work RAM */
	AM_RANGE(0x280000, 0x287fff) AM_READWRITE(MRA16_RAM, galpani3_palette_w) AM_BASE(&galpani3_paletteram)	/* sprite palette */
	AM_RANGE(0x300000, 0x303fff) AM_READWRITE(MRA16_RAM, galpani3_spriteram_w) AM_BASE(&galpani3_spriteram)
	AM_RANGE(0x380000, 0x38003f) AM_READWRITE(MRA16_RAM, galpani3_sprregs_w) AM_BASE(&galpani3_sprregs)
	AM_RANGE(0x400000, 0x40ffff) AM_RAM AM_BASE(&galpani3_mcuram)	/* shared with the MCU */
	AM_RANGE(0x580000, 0x580001) AM_WRITE(mcu_com0_w)
	AM_RANGE(0x600000, 0x600001) AM_WRITE(mcu_com1_w)
	AM_RANGE(0x680000, 0x680001) AM_WRITE(mcu_com2_w)
	AM_RANGE(0x700000, 0x700001) AM_WRITE(mcu_com3_w)
	AM_RANGE(0x780000, 0x780001) AM_READ(mcu_status_r)
	AM_RANGE(0x800000, 0x9fffff) AM_READWRITE(grap2_0_r, grap2_0_w)
	AM_RANGE(0xa00000, 0xbfffff) AM_READWRITE(grap2_1_r, grap2_1_w)
	AM_RANGE(0xc00000, 0xdfffff) AM_READWRITE(grap2_2_r, grap2_2_w)
	AM_RANGE(0xe00000, 0xe7ffff) AM_RAM AM_BASE(&galpani3_priority_buffer)	/* priority / mask layer */
	AM_RANGE(0xe80000, 0xe80001) AM_WRITE(priority_buffer_scrollx_w)
	AM_RANGE(0xe80002, 0xe80003) AM_WRITE(priority_buffer_scrolly_w)
	AM_RANGE(0xf00000, 0xf00001) AM_NOP
	AM_RANGE(0xf00010, 0xf00011) AM_READ(input_port_0_word_r)
	AM_RANGE(0xf00012, 0xf00013) AM_READ(input_port_1_word_r)
	AM_RANGE(0xf00014, 0xf00015) AM_READ(input_port_2_word_r)
	AM_RANGE(0xf00016, 0xf00017) AM_NOP
	AM_RANGE(0xf00020, 0xf00023) AM_WRITE(galpani3_ymz_w)
	AM_RANGE(0xf00040, 0xf00041) AM_READWRITE(watchdog_reset16_r, watchdog_reset16_w)
	AM_RANGE(0xf00050, 0xf00051) AM_NOP
ADDRESS_MAP_END

/* interrupts on scanlines 0 (level 3), 128 (level 5, timer?) and 240 (level 2) */
static void galpani3_scanline(int scanline)
{
	int next;

	if (scanline == 240)
	{
		cpunum_set_input_line(0, 2, HOLD_LINE);
		next = 0;
	}
	else if (scanline == 0)
	{
		cpunum_set_input_line(0, 3, HOLD_LINE);
		next = 128;
	}
	else
	{
		cpunum_set_input_line(0, 5, HOLD_LINE);
		next = 240;
	}
	timer_set(cpu_getscanlinetime(next), next, galpani3_scanline);
}

static MACHINE_INIT( galpani3 )
{
	memset(mcu_com, 0, sizeof(mcu_com));
	timer_set(cpu_getscanlinetime(0), 0, galpani3_scanline);
}

static DRIVER_INIT( galpani3 )
{
	const UINT8 *rom = memory_region(REGION_USER1);
	int i;

	/* current MAME loads the data ROM byte swapped, then decrypts it */
	mcu_data = auto_malloc(0x20000);
	for (i = 0; i < 0x20000; i++)
		mcu_data[i] = rom[i ^ 1] + galpani3_toybox_table[(i ^ 1) & 0xff];

	skns_sprite_kludge(0, 0);

	state_save_register_UINT16("galpani3", 0, "mcu_com", mcu_com, 4);
	state_save_register_UINT16("galpani3", 0, "eeprom", galpani3_eeprom, 0x40);
}


/***************************************************************************

    Inputs

***************************************************************************/

INPUT_PORTS_START( galpani3 )
	PORT_START	/* f00010 */
	PORT_BIT( 0x00ff, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* f00012 */
	PORT_BIT( 0x00ff, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* f00014 */
	PORT_BIT( 0x00ff, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT_IMPULSE( 0x0400, IP_ACTIVE_LOW, IPT_COIN1, 2 )
	PORT_BIT_IMPULSE( 0x0800, IP_ACTIVE_LOW, IPT_COIN2, 2 )
	PORT_SERVICE_NO_TOGGLE( 0x1000, IP_ACTIVE_LOW )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_TILT )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* DSW, read by the MCU */
	PORT_BIT( 0x00ff, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_DIPNAME( 0x0100, 0x0100, "Test Mode" )
	PORT_DIPSETTING(      0x0100, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0200, 0x0200, DEF_STR( Flip_Screen ) )
	PORT_DIPSETTING(      0x0200, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0400, 0x0400, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0400, DEF_STR( On ) )
	PORT_DIPNAME( 0x0800, 0x0800, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0800, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x1000, 0x1000, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x1000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x2000, 0x2000, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x2000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x4000, 0x4000, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x4000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x8000, 0x8000, DEF_STR( Unknown ) )
	PORT_DIPSETTING(      0x8000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
INPUT_PORTS_END


/***************************************************************************

    Machine driver

***************************************************************************/

static struct YMZ280Binterface galpani3_ymz280b_intf =
{
	1,
	{ 33333000/2 },
	{ REGION_SOUND1 },
	{ YM3012_VOL(40,MIXER_PAN_CENTER,40,MIXER_PAN_CENTER) },	/* the level of current MAME */
	{ 0 }
};

static MACHINE_DRIVER_START( galpani3 )
	MDRV_CPU_ADD(M68000, 28636363/2)
	MDRV_CPU_PROGRAM_MAP(galpani3_map, 0)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(0)

	MDRV_MACHINE_INIT(galpani3)
	MDRV_NVRAM_HANDLER(galpani3)

	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER | VIDEO_RGB_DIRECT | VIDEO_NEEDS_6BITS_PER_GUN)
	MDRV_SCREEN_SIZE(64*8, 64*8)
	MDRV_VISIBLE_AREA(0*8, 40*8-1, 0*8, 30*8-1)
	MDRV_PALETTE_LENGTH(16)

	MDRV_VIDEO_START(galpani3)
	MDRV_VIDEO_UPDATE(galpani3)

	MDRV_SOUND_ADD(YMZ280B, galpani3_ymz280b_intf)
MACHINE_DRIVER_END


/***************************************************************************

    ROMs

***************************************************************************/

ROM_START( galpani3 )
	ROM_REGION( 0x180000, REGION_CPU1, 0 )
	ROM_LOAD16_BYTE( "g3p0e0.u71",  0x000000, 0x080000, CRC(fa681118) SHA1(982b568a77ed620ba5708fec4c186d329d48cb48) )
	ROM_LOAD16_BYTE( "g3p1e0.u102", 0x000001, 0x080000, CRC(f1150f1b) SHA1(a6fb719937927a9a39c7a4888017c63c47c2dd6c) )

	ROM_REGION( 0x200000, REGION_GFX1, 0 )
	ROM_LOAD( "gp320000.1", 0x000000, 0x200000, CRC(a0112827) SHA1(0a6c78d71b75a1d78215aab3104176aa1769b14f) )

	ROM_REGION( 0x1000000, REGION_GFX2, 0 )
	ROM_LOAD( "gp340000.123", 0x000000, 0x200000, CRC(a58a26b1) SHA1(832d70cce1b4f04fa50fc221962ff6cc4287cb92) )
	ROM_LOAD( "gp340100.122", 0x200000, 0x200000, CRC(746fe4a8) SHA1(a5126ae9e83d556277d31b166296a708c311a902) )
	ROM_LOAD( "gp340200.121", 0x400000, 0x200000, CRC(e9bc15c8) SHA1(2c6a10e768709d1937d9206970553f4101ce9016) )
	ROM_LOAD( "gp340300.120", 0x600000, 0x200000, CRC(59062eef) SHA1(936977c20d83540c1e0f65d429c7ebea201ef991) )
	ROM_LOAD16_BYTE( "g3g0j0.101", 0xe00000, 0x040000, CRC(fbb1e0dc) SHA1(14f6377afd93054aa5dc38af235ae12b932e847f) )
	ROM_LOAD16_BYTE( "g3g1j0.100", 0xe00001, 0x040000, CRC(18edb5f0) SHA1(5e2ed0105b3e6037f6116494d3b186a368824171) )

	ROM_REGION( 0x300000, REGION_SOUND1, 0 )
	ROM_LOAD( "gp310100.40", 0x000000, 0x200000, CRC(6a0b1d12) SHA1(11fed80b96d07fddb27599743991c58c12c048e0) )
	ROM_LOAD( "gp310000.41", 0x200000, 0x100000, CRC(641062ef) SHA1(c8902fc46319eac94b3f95d18afa24bd895078d6) )

	ROM_REGION( 0x20000, REGION_USER1, 0 )
	ROM_LOAD( "g3d0x0.134", 0x000000, 0x020000, CRC(4ace10f9) SHA1(d19e4540d535ce10d23cb0844be03a3239b3402e) )
ROM_END

ROM_START( galpani3hk )
	ROM_REGION( 0x180000, REGION_CPU1, 0 )
	ROM_LOAD16_BYTE( "gp3_hk.u71",  0x000000, 0x080000, CRC(b8fc7826) SHA1(9ce97f2bb6af6a3aa19d2a7d4c159e3c33f43f63) )
	ROM_LOAD16_BYTE( "gp3_hk.u102", 0x000001, 0x080000, CRC(658f5fe8) SHA1(09c52d7676ccf31a7696596279cb07564ae018b3) )

	ROM_REGION( 0x200000, REGION_GFX1, 0 )
	ROM_LOAD( "gp320000.1", 0x000000, 0x200000, CRC(a0112827) SHA1(0a6c78d71b75a1d78215aab3104176aa1769b14f) )

	ROM_REGION( 0x1000000, REGION_GFX2, 0 )
	ROM_LOAD( "gp340000.123", 0x000000, 0x200000, CRC(a58a26b1) SHA1(832d70cce1b4f04fa50fc221962ff6cc4287cb92) )
	ROM_LOAD( "gp340100.122", 0x200000, 0x200000, CRC(746fe4a8) SHA1(a5126ae9e83d556277d31b166296a708c311a902) )
	ROM_LOAD( "gp340200.121", 0x400000, 0x200000, CRC(e9bc15c8) SHA1(2c6a10e768709d1937d9206970553f4101ce9016) )
	ROM_LOAD( "gp340300.120", 0x600000, 0x200000, CRC(59062eef) SHA1(936977c20d83540c1e0f65d429c7ebea201ef991) )
	ROM_LOAD16_BYTE( "g3g0h0.101", 0xe00000, 0x040000, CRC(dca3109a) SHA1(d7741e992ffc9f8f57ce6770bf4bcb8d0858d72b) )
	ROM_LOAD16_BYTE( "g3g1h0.100", 0xe00001, 0x040000, CRC(2ebe6ed0) SHA1(72d487c7f6339d7a39b04e95e76d0c4f3e432240) )

	ROM_REGION( 0x300000, REGION_SOUND1, 0 )
	ROM_LOAD( "gp310100.40", 0x000000, 0x200000, CRC(6a0b1d12) SHA1(11fed80b96d07fddb27599743991c58c12c048e0) )
	ROM_LOAD( "gp310000.41", 0x200000, 0x100000, CRC(641062ef) SHA1(c8902fc46319eac94b3f95d18afa24bd895078d6) )

	ROM_REGION( 0x20000, REGION_USER1, 0 )
	ROM_LOAD( "g3d0x0.134", 0x000000, 0x020000, CRC(4ace10f9) SHA1(d19e4540d535ce10d23cb0844be03a3239b3402e) )
ROM_END

ROM_START( galpani3j )
	ROM_REGION( 0x180000, REGION_CPU1, 0 )
	ROM_LOAD16_BYTE( "g3p0j1.71",  0x000000, 0x080000, CRC(52893326) SHA1(78fdbf3436a4ba754d7608fedbbede5c719a4505) )
	ROM_LOAD16_BYTE( "g3p1j1.102", 0x000001, 0x080000, CRC(05f935b4) SHA1(81e78875585bcdadad1c302614b2708e60563662) )

	ROM_REGION( 0x200000, REGION_GFX1, 0 )
	ROM_LOAD( "gp320000.1", 0x000000, 0x200000, CRC(a0112827) SHA1(0a6c78d71b75a1d78215aab3104176aa1769b14f) )

	ROM_REGION( 0x1000000, REGION_GFX2, 0 )
	ROM_LOAD( "gp340000.123", 0x000000, 0x200000, CRC(a58a26b1) SHA1(832d70cce1b4f04fa50fc221962ff6cc4287cb92) )
	ROM_LOAD( "gp340100.122", 0x200000, 0x200000, CRC(746fe4a8) SHA1(a5126ae9e83d556277d31b166296a708c311a902) )
	ROM_LOAD( "gp340200.121", 0x400000, 0x200000, CRC(e9bc15c8) SHA1(2c6a10e768709d1937d9206970553f4101ce9016) )
	ROM_LOAD( "gp340300.120", 0x600000, 0x200000, CRC(59062eef) SHA1(936977c20d83540c1e0f65d429c7ebea201ef991) )
	ROM_LOAD16_BYTE( "g3g0j0.101", 0xe00000, 0x040000, CRC(fbb1e0dc) SHA1(14f6377afd93054aa5dc38af235ae12b932e847f) )
	ROM_LOAD16_BYTE( "g3g1j0.100", 0xe00001, 0x040000, CRC(18edb5f0) SHA1(5e2ed0105b3e6037f6116494d3b186a368824171) )

	ROM_REGION( 0x300000, REGION_SOUND1, 0 )
	ROM_LOAD( "gp310100.40", 0x000000, 0x200000, CRC(6a0b1d12) SHA1(11fed80b96d07fddb27599743991c58c12c048e0) )
	ROM_LOAD( "gp310000.41", 0x200000, 0x100000, CRC(641062ef) SHA1(c8902fc46319eac94b3f95d18afa24bd895078d6) )

	ROM_REGION( 0x20000, REGION_USER1, 0 )
	ROM_LOAD( "g3d0x0.134", 0x000000, 0x020000, CRC(4ace10f9) SHA1(d19e4540d535ce10d23cb0844be03a3239b3402e) )
ROM_END

ROM_START( galpani3k )
	ROM_REGION( 0x180000, REGION_CPU1, 0 )
	ROM_LOAD16_BYTE( "g3p0k0.71",  0x000000, 0x080000, CRC(98147760) SHA1(6db614e1af4e163488ab9675d96db829f45cec22) )
	ROM_LOAD16_BYTE( "g3p1k0.102", 0x000001, 0x080000, CRC(27416b22) SHA1(dbb3ec78cf70fd9a56e4f51c1c2b65feabc14190) )

	ROM_REGION( 0x200000, REGION_GFX1, 0 )
	ROM_LOAD( "gp320000.1", 0x000000, 0x200000, CRC(a0112827) SHA1(0a6c78d71b75a1d78215aab3104176aa1769b14f) )

	ROM_REGION( 0x1000000, REGION_GFX2, 0 )
	ROM_LOAD( "gp340000.123", 0x000000, 0x200000, CRC(a58a26b1) SHA1(832d70cce1b4f04fa50fc221962ff6cc4287cb92) )
	ROM_LOAD( "gp340100.122", 0x200000, 0x200000, CRC(746fe4a8) SHA1(a5126ae9e83d556277d31b166296a708c311a902) )
	ROM_LOAD( "gp340200.121", 0x400000, 0x200000, CRC(e9bc15c8) SHA1(2c6a10e768709d1937d9206970553f4101ce9016) )
	ROM_LOAD( "gp340300.120", 0x600000, 0x200000, CRC(59062eef) SHA1(936977c20d83540c1e0f65d429c7ebea201ef991) )
	ROM_LOAD16_BYTE( "g3g0k0.101", 0xe00000, 0x080000, CRC(23d895b0) SHA1(621cc1500e26c3fe4410eefadd325891e7806f85) )
	ROM_LOAD16_BYTE( "g3g1k0.100", 0xe00001, 0x080000, CRC(9b1eac6d) SHA1(1393d42a7ad70af90fa0f48fb8da7e2f9085f98f) )

	ROM_REGION( 0x300000, REGION_SOUND1, 0 )
	ROM_LOAD( "gp310100.40", 0x000000, 0x200000, CRC(6a0b1d12) SHA1(11fed80b96d07fddb27599743991c58c12c048e0) )
	ROM_LOAD( "gp310000.41", 0x200000, 0x100000, CRC(641062ef) SHA1(c8902fc46319eac94b3f95d18afa24bd895078d6) )

	ROM_REGION( 0x20000, REGION_USER1, 0 )
	ROM_LOAD( "g3d0x0.134", 0x000000, 0x020000, CRC(4ace10f9) SHA1(d19e4540d535ce10d23cb0844be03a3239b3402e) )
ROM_END

GAMEX( 1995, galpani3,   0,        galpani3, galpani3, galpani3, ROT90, "Kaneko", "Gals Panic 3 (Euro)", GAME_IMPERFECT_GRAPHICS )
GAMEX( 1995, galpani3j,  galpani3, galpani3, galpani3, galpani3, ROT90, "Kaneko", "Gals Panic 3 (Japan)", GAME_IMPERFECT_GRAPHICS )
GAMEX( 1995, galpani3k,  galpani3, galpani3, galpani3, galpani3, ROT90, "Kaneko", "Gals Panic 3 (Korea)", GAME_IMPERFECT_GRAPHICS )
GAMEX( 1995, galpani3hk, galpani3, galpani3, galpani3, galpani3, ROT90, "Kaneko", "Gals Panic 3 (Hong Kong)", GAME_IMPERFECT_GRAPHICS )
