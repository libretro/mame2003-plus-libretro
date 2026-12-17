/***************************************************************************

  IGS PolyGame Master 2 (PGM2)

  From current MAME (pgm2.cpp, pgm2_v.cpp: David Haywood, Xing Xing,
  Andreas Naive, MetalliC), with the cpu, memory and video interfaces of
  this version. The video is in this file too.

  Hardware:
    IGS036   main CPU: an ARM9 (ARMv5TE, close to an ARM946E-S with the
             Atmel AT91 peripherals) with a 16KB internal ROM, which
             differs per game and per region. It also decrypts the
             external program ROM with a key sent by the internal ROM.
    IGS037   video: sprites with a 1bpp mask and 6bpp colour data, zoom,
             a 32x32 background layer with line scroll, an 8x8 text layer
    YMZ774   sound
    R5F21256 MCU on the main board for the IC card readers (simulated)

  The games boot from the internal ROM, which uploads the decryption key
  of the external program and the key of the sprite mask data.

  The IC cards of the players are kept in the NVRAM file; a switch of the
  driver inserts or removes them (default: not inserted).

***************************************************************************/

#include "driver.h"
#include "state.h"
#include "vidhrdw/generic.h"
#include "cpu/arm7/arm7.h"
#include "machine/igs036crypt.h"
#include "sound/ymz770.h"

static data32_t *pgm2_sram;
static data32_t *pgm2_mainram;
static data32_t *pgm2_romboard_ram;		/* ddpdojt: RAM in place of the first 2MB of the program */
static int pgm2_has_romboard_ram;
static data32_t *pgm2_sp_videoram;
static data32_t *pgm2_bg_videoram;
static data32_t *pgm2_fg_videoram;
static data32_t *pgm2_sp_zoom;
static data32_t pgm2_lineram[0x400 / 4];
static data32_t *pgm2_sp_paletteram;
static data32_t *pgm2_bg_paletteram;
static data32_t *pgm2_tx_paletteram;
static data32_t pgm2_vidregs[0x40 / 4];

static data32_t *pgm2_mainrom;			/* external program, 32-bit words in host order */
static UINT32 pgm2_mainrom_size;
static data32_t *pgm2_encrypted_copy;

static UINT8 pgm2_encryption_table[0x100];
static UINT8 pgm2_has_decrypted;
static UINT32 pgm2_spritekey;
static UINT32 pgm2_realspritekey;

static UINT8 pgm2_shareram[0x100];
static UINT16 pgm2_share_bank;
static UINT32 pgm2_mcu_regs[8];
static UINT32 pgm2_mcu_result0;
static UINT32 pgm2_mcu_result1;
static UINT8 pgm2_mcu_last_cmd;
static void *pgm2_mcu_timer;

/* kov3: the program ROM is a module with a flash ROM and a FPGA */
struct kov3_module_key
{
	UINT8 key[8];
	UINT8 sum[8];
	UINT32 addr_xor;	/* 22bit */
	UINT16 data_xor;
};

static const struct kov3_module_key *pgm2_module_key;
static UINT8 pgm2_has_decrypted_kov3_module;
static UINT32 pgm2_pio_out_data;
static UINT8 pgm2_module_sum_read;
static UINT32 pgm2_module_in_latch;
static UINT32 pgm2_module_out_latch;
static INT32 pgm2_module_prev_state;
static INT32 pgm2_module_clk_cnt;
static UINT8 pgm2_module_rcv_buf[10];
static UINT8 pgm2_module_send_buf[9];
static int pgm2_bank_offset;			/* of the banked part of the program, in bytes */

/* IC cards: 0x100 bytes of data, 4 of protection, 4 of security */
#define PGM2_CARD_SIZE	0x108
static UINT8 pgm2_card_data[4][PGM2_CARD_SIZE];
static UINT8 pgm2_card_authenticated[4];

/* palette: sprites 0x0000-0x0fff, background 0x1000-0x17ff, text 0x1800-0x19ff */
#define PGM2_SP_PALBASE		0x0000
#define PGM2_BG_PALBASE		0x1000
#define PGM2_TX_PALBASE		0x1800

/***************************************************************************

  Atmel ARM AIC (Advanced Interrupt Controller), inside the IGS036

  As in current MAME (atmel_arm_aic.cpp): no FIQ output, no protect mode.

***************************************************************************/

static UINT32 aic_irqs_enabled;
static UINT32 aic_irqs_pending;
static UINT32 aic_current_irq_vector;
static UINT32 aic_current_firq_vector;
static UINT32 aic_status;
static UINT32 aic_core_status;
static UINT32 aic_spurious_vector;
static UINT32 aic_debug;
static UINT32 aic_fast_irqs;
static INT32 aic_lvlidx;
static INT32 aic_level_stack[9];
static UINT32 aic_smr[32];
static UINT32 aic_svr[32];

static int aic_highest_bit(UINT32 mask)
{
	int idx = 31;

	while (!(mask & 0x80000000))
	{
		mask <<= 1;
		idx--;
	}
	return idx;
}

static void aic_set_lines(void)
{
	cpunum_set_input_line(0, ARM7_IRQ_LINE, (aic_core_status & ~aic_debug & 2) ? ASSERT_LINE : CLEAR_LINE);
}

static void aic_check_irqs(void)
{
	UINT32 mask = aic_irqs_enabled & aic_irqs_pending & ~aic_fast_irqs;

	aic_core_status = 0;

	if (mask)
	{
		/* check if we have pending interrupt with level more than current */
		int pri = aic_level_stack[aic_lvlidx];
		do
		{
			int idx = aic_highest_bit(mask);
			if ((int)(aic_smr[idx] & 7) > pri)
			{
				aic_core_status |= 2;
				break;
			}
			mask ^= 1 << idx;
		} while (mask);
	}

	if (aic_irqs_enabled & aic_irqs_pending & aic_fast_irqs)
		aic_core_status |= 1;

	aic_set_lines();
}

static void aic_set_irq(int line, int state)
{
	if (state == ASSERT_LINE)
		aic_irqs_pending |= 1 << line;
	else if (aic_smr[line] & 0x40)
		aic_irqs_pending &= ~(1 << line);

	aic_check_irqs();
}

static UINT32 aic_irq_vector_r(void)
{
	UINT32 mask = aic_irqs_enabled & aic_irqs_pending & ~aic_fast_irqs;

	aic_current_irq_vector = aic_spurious_vector;
	if (mask)
	{
		/* looking for highest level pending interrupt, bigger than current */
		int pri = aic_level_stack[aic_lvlidx];
		int midx = -1;
		do
		{
			int idx = aic_highest_bit(mask);
			if ((int)(aic_smr[idx] & 7) >= pri)
			{
				midx = idx;
				pri = aic_smr[idx] & 7;
			}
			mask ^= 1 << idx;
		} while (mask);

		if (midx > 0)
		{
			aic_status = midx;
			aic_current_irq_vector = aic_svr[midx];
			aic_level_stack[++aic_lvlidx] = aic_smr[midx] & 7;
			if (aic_smr[midx] & 0x20)	/* auto clear pending if edge trigger mode */
				aic_irqs_pending ^= 1 << midx;
		}
	}

	aic_core_status &= ~2;
	aic_set_lines();
	return aic_current_irq_vector;
}

static READ32_HANDLER( aic_r )
{
	if (offset < 0x80 / 4)
		return aic_smr[offset];
	if (offset < 0x100 / 4)
		return aic_svr[offset - 0x80 / 4];

	switch (offset * 4)
	{
		case 0x100:	return aic_irq_vector_r();
		case 0x104:
			aic_current_firq_vector = (aic_irqs_enabled & aic_irqs_pending & aic_fast_irqs) ? aic_svr[0] : aic_spurious_vector;
			return aic_current_firq_vector;
		case 0x108:	return aic_status;
		case 0x10c:	return aic_irqs_pending;
		case 0x110:	return aic_irqs_enabled;
		case 0x114:	return aic_core_status;
		case 0x148:	return aic_fast_irqs;
	}
	return 0;
}

static WRITE32_HANDLER( aic_w )
{
	if (offset < 0x80 / 4)
	{
		COMBINE_DATA(&aic_smr[offset]);
		return;
	}
	if (offset < 0x100 / 4)
	{
		COMBINE_DATA(&aic_svr[offset - 0x80 / 4]);
		return;
	}

	data &= ~mem_mask;
	switch (offset * 4)
	{
		case 0x120:	aic_irqs_enabled |= data; aic_check_irqs(); break;
		case 0x124:	aic_irqs_enabled &= ~data; aic_check_irqs(); break;
		case 0x128:	aic_irqs_pending &= ~data; aic_check_irqs(); break;
		case 0x12c:	aic_irqs_pending |= data; aic_check_irqs(); break;
		case 0x130:	/* end of interrupt */
			aic_status = 0;
			if (aic_lvlidx)
				--aic_lvlidx;
			aic_check_irqs();
			break;
		case 0x134:	aic_spurious_vector = (aic_spurious_vector & mem_mask) | data; break;
		case 0x138:	aic_debug = (aic_debug & mem_mask) | data; aic_check_irqs(); break;
		case 0x140:	aic_fast_irqs |= data; aic_check_irqs(); break;
		case 0x144:	aic_fast_irqs &= ~data | 1; aic_check_irqs(); break;
	}
}

static void aic_reset(void)
{
	aic_irqs_enabled = 0;
	aic_irqs_pending = 0;
	aic_current_irq_vector = 0;
	aic_current_firq_vector = 0;
	aic_status = 0;
	aic_core_status = 0;
	aic_spurious_vector = 0;
	aic_debug = 0;
	aic_fast_irqs = 1;
	aic_lvlidx = 0;
	memset(aic_smr, 0, sizeof(aic_smr));
	memset(aic_svr, 0, sizeof(aic_svr));
	memset(aic_level_stack, 0, sizeof(aic_level_stack));
	aic_level_stack[0] = -1;
}

static void aic_register_state(void)
{
	state_save_register_UINT32("arm_aic", 0, "irqs_enabled", &aic_irqs_enabled, 1);
	state_save_register_UINT32("arm_aic", 0, "irqs_pending", &aic_irqs_pending, 1);
	state_save_register_UINT32("arm_aic", 0, "current_irq_vector", &aic_current_irq_vector, 1);
	state_save_register_UINT32("arm_aic", 0, "current_firq_vector", &aic_current_firq_vector, 1);
	state_save_register_UINT32("arm_aic", 0, "status", &aic_status, 1);
	state_save_register_UINT32("arm_aic", 0, "core_status", &aic_core_status, 1);
	state_save_register_UINT32("arm_aic", 0, "spurious_vector", &aic_spurious_vector, 1);
	state_save_register_UINT32("arm_aic", 0, "debug", &aic_debug, 1);
	state_save_register_UINT32("arm_aic", 0, "fast_irqs", &aic_fast_irqs, 1);
	state_save_register_INT32("arm_aic", 0, "lvlidx", &aic_lvlidx, 1);
	state_save_register_INT32("arm_aic", 0, "level_stack", aic_level_stack, 9);
	state_save_register_UINT32("arm_aic", 0, "smr", aic_smr, 32);
	state_save_register_UINT32("arm_aic", 0, "svr", aic_svr, 32);
}

/***************************************************************************

  Video

***************************************************************************/

static struct tilemap *pgm2_fg_tilemap;
static struct tilemap *pgm2_bg_tilemap;
static UINT16 *pgm2_sprite_bitmap;		/* 512 x 256, 0x8000 = no sprite pixel */
static UINT8 *pgm2_sprites_mask;
static UINT8 *pgm2_sprites_colour;
static UINT32 pgm2_sprites_mask_mask;
static UINT32 pgm2_sprites_colour_mask;
static int pgm2_colour_banks;			/* kof98umh: only two of the four 128MB banks of colour data are populated */
static struct rectangle pgm2_spr_clip;
static UINT8 pgm2_sprite_line_used[256];	/* bit 0: sprites of priority 0 on the line, bit 1: of priority 1 */

/* the lines outside of the visible area are not drawn at all */
#define PGM2_SPRITE_PIXEL(palette_offset, rx, ry, pal) \
	if ((rx) >= pgm2_spr_clip.min_x && (rx) <= pgm2_spr_clip.max_x) \
		pgm2_sprite_bitmap[((ry) << 9) + (rx)] = (pgm2_sprites_colour[palette_offset] & 0x3f) + ((pal) * 0x40);

static UINT32 pgm2_popcount(UINT32 v)
{
	v = v - ((v >> 1) & 0x55555555);
	v = (v & 0x33333333) + ((v >> 2) & 0x33333333);
	return (((v + (v >> 4)) & 0x0f0f0f0f) * 0x01010101) >> 24;
}

static void pgm2_draw_sprite_chunk(UINT32 *palette_offset, int x, int realy, UINT16 pal, UINT32 maskdata,
		UINT32 zoomx_bits, int repeats, int *realxdraw, int realdraw_inc, int palette_inc)
{
	int xchunk, i;
	UINT32 poffs = *palette_offset;
	int rxd = *realxdraw;

	/* not zoomed, the usual case: one pixel for every bit of the mask (all the
	   bits kept when shrinking, or one repeat and no bit added when growing) */
	if ((repeats == 0 && zoomx_bits == 0xffffffff) || (repeats == 1 && zoomx_bits == 0))
	{
		int px = x + rxd;
		int last = px + 31 * realdraw_inc;
		int lo = (realdraw_inc > 0) ? px : last;
		int hi = (realdraw_inc > 0) ? last : px;

		if (hi < pgm2_spr_clip.min_x || lo > pgm2_spr_clip.max_x)
		{
			/* out of the screen: only step over the colour data */
			poffs = (poffs + palette_inc * (int)pgm2_popcount(maskdata)) & pgm2_sprites_colour_mask;
		}
		else
		{
			UINT16 *dst = &pgm2_sprite_bitmap[(realy << 9) + px];
			UINT16 palbase = pal * 0x40;
			int clipped = (lo < pgm2_spr_clip.min_x || hi > pgm2_spr_clip.max_x);

			if (palette_inc == -1)
			{
				/* from bit 0 up */
				for ( ; maskdata; maskdata >>= 1, dst += realdraw_inc, px += realdraw_inc)
				{
					if (maskdata & 1)
					{
						if (!clipped || (px >= pgm2_spr_clip.min_x && px <= pgm2_spr_clip.max_x))
							*dst = (pgm2_sprites_colour[poffs] & 0x3f) + palbase;
						poffs = (poffs - 1) & pgm2_sprites_colour_mask;
					}
				}
			}
			else
			{
				/* from bit 31 down */
				for ( ; maskdata; maskdata <<= 1, dst += realdraw_inc, px += realdraw_inc)
				{
					if (maskdata & 0x80000000)
					{
						if (!clipped || (px >= pgm2_spr_clip.min_x && px <= pgm2_spr_clip.max_x))
							*dst = (pgm2_sprites_colour[poffs] & 0x3f) + palbase;
						poffs = (poffs + 1) & pgm2_sprites_colour_mask;
					}
				}
			}
		}

		*palette_offset = poffs;
		*realxdraw = rxd + 32 * realdraw_inc;
		return;
	}

	for (xchunk = 0; xchunk < 32; xchunk++)
	{
		int pix, xzoombit;

		if (palette_inc == -1)
		{
			pix = (maskdata >> xchunk) & 1;
			xzoombit = (zoomx_bits >> xchunk) & 1;
		}
		else
		{
			pix = (maskdata >> (31 - xchunk)) & 1;
			xzoombit = (zoomx_bits >> (31 - xchunk)) & 1;
		}

		if (pix)
		{
			if (repeats != 0)	/* grow */
			{
				/* draw it the base number of times */
				for (i = 0; i < repeats; i++)
				{
					PGM2_SPRITE_PIXEL(poffs, x + rxd, realy, pal)
					rxd += realdraw_inc;
				}

				/* draw it again if zoom bit is set */
				if (xzoombit)
				{
					PGM2_SPRITE_PIXEL(poffs, x + rxd, realy, pal)
					rxd += realdraw_inc;
				}
			}
			else	/* shrink */
			{
				if (xzoombit)
				{
					PGM2_SPRITE_PIXEL(poffs, x + rxd, realy, pal)
					rxd += realdraw_inc;
				}
			}
			poffs = (poffs + palette_inc) & pgm2_sprites_colour_mask;
		}
		else
		{
			rxd += realdraw_inc * repeats;
			if (xzoombit)
				rxd += realdraw_inc;
		}
	}

	*palette_offset = poffs;
	*realxdraw = rxd;
}

static void pgm2_draw_sprite_line(UINT32 *mask_offset, UINT32 *palette_offset, int x, int realy,
		int flipx, int reverse, int sizex, UINT16 pal, int draw, UINT32 zoomx_bits, int xrepeats)
{
	int realxdraw = 0;
	int xdraw;

	if (flipx ^ reverse)
		realxdraw = (pgm2_popcount(zoomx_bits) * sizex) - 1;

	if (draw)
		pgm2_sprite_line_used[realy] |= (pal & 0x40) ? 2 : 1;

	for (xdraw = 0; xdraw < sizex; xdraw++)
	{
		const UINT8 *m = &pgm2_sprites_mask[*mask_offset];
		UINT32 maskdata = ((UINT32)m[0] << 24) | (m[1] << 16) | (m[2] << 8) | m[3];

		maskdata ^= pgm2_realspritekey;

		if (reverse)
			*mask_offset -= 4;
		else
			*mask_offset += 4;
		*mask_offset &= pgm2_sprites_mask_mask;

		if (draw && maskdata)
		{
			if (!flipx)
			{
				if (!reverse) pgm2_draw_sprite_chunk(palette_offset, x, realy, pal, maskdata, zoomx_bits, xrepeats, &realxdraw, 1, 1);
				else pgm2_draw_sprite_chunk(palette_offset, x, realy, pal, maskdata, zoomx_bits, xrepeats, &realxdraw, -1, -1);
			}
			else
			{
				if (!reverse) pgm2_draw_sprite_chunk(palette_offset, x, realy, pal, maskdata, zoomx_bits, xrepeats, &realxdraw, -1, 1);
				else pgm2_draw_sprite_chunk(palette_offset, x, realy, pal, maskdata, zoomx_bits, xrepeats, &realxdraw, 1, -1);
			}
		}
		else if (draw)
		{
			/* an empty chunk only moves the draw position */
			int step = (flipx ^ reverse) ? -1 : 1;
			realxdraw += step * (32 * xrepeats + (int)pgm2_popcount(zoomx_bits));
		}
		else
		{
			/* skipped line: only step over its colour data */
			if (!reverse)
				*palette_offset += pgm2_popcount(maskdata);
			else
				*palette_offset -= pgm2_popcount(maskdata);
			*palette_offset &= pgm2_sprites_colour_mask;
		}
	}
}

/* the sprites are drawn to their own bitmap at the start of the vblank */
static void pgm2_draw_sprites(void)
{
	int endoflist = -1;
	int i, y;

	pgm2_spr_clip = Machine->visible_area;

	/* clear the lines used by the last frame */
	for (y = 0; y < 256; y++)
	{
		if (pgm2_sprite_line_used[y])
		{
			UINT16 *dst = &pgm2_sprite_bitmap[y << 9];
			for (i = 0; i < 512; i++)
				*dst++ = 0x8000;
			pgm2_sprite_line_used[y] = 0;
		}
	}

	for (i = 0; i < 0x2000 / 4; i += 4)
	{
		if (pgm2_sp_videoram[i + 2] & 0x80000000)
		{
			endoflist = i;
			break;
		}
	}

	if (endoflist <= 0)
		return;

	for (i = 0; i < endoflist - 2; i += 4)
	{
		int x      =  pgm2_sp_videoram[i + 0] & 0x000007ff;
		int sy     = (pgm2_sp_videoram[i + 0] & 0x003ff800) >> 11;
		UINT16 pal = (pgm2_sp_videoram[i + 0] & 0x0fc00000) >> 22;
		int pri    = (pgm2_sp_videoram[i + 0] & 0x80000000) >> 31;
		/* 'disable': used for on/off flicker effects, and in the kov3 shops */
		int disable = (pgm2_sp_videoram[i + 0] & 0x40000000) >> 30;

		int sizex   =  pgm2_sp_videoram[i + 1] & 0x0000003f;
		int sizey   = (pgm2_sp_videoram[i + 1] & 0x00007fc0) >> 6;
		int flipx   = (pgm2_sp_videoram[i + 1] & 0x00800000) >> 23;
		/* more of a 'reverse entire drawing' flag than y-flip, but used for that purpose */
		int reverse = (pgm2_sp_videoram[i + 1] & 0x80000000) >> 31;
		int zoomx   = (pgm2_sp_videoram[i + 1] & 0x007f0000) >> 16;
		int zoomy   = (pgm2_sp_videoram[i + 1] & 0x7f000000) >> 24;

		UINT32 mask_offset = pgm2_sp_videoram[i + 2] << 1;
		UINT32 palette_offset = pgm2_sp_videoram[i + 3];

		/* use all the bits of zoom to lookup, probably why the table is copied 4x in RAM */
		UINT32 zoomy_bits = pgm2_sp_zoom[zoomy];
		UINT32 zoomx_bits = pgm2_sp_zoom[zoomx];

		/* but use these bits as the scale factor */
		int xrepeats = (zoomx & 0x60) >> 5;
		int yrepeats = (zoomy & 0x60) >> 5;

		int realy, sourceline, ydraw, r;

		if (disable)
			continue;

		if (x & 0x400) x -= 0x800;
		if (sy & 0x400) sy -= 0x800;

		if (reverse)
			mask_offset -= 2;

		/* kof98umh: banks 0 and 2 are kept one after the other */
		if (pgm2_colour_banks)
			palette_offset = ((palette_offset >> 1) & 0x08000000) | (palette_offset & 0x07ffffff);

		mask_offset &= pgm2_sprites_mask_mask;
		palette_offset &= pgm2_sprites_colour_mask;

		pal |= (pri << 6);	/* encode priority with the palette for manual mixing later */

		realy = sy;
		sourceline = 0;

		for (ydraw = 0; ydraw < sizey; sourceline++, ydraw++)
		{
			int zoomy_bit = (zoomy_bits >> (sourceline & 0x1f)) & 1;

			/* store these for when we need to draw a line twice */
			UINT32 pre_palette_offset = palette_offset;
			UINT32 pre_mask_offset = mask_offset;

			if (yrepeats != 0)	/* grow */
			{
				for (r = 0; r < yrepeats; r++)
				{
					/* draw it the base number of times */
					palette_offset = pre_palette_offset;
					mask_offset = pre_mask_offset;
					pgm2_draw_sprite_line(&mask_offset, &palette_offset, x, realy, flipx, reverse, sizex, pal,
							realy >= pgm2_spr_clip.min_y && realy <= pgm2_spr_clip.max_y, zoomx_bits, xrepeats);
					realy++;
				}

				if (zoomy_bit)	/* draw it again if zoom bit is set */
				{
					palette_offset = pre_palette_offset;
					mask_offset = pre_mask_offset;
					pgm2_draw_sprite_line(&mask_offset, &palette_offset, x, realy, flipx, reverse, sizex, pal,
							realy >= pgm2_spr_clip.min_y && realy <= pgm2_spr_clip.max_y, zoomx_bits, xrepeats);
					realy++;
				}
			}
			else	/* shrink */
			{
				pgm2_draw_sprite_line(&mask_offset, &palette_offset, x, realy, flipx, reverse, sizex, pal,
						realy >= pgm2_spr_clip.min_y && realy <= pgm2_spr_clip.max_y, zoomx_bits, xrepeats);

				if (zoomy_bit)
					realy++;
			}
		}
	}
}

static void pgm2_copy_sprites_from_bitmap(struct mame_bitmap *bitmap, const struct rectangle *cliprect, int pri)
{
	const pen_t *paldata = &Machine->pens[PGM2_SP_PALBASE];
	int x, y;

	int used = pri ? 2 : 1;

	pri <<= 12;

	for (y = cliprect->min_y; y <= cliprect->max_y; y++)
	{
		const UINT16 *src = &pgm2_sprite_bitmap[y << 9];
		UINT16 *dst = (UINT16 *)bitmap->line[y];

		if (!(pgm2_sprite_line_used[y] & used))
			continue;

		for (x = cliprect->min_x; x <= cliprect->max_x; x++)
		{
			UINT16 pix = src[x];

			if (pix != 0x8000 && (pix & 0x1000) == pri)
				dst[x] = paldata[pix & 0xfff];
		}
	}
}

static WRITE32_HANDLER( pgm2_fg_videoram_w )
{
	COMBINE_DATA(&pgm2_fg_videoram[offset]);
	tilemap_mark_tile_dirty(pgm2_fg_tilemap, offset);
}

static WRITE32_HANDLER( pgm2_bg_videoram_w )
{
	COMBINE_DATA(&pgm2_bg_videoram[offset]);
	tilemap_mark_tile_dirty(pgm2_bg_tilemap, offset);
}

static void get_fg_tile_info(int tile_index)
{
	int tileno = pgm2_fg_videoram[tile_index] & 0x0003ffff;
	int colour = (pgm2_fg_videoram[tile_index] & 0x007c0000) >> 18;	/* 5 bits */
	int flipxy = (pgm2_fg_videoram[tile_index] & 0x01800000) >> 23;

	SET_TILE_INFO(0, tileno, colour, TILE_FLIPXY(flipxy))
}

static void get_bg_tile_info(int tile_index)
{
	int tileno = pgm2_bg_videoram[tile_index] & 0x0003ffff;
	int colour = (pgm2_bg_videoram[tile_index] & 0x003c0000) >> 18;	/* 4 bits */
	int flipxy = (pgm2_bg_videoram[tile_index] & 0x01800000) >> 23;

	SET_TILE_INFO(1, tileno, colour, TILE_FLIPXY(flipxy))
}

/* xRGB 888 */
static void pgm2_set_colour(int pen, data32_t data)
{
	palette_set_color(pen, (data >> 16) & 0xff, (data >> 8) & 0xff, data & 0xff);
}

static WRITE32_HANDLER( pgm2_sp_palette_w )
{
	COMBINE_DATA(&pgm2_sp_paletteram[offset]);
	pgm2_set_colour(PGM2_SP_PALBASE + offset, pgm2_sp_paletteram[offset]);
}

static WRITE32_HANDLER( pgm2_bg_palette_w )
{
	COMBINE_DATA(&pgm2_bg_paletteram[offset]);
	pgm2_set_colour(PGM2_BG_PALBASE + offset, pgm2_bg_paletteram[offset]);
}

static WRITE32_HANDLER( pgm2_tx_palette_w )
{
	COMBINE_DATA(&pgm2_tx_paletteram[offset]);
	pgm2_set_colour(PGM2_TX_PALBASE + offset, pgm2_tx_paletteram[offset]);
}

static VIDEO_START( pgm2 )
{
	pgm2_sprites_mask = memory_region(REGION_GFX3);
	pgm2_sprites_mask_mask = memory_region_length(REGION_GFX3) - 1;
	pgm2_sprites_colour = memory_region(REGION_GFX4);
	pgm2_sprites_colour_mask = memory_region_length(REGION_GFX4) - 1;

	pgm2_sprite_bitmap = auto_malloc(512 * 256 * sizeof(UINT16));
	if (!pgm2_sprite_bitmap)
		return 1;
	memset(pgm2_sprite_line_used, 0xff, sizeof(pgm2_sprite_line_used));	/* the first frame clears it all */

	pgm2_fg_tilemap = tilemap_create(get_fg_tile_info, tilemap_scan_rows, TILEMAP_TRANSPARENT, 8, 8, 96, 64);
	pgm2_bg_tilemap = tilemap_create(get_bg_tile_info, tilemap_scan_rows, TILEMAP_TRANSPARENT, 32, 32, 64, 32);
	if (!pgm2_fg_tilemap || !pgm2_bg_tilemap)
		return 1;

	tilemap_set_transparent_pen(pgm2_fg_tilemap, 0);
	tilemap_set_transparent_pen(pgm2_bg_tilemap, 0);
	tilemap_set_scroll_rows(pgm2_bg_tilemap, 32 * 32);

	return 0;
}

static VIDEO_UPDATE( pgm2 )
{
	data32_t bgscroll = pgm2_vidregs[0x00 / 4];
	data32_t fgscroll = pgm2_vidregs[0x08 / 4];
	int y;

	tilemap_set_scrollx(pgm2_fg_tilemap, 0, fgscroll & 0xffff);
	tilemap_set_scrolly(pgm2_fg_tilemap, 0, fgscroll >> 16);
	tilemap_set_scrolly(pgm2_bg_tilemap, 0, bgscroll >> 16);

	for (y = cliprect->min_y; y <= cliprect->max_y; y++)
	{
		int linescroll = (y & 1) ? (pgm2_lineram[y >> 1] >> 16) : (pgm2_lineram[y >> 1] & 0xffff);
		tilemap_set_scrollx(pgm2_bg_tilemap, (y + (bgscroll >> 16)) & 0x3ff, (bgscroll & 0xffff) + linescroll);
	}

	fillbitmap(bitmap, Machine->pens[PGM2_BG_PALBASE], cliprect);

	pgm2_copy_sprites_from_bitmap(bitmap, cliprect, 1);
	tilemap_draw(bitmap, cliprect, pgm2_bg_tilemap, 0, 0);
	pgm2_copy_sprites_from_bitmap(bitmap, cliprect, 0);
	tilemap_draw(bitmap, cliprect, pgm2_fg_tilemap, 0, 0);
}

/***************************************************************************

  Machine

***************************************************************************/

/* checked on startup, or doesn't boot */
static READ32_HANDLER( pgm2_unk_startup_r )
{
	return 0x00000180;
}

static READ32_HANDLER( pgm2_rtc_r )
{
	/* the value is relative: the game adds a base time kept in the SRAM */
	double now = timer_get_time();

	return (UINT32)now;
}

/* the key of the external program: one byte per address */
static READ32_HANDLER( pgm2_encryption_r )
{
	const UINT8 *t = &pgm2_encryption_table[offset * 4];
	return t[0] | (t[1] << 8) | (t[2] << 16) | ((data32_t)t[3] << 24);
}

static WRITE32_HANDLER( pgm2_encryption_w )
{
	UINT8 *t = &pgm2_encryption_table[offset * 4];

	if (ACCESSING_LSB32)			t[0] = data;
	if (!(mem_mask & 0x0000ff00))	t[1] = data >> 8;
	if (!(mem_mask & 0x00ff0000))	t[2] = data >> 16;
	if (ACCESSING_MSB32)			t[3] = data >> 24;
}

static void pgm2_decrypt_program(void)
{
	if (pgm2_has_romboard_ram)
	{
		/* the ROM at 0x200000 gets decrypted as if it was there, even if the game
		   has already copied it to the RAM, where it is properly decrypted */
		igs036_decrypt_rom32(pgm2_encryption_table, pgm2_mainrom, pgm2_mainrom_size, 0x200000);
	}
	else
		igs036_decrypt_rom32(pgm2_encryption_table, pgm2_mainrom, pgm2_mainrom_size, 0);
}

static WRITE32_HANDLER( pgm2_encryption_do_w )
{
	if (pgm2_has_romboard_ram)
		igs036_decrypt_rom32(pgm2_encryption_table, pgm2_romboard_ram, 0x200000, 0);
	pgm2_decrypt_program();
	pgm2_has_decrypted = 1;
}

/* the shared RAM of the MCU: bytes on bits 0-7 and 16-23, two banks */
static READ32_HANDLER( pgm2_shareram_r )
{
	const UINT8 *s = &pgm2_shareram[offset * 2 + (pgm2_share_bank & 1) * 128];
	return s[0] | (s[1] << 16);
}

static WRITE32_HANDLER( pgm2_shareram_w )
{
	UINT8 *s = &pgm2_shareram[offset * 2 + (pgm2_share_bank & 1) * 128];

	if (ACCESSING_LSB32)			s[0] = data;
	if (!(mem_mask & 0x00ff0000))	s[1] = data >> 16;
}

/***************************************************************************

  IC cards (pgm2_memcard.cpp in current MAME)

  One card per player, kept with the SRAM in the NVRAM file and created
  from the blank card of the game. The "IC Cards" switch of the driver
  inserts or removes the four cards; the sets without a blank card (the
  Oversea and Japan Oriental Legend 2, DoDonPachi Dai-Ou-Jou Tamashii) do
  not use them.

***************************************************************************/

static int pgm2_card_present(int card)
{
	return (readinputport(4) & 1) && memory_region(REGION_USER3);
}

static void pgm2_card_auth(int card, UINT8 p1, UINT8 p2, UINT8 p3)
{
	UINT8 *security = &pgm2_card_data[card][0x104];

	if (security[0] & 7)
	{
		if (security[1] == p1 && security[2] == p2 && security[3] == p3)
		{
			pgm2_card_authenticated[card] = 1;
			security[0] = 7;
		}
		else
		{
			pgm2_card_authenticated[card] = 0;
			security[0] >>= 1;	/* hacky */
			if (security[0] & 7)
				usrintf_showmessage("Wrong IC Card password !!!");
			else
				usrintf_showmessage("Wrong IC Card password, card was locked!!!");
		}
	}
}

static void pgm2_card_write(int card, int offset, UINT8 data)
{
	offset &= 0xff;
	if (pgm2_card_authenticated[card] && (offset >= 0x20 || (pgm2_card_data[card][0x100 + (offset >> 3)] & (1 << (offset & 7)))))
		pgm2_card_data[card][offset] = data;
}

static UINT8 pgm2_card_read_sec(int card, int offset)
{
	if (!pgm2_card_authenticated[card])
		return 0xff;	/* guess */
	return pgm2_card_data[card][0x104 + offset];
}

static void pgm2_mcu_interrupt(int param)
{
	aic_set_irq(3, ASSERT_LINE);
}

/* "MPU" MCU HLE: the command delays are far from correct, the results are
   probably incorrect except for the explicitly checked bytes */
static void pgm2_mcu_command(int is_command)
{
	UINT8 cmd = pgm2_mcu_regs[0] & 0xff;

	if (is_command)
	{
		UINT8 status = 0xf7;	/* "command accepted" status */
		UINT8 arg1 = pgm2_mcu_regs[0] >> 8;
		UINT8 arg2 = pgm2_mcu_regs[0] >> 16;
		UINT8 arg3 = pgm2_mcu_regs[0] >> 24;
		int card = arg1 & 3;
		int i;

		pgm2_mcu_last_cmd = cmd;
		switch (cmd)
		{
			case 0xf6:	/* get result */
				pgm2_mcu_regs[3] = pgm2_mcu_result0;
				pgm2_mcu_regs[4] = pgm2_mcu_result1;
				pgm2_mcu_last_cmd = 0;
				break;

			case 0xe0:	/* command port test */
				pgm2_mcu_result0 = pgm2_mcu_regs[0];
				pgm2_mcu_result1 = pgm2_mcu_regs[1];
				break;

			case 0xe1:	/* shared RAM access (unimplemented) */
			{
				/* the CPU and the MCU access different banks at the same time */
				UINT8 mode = pgm2_mcu_regs[0] >> 16;	/* 0 - ???, 1 - read, 2 - write */
				UINT8 fill = pgm2_mcu_regs[0] >> 24;
				if (mode == 2)
				{
					/* where is offset ? so far assume this command fill whole page */
					memset(&pgm2_shareram[(~pgm2_share_bank & 1) * 128], fill, 128);
				}
				pgm2_mcu_result0 = cmd;
				pgm2_mcu_result1 = 0;
				break;
			}

			/* C0-C9 commands are the IC card RW comms. result: F7 - ok, F4 - no card */
			case 0xc0:	/* insert card or/and check card presence */
			case 0xc1:	/* check ready/busy ? */
				if (!pgm2_card_present(card))
					status = 0xf4;
				pgm2_mcu_result0 = cmd;
				break;

			case 0xc2:	/* read data to shared RAM */
				for (i = 0; i < arg3; i++)
				{
					if (pgm2_card_present(card))
						pgm2_shareram[((i & 0x7f) + (~pgm2_share_bank & 1) * 128)] = pgm2_card_data[card][(arg2 + i) & 0xff];
					else
						status = 0xf4;
				}
				pgm2_mcu_result0 = cmd;
				break;

			case 0xc3:	/* save data from shared RAM */
				for (i = 0; i < arg3; i++)
				{
					if (pgm2_card_present(card))
						pgm2_card_write(card, arg2 + i, pgm2_shareram[(i & 0x7f) + (~pgm2_share_bank & 1) * 128]);
					else
						status = 0xf4;
				}
				pgm2_mcu_result0 = cmd;
				break;

			case 0xc4:	/* presumable read security mem (password only?) */
				if (pgm2_card_present(card))
					pgm2_mcu_result1 = pgm2_card_read_sec(card, 1) | (pgm2_card_read_sec(card, 2) << 8) | (pgm2_card_read_sec(card, 3) << 16);
				else
					status = 0xf4;
				pgm2_mcu_result0 = cmd;
				break;

			case 0xc5:	/* write security mem */
				if (pgm2_card_present(card))
				{
					if (pgm2_card_authenticated[card])
						pgm2_card_data[card][0x104 + (arg2 & 3)] = arg3;
				}
				else
					status = 0xf4;
				pgm2_mcu_result0 = cmd;
				break;

			case 0xc6:	/* presumable write protection mem */
				if (pgm2_card_present(card))
				{
					if (pgm2_card_authenticated[card])
						pgm2_card_data[card][0x100 + (arg2 & 3)] &= arg3;
				}
				else
					status = 0xf4;
				pgm2_mcu_result0 = cmd;
				break;

			case 0xc7:	/* read protection mem */
				if (pgm2_card_present(card))
				{
					const UINT8 *prot = &pgm2_card_data[card][0x100];
					pgm2_mcu_result1 = prot[0] | (prot[1] << 8) | (prot[2] << 16) | ((UINT32)prot[3] << 24);
				}
				else
					status = 0xf4;
				pgm2_mcu_result0 = cmd;
				break;

			case 0xc8:	/* write data mem */
				if (pgm2_card_present(card))
					pgm2_card_write(card, arg2, arg3);
				else
					status = 0xf4;
				pgm2_mcu_result0 = cmd;
				break;

			case 0xc9:	/* card authentication */
				if (pgm2_card_present(card))
					pgm2_card_auth(card, arg2, arg3, pgm2_mcu_regs[1] & 0xff);
				else
					status = 0xf4;
				pgm2_mcu_result0 = cmd;
				break;

			default:
				logerror("MCU unknown command %08x %08x\n", pgm2_mcu_regs[0], pgm2_mcu_regs[1]);
				status = 0xf4;	/* error */
				break;
		}
		pgm2_mcu_regs[3] = (pgm2_mcu_regs[3] & 0xff00ffff) | (status << 16);
		timer_adjust(pgm2_mcu_timer, TIME_IN_MSEC(1), 0, 0);
	}
	else	/* next step */
	{
		if (pgm2_mcu_last_cmd)
		{
			pgm2_mcu_regs[3] = (pgm2_mcu_regs[3] & 0xff00ffff) | 0x00f20000;	/* "command done and return data" status */
			timer_adjust(pgm2_mcu_timer, TIME_IN_USEC(100), 0, 0);
			pgm2_mcu_last_cmd = 0;
		}
	}
}

static READ32_HANDLER( pgm2_mcu_r )
{
	return pgm2_mcu_regs[(offset >> 15) & 7];
}

static WRITE32_HANDLER( pgm2_mcu_w )
{
	int reg = (offset >> 15) & 7;

	COMBINE_DATA(&pgm2_mcu_regs[reg]);

	if (reg == 2 && pgm2_mcu_regs[2])	/* irq to mcu */
		pgm2_mcu_command(1);
	if (reg == 5 && pgm2_mcu_regs[5])	/* ack to mcu (written at the end of irq handler routine) */
	{
		pgm2_mcu_command(0);
		aic_set_irq(3, CLEAR_LINE);
	}
}

/***************************************************************************

  KOV3 module

  The KOV3 ROM board uses a module instead of the program ROM, a tiny PCB
  with an IC stamped "HW1" (FPGA, CPLD or ASIC) and a BGA flash ROM. It uses
  a few pins for serial comms (wired to the IGS036 GPIO) and it returns
  scrambled data until it is unlocked:
   1) send via serial 0x0d and a 64bit xor_value, result must be A3A3A3A36D6D6D6D
   2) send via serial 0x25 and a 64bit xor_value, result is 64bit key^xor_value
   3) read the first 0x10 bytes of the ROM area (scrambled at this point)
   4) write the "key" to the ROM area, with two 16bit writes
   5) write a static sequence of 4 words to the ROM area: the next 4 reads
      return the checksum^key parts instead of the ROM data
   6) read the checksum from the ROM area 10000002-10000009
   7) read the first 0x10 bytes of the ROM area again, they must differ
   8) sum the whole ROM, the result must match key^checksum

  As in current MAME: the address and data xor values are not derived from
  the keys, they are known for each program revision.

***************************************************************************/

static UINT16 pgm2_mainrom_word(UINT32 i)
{
	return pgm2_mainrom[i >> 1] >> ((i & 1) * 16);
}

static void pgm2_decrypt_kov3_module(UINT32 addrxor, UINT16 dataxor)
{
	UINT32 words = pgm2_mainrom_size / 2;
	UINT16 *buffer = malloc(words * sizeof(UINT16));
	UINT32 i;

	if (!buffer)
		return;

	for (i = 0; i < words; i++)
		buffer[i] = pgm2_mainrom_word(i ^ addrxor) ^ dataxor;
	for (i = 0; i < words; i += 2)
		pgm2_mainrom[i >> 1] = buffer[i] | ((data32_t)buffer[i + 1] << 16);

	free(buffer);
	pgm2_has_decrypted_kov3_module = 1;
}

static void pgm2_module_clk_w(int state)
{
	int i;

	if (pgm2_module_prev_state != state && !state)
	{
		if (pgm2_module_clk_cnt < 80)
		{
			int offs = pgm2_module_clk_cnt / 8;
			int bit = (pgm2_module_clk_cnt & 7) ^ 7;

			pgm2_module_rcv_buf[offs] &= ~(1 << bit);
			pgm2_module_rcv_buf[offs] |= pgm2_module_in_latch << bit;

			++pgm2_module_clk_cnt;
			if (pgm2_module_clk_cnt >= 80)
			{
				switch (pgm2_module_rcv_buf[0])
				{
					case 0x0d:	/* init or status check */
						pgm2_module_send_buf[0] = pgm2_module_send_buf[1] = pgm2_module_send_buf[2] = pgm2_module_send_buf[3] = 0xa3;
						pgm2_module_send_buf[4] = pgm2_module_send_buf[5] = pgm2_module_send_buf[6] = pgm2_module_send_buf[7] = 0x6d;
						break;
					case 0x25:	/* get key */
						for (i = 0; i < 8; i++)
							pgm2_module_send_buf[i] = pgm2_module_key->key[i ^ 3] ^ pgm2_module_rcv_buf[i + 1];
						break;
					default:
						logerror("unknown FPGA command %02X!\n", pgm2_module_rcv_buf[0]);
						break;
				}

				pgm2_module_send_buf[8] = 0;
				for (i = 0; i < 8; i++)	/* sum reply bytes */
					pgm2_module_send_buf[8] += pgm2_module_send_buf[i];
			}
		}
		else
		{
			int offs = (pgm2_module_clk_cnt - 80) / 8;
			int bit = (pgm2_module_clk_cnt & 7) ^ 7;

			pgm2_module_out_latch = (pgm2_module_send_buf[offs] >> bit) & 1;
			++pgm2_module_clk_cnt;
			if (pgm2_module_clk_cnt >= 152)
				pgm2_module_clk_cnt = 0;
		}
	}
	pgm2_module_prev_state = state;
}

static UINT16 pgm2_module_rom_word_r(UINT32 offset)
{
	if (pgm2_module_sum_read && offset > 0 && offset < 5)	/* checksum read mode */
	{
		UINT32 offs = ((offset - 1) * 2) ^ 2;

		if (offset == 4)
			pgm2_module_sum_read = 0;
		return (pgm2_module_key->sum[offs] ^ pgm2_module_key->key[offs]) | ((pgm2_module_key->sum[offs + 1] ^ pgm2_module_key->key[offs + 1]) << 8);
	}
	return pgm2_mainrom_word(offset);
}

static void pgm2_module_rom_word_w(UINT32 offset, UINT16 data)
{
	UINT32 dec_val = ((pgm2_module_key->key[0] | (pgm2_module_key->key[1] << 8) | (pgm2_module_key->key[2] << 16)) >> 6) & 0xffff;

	if (data == dec_val)
	{
		/* might be wrong and normal data access enabled only after whole sequence complete */
		pgm2_decrypt_kov3_module(pgm2_module_key->addr_xor, pgm2_module_key->data_xor);
	}
	else if (data == 0x00c2)	/* checksum read mode enable, step 1 and 4 */
		pgm2_module_sum_read = 1;
}

/* 0x10000000-0x1000000f */
static READ32_HANDLER( pgm2_module_rom_r )
{
	data32_t res = 0;

	if (ACCESSING_LSW32)			res |= pgm2_module_rom_word_r(offset * 2);
	if (!(mem_mask & 0xffff0000))	res |= (data32_t)pgm2_module_rom_word_r(offset * 2 + 1) << 16;
	return res;
}

static WRITE32_HANDLER( pgm2_module_rom_w )
{
	if (ACCESSING_LSW32)			pgm2_module_rom_word_w(offset * 2, data & 0xffff);
	if (!(mem_mask & 0xffff0000))	pgm2_module_rom_word_w(offset * 2 + 1, data >> 16);
}

/* very primitive Atmel ARM PIO simulation */
static void pgm2_pio_update(void)
{
	pgm2_module_in_latch = (pgm2_pio_out_data & 0x100) ? 1 : 0;
	pgm2_module_clk_w((pgm2_pio_out_data & 0x200) ? 1 : 0);
}

static WRITE32_HANDLER( pgm2_pio_sodr_w )
{
	pgm2_pio_out_data |= data & ~mem_mask;
	pgm2_pio_update();
}

static WRITE32_HANDLER( pgm2_pio_codr_w )
{
	pgm2_pio_out_data &= ~(data & ~mem_mask);
	pgm2_pio_update();
}

static READ32_HANDLER( pgm2_pio_pdsr_r )
{
	return pgm2_module_out_latch << 8;	/* fpga data read and status (bit 7, must be 0) */
}

/* 0x30120000: scroll registers, video mode, vblank ack, MCU RAM bank, sprite key */
static READ32_HANDLER( pgm2_vidregs_r )
{
	return pgm2_vidregs[offset];
}

static WRITE32_HANDLER( pgm2_vidregs_w )
{
	COMBINE_DATA(&pgm2_vidregs[offset]);

	switch (offset * 4)
	{
		case 0x0c:	/* video mode */
			switch ((pgm2_vidregs[offset] >> 16) & 3)
			{
				case 0x00:	set_visible_area(0, 320 - 1, 0, 240 - 1); break;
				case 0x01:	set_visible_area(0, 448 - 1, 0, 224 - 1); break;
				case 0x02:	set_visible_area(0, 512 - 1, 0, 240 - 1); break;
			}
			break;

		case 0x18:	/* vblank ack */
			if (ACCESSING_LSW32)
				aic_set_irq(12, CLEAR_LINE);
			break;

		case 0x30:	/* MCU shared RAM bank, at 0x30120032 */
			if (!(mem_mask & 0xffff0000))
				pgm2_share_bank = pgm2_vidregs[offset] >> 16;
			break;

		case 0x38:	/* key of the sprite mask data */
			pgm2_spritekey = pgm2_vidregs[offset];
			pgm2_realspritekey = BITSWAP32(pgm2_spritekey ^ 0x90055555, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31);
			break;
	}
}

static READ32_HANDLER( pgm2_lineram_r )
{
	return pgm2_lineram[offset & 0xff];
}

static WRITE32_HANDLER( pgm2_lineram_w )
{
	COMBINE_DATA(&pgm2_lineram[offset & 0xff]);
}

static READ32_HANDLER( pgm2_inputs0_r )
{
	return readinputport(0) | (readinputport(1) << 16);
}

static READ32_HANDLER( pgm2_inputs1_r )
{
	return readinputport(2) | (readinputport(3) << 16);
}

/* YMZ774: one register per byte */
static READ32_HANDLER( pgm2_ymz774_r )
{
	data32_t res = 0;

	if (!(mem_mask & 0x0000ff00))	res |= ymz774_r(1) << 8;
	if (ACCESSING_MSB32)			res |= (data32_t)ymz774_r(3) << 24;
	return res;
}

static WRITE32_HANDLER( pgm2_ymz774_w )
{
	if (ACCESSING_LSB32)			ymz774_w(0, data & 0xff);
	if (!(mem_mask & 0x0000ff00))	ymz774_w(1, (data >> 8) & 0xff);
	if (!(mem_mask & 0x00ff0000))	ymz774_w(2, (data >> 16) & 0xff);
	if (ACCESSING_MSB32)			ymz774_w(3, (data >> 24) & 0xff);
}

static ADDRESS_MAP_START( pgm2_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x00003fff) AM_READWRITE(MRA32_ROM, MWA32_ROM)			/* internal ROM */
	AM_RANGE(0x02000000, 0x0200ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_sram)			/* 'battery RAM' (in CPU?) */
	AM_RANGE(0x03600000, 0x036bffff) AM_READWRITE(pgm2_mcu_r, pgm2_mcu_w)
	AM_RANGE(0x03900000, 0x03900003) AM_READ(pgm2_inputs0_r)
	AM_RANGE(0x03a00000, 0x03a00003) AM_READ(pgm2_inputs1_r)
	AM_RANGE(0x10000000, 0x10ffffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)		/* external ROM */
	AM_RANGE(0x20000000, 0x2007ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_mainram)
	AM_RANGE(0x30000000, 0x30001fff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_sp_videoram)			/* spriteram ('move' RAM in test mode) */
	AM_RANGE(0x30020000, 0x30021fff) AM_READWRITE(MRA32_RAM, pgm2_bg_videoram_w) AM_BASE(&pgm2_bg_videoram)
	AM_RANGE(0x30040000, 0x30045fff) AM_READWRITE(MRA32_RAM, pgm2_fg_videoram_w) AM_BASE(&pgm2_fg_videoram)
	AM_RANGE(0x30060000, 0x30063fff) AM_READWRITE(MRA32_RAM, pgm2_sp_palette_w) AM_BASE(&pgm2_sp_paletteram)
	AM_RANGE(0x30080000, 0x30081fff) AM_READWRITE(MRA32_RAM, pgm2_bg_palette_w) AM_BASE(&pgm2_bg_paletteram)
	AM_RANGE(0x300a0000, 0x300a07ff) AM_READWRITE(MRA32_RAM, pgm2_tx_palette_w) AM_BASE(&pgm2_tx_paletteram)
	AM_RANGE(0x300c0000, 0x300c01ff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_sp_zoom)	/* sprite zoom table - it uploads the same data 4x */
	AM_RANGE(0x300e0000, 0x300effff) AM_READWRITE(pgm2_lineram_r, pgm2_lineram_w)
	AM_RANGE(0x30100000, 0x301000ff) AM_READWRITE(pgm2_shareram_r, pgm2_shareram_w)
	AM_RANGE(0x30120000, 0x3012003f) AM_READWRITE(pgm2_vidregs_r, pgm2_vidregs_w)
	AM_RANGE(0x40000000, 0x40000003) AM_READWRITE(pgm2_ymz774_r, pgm2_ymz774_w)
	/* internal IGS036: standard ATMEL peripherals followed by custom bits */
	AM_RANGE(0xfffff000, 0xfffff14b) AM_READWRITE(aic_r, aic_w)
	AM_RANGE(0xfffffa0c, 0xfffffa0f) AM_READ(pgm2_unk_startup_r)	/* written 0, then 0x1c, then expected to return (result&0x180)==0x180, then written 0x7c */
	AM_RANGE(0xfffffc00, 0xfffffcff) AM_READWRITE(pgm2_encryption_r, pgm2_encryption_w)
	AM_RANGE(0xfffffd28, 0xfffffd2b) AM_READ(pgm2_rtc_r)
	AM_RANGE(0xfffff430, 0xfffff437) AM_WRITE(MWA32_NOP)			/* PIO, often */
	AM_RANGE(0xfffffa08, 0xfffffa0b) AM_WRITE(pgm2_encryption_do_w)	/* after uploading the encryption table */
ADDRESS_MAP_END

/* kov3: the program module */
static ADDRESS_MAP_START( pgm2_module_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x00003fff) AM_READWRITE(MRA32_ROM, MWA32_ROM)			/* internal ROM */
	AM_RANGE(0x02000000, 0x0200ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_sram)			/* 'battery RAM' (in CPU?) */
	AM_RANGE(0x03600000, 0x036bffff) AM_READWRITE(pgm2_mcu_r, pgm2_mcu_w)
	AM_RANGE(0x03900000, 0x03900003) AM_READ(pgm2_inputs0_r)
	AM_RANGE(0x03a00000, 0x03a00003) AM_READ(pgm2_inputs1_r)
	AM_RANGE(0x10000000, 0x1000000f) AM_READ(pgm2_module_rom_r)
	AM_RANGE(0x10000010, 0x10ffffff) AM_READ(MRA32_BANK1)		/* external ROM */
	AM_RANGE(0x20000000, 0x2007ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_mainram)
	AM_RANGE(0x30000000, 0x30001fff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_sp_videoram)			/* spriteram ('move' RAM in test mode) */
	AM_RANGE(0x30020000, 0x30021fff) AM_READWRITE(MRA32_RAM, pgm2_bg_videoram_w) AM_BASE(&pgm2_bg_videoram)
	AM_RANGE(0x30040000, 0x30045fff) AM_READWRITE(MRA32_RAM, pgm2_fg_videoram_w) AM_BASE(&pgm2_fg_videoram)
	AM_RANGE(0x30060000, 0x30063fff) AM_READWRITE(MRA32_RAM, pgm2_sp_palette_w) AM_BASE(&pgm2_sp_paletteram)
	AM_RANGE(0x30080000, 0x30081fff) AM_READWRITE(MRA32_RAM, pgm2_bg_palette_w) AM_BASE(&pgm2_bg_paletteram)
	AM_RANGE(0x300a0000, 0x300a07ff) AM_READWRITE(MRA32_RAM, pgm2_tx_palette_w) AM_BASE(&pgm2_tx_paletteram)
	AM_RANGE(0x300c0000, 0x300c01ff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_sp_zoom)	/* sprite zoom table - it uploads the same data 4x */
	AM_RANGE(0x300e0000, 0x300effff) AM_READWRITE(pgm2_lineram_r, pgm2_lineram_w)
	AM_RANGE(0x30100000, 0x301000ff) AM_READWRITE(pgm2_shareram_r, pgm2_shareram_w)
	AM_RANGE(0x30120000, 0x3012003f) AM_READWRITE(pgm2_vidregs_r, pgm2_vidregs_w)
	AM_RANGE(0x40000000, 0x40000003) AM_READWRITE(pgm2_ymz774_r, pgm2_ymz774_w)
	/* internal IGS036: standard ATMEL peripherals followed by custom bits */
	AM_RANGE(0xfffff000, 0xfffff14b) AM_READWRITE(aic_r, aic_w)
	AM_RANGE(0xfffff43c, 0xfffff43f) AM_READ(pgm2_pio_pdsr_r)
	AM_RANGE(0xfffffa0c, 0xfffffa0f) AM_READ(pgm2_unk_startup_r)	/* written 0, then 0x1c, then expected to return (result&0x180)==0x180, then written 0x7c */
	AM_RANGE(0xfffffc00, 0xfffffcff) AM_READWRITE(pgm2_encryption_r, pgm2_encryption_w)
	AM_RANGE(0xfffffd28, 0xfffffd2b) AM_READ(pgm2_rtc_r)
	AM_RANGE(0x10000000, 0x107fffff) AM_WRITE(pgm2_module_rom_w)
	AM_RANGE(0x10800000, 0x10ffffff) AM_WRITE(MWA32_ROM)
	AM_RANGE(0xfffff430, 0xfffff433) AM_WRITE(pgm2_pio_sodr_w)
	AM_RANGE(0xfffff434, 0xfffff437) AM_WRITE(pgm2_pio_codr_w)
	AM_RANGE(0xfffffa08, 0xfffffa0b) AM_WRITE(pgm2_encryption_do_w)	/* after uploading the encryption table */
ADDRESS_MAP_END

/* ddpdojt: 2MB of RAM, then the ROM */
static ADDRESS_MAP_START( pgm2_ramrom_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x00003fff) AM_READWRITE(MRA32_ROM, MWA32_ROM)
	AM_RANGE(0x02000000, 0x0200ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_sram)
	AM_RANGE(0x03600000, 0x036bffff) AM_READWRITE(pgm2_mcu_r, pgm2_mcu_w)
	AM_RANGE(0x03900000, 0x03900003) AM_READ(pgm2_inputs0_r)
	AM_RANGE(0x03a00000, 0x03a00003) AM_READ(pgm2_inputs1_r)
	AM_RANGE(0x10000000, 0x101fffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_romboard_ram)
	AM_RANGE(0x10200000, 0x103fffff) AM_READWRITE(MRA32_BANK1, MWA32_ROM)		/* external ROM */
	AM_RANGE(0x20000000, 0x2007ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_mainram)
	AM_RANGE(0x30000000, 0x30001fff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_sp_videoram)
	AM_RANGE(0x30020000, 0x30021fff) AM_READWRITE(MRA32_RAM, pgm2_bg_videoram_w) AM_BASE(&pgm2_bg_videoram)
	AM_RANGE(0x30040000, 0x30045fff) AM_READWRITE(MRA32_RAM, pgm2_fg_videoram_w) AM_BASE(&pgm2_fg_videoram)
	AM_RANGE(0x30060000, 0x30063fff) AM_READWRITE(MRA32_RAM, pgm2_sp_palette_w) AM_BASE(&pgm2_sp_paletteram)
	AM_RANGE(0x30080000, 0x30081fff) AM_READWRITE(MRA32_RAM, pgm2_bg_palette_w) AM_BASE(&pgm2_bg_paletteram)
	AM_RANGE(0x300a0000, 0x300a07ff) AM_READWRITE(MRA32_RAM, pgm2_tx_palette_w) AM_BASE(&pgm2_tx_paletteram)
	AM_RANGE(0x300c0000, 0x300c01ff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm2_sp_zoom)
	AM_RANGE(0x300e0000, 0x300effff) AM_READWRITE(pgm2_lineram_r, pgm2_lineram_w)
	AM_RANGE(0x30100000, 0x301000ff) AM_READWRITE(pgm2_shareram_r, pgm2_shareram_w)
	AM_RANGE(0x30120000, 0x3012003f) AM_READWRITE(pgm2_vidregs_r, pgm2_vidregs_w)
	AM_RANGE(0x40000000, 0x40000003) AM_READWRITE(pgm2_ymz774_r, pgm2_ymz774_w)
	AM_RANGE(0xfffff000, 0xfffff14b) AM_READWRITE(aic_r, aic_w)
	AM_RANGE(0xfffffa0c, 0xfffffa0f) AM_READ(pgm2_unk_startup_r)
	AM_RANGE(0xfffffc00, 0xfffffcff) AM_READWRITE(pgm2_encryption_r, pgm2_encryption_w)
	AM_RANGE(0xfffffd28, 0xfffffd2b) AM_READ(pgm2_rtc_r)
	AM_RANGE(0xfffff430, 0xfffff437) AM_WRITE(MWA32_NOP)
	AM_RANGE(0xfffffa08, 0xfffffa0b) AM_WRITE(pgm2_encryption_do_w)
ADDRESS_MAP_END

INPUT_PORTS_START( pgm2 )
	PORT_START	/* INPUTS0, bits 0-15 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )

	PORT_START	/* INPUTS0, bits 16-31 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER3 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER3 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER3 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER3 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER3 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER3 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER3 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER3 )
	PORT_BIT( 0xf000, IP_ACTIVE_LOW, IPT_UNUSED )

	PORT_START	/* INPUTS1, bits 0-15 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER4 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER4 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER4 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER4 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER4 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER4 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER4 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER4 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_START1 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_START2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_START3 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_START4 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_COIN2 )

	PORT_START	/* INPUTS1, bits 16-31 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_COIN4 )
	PORT_BITX(0x0004, IP_ACTIVE_LOW, IPT_SERVICE1, "Test Key P1 & P2", KEYCODE_F2, IP_JOY_NONE )
	PORT_BITX(0x0008, IP_ACTIVE_LOW, IPT_SERVICE2, "Test Key P3 & P4", KEYCODE_F1, IP_JOY_NONE )
	PORT_BITX(0x0010, IP_ACTIVE_LOW, IPT_SERVICE3, "Service P1 & P2", KEYCODE_9, IP_JOY_NONE )
	PORT_BITX(0x0020, IP_ACTIVE_LOW, IPT_SERVICE4, "Service P3 & P4", KEYCODE_0, IP_JOY_NONE )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_SERVICE( 0x0100, IP_ACTIVE_LOW )	/* SW1:1 */
	PORT_DIPNAME( 0x0200, 0x0200, "Music" )	/* SW1:2 */
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0200, DEF_STR( On ) )
	PORT_DIPNAME( 0x0400, 0x0400, "Voice" )	/* SW1:3 */
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0400, DEF_STR( On ) )
	PORT_DIPNAME( 0x0800, 0x0800, "Free" )	/* SW1:4 */
	PORT_DIPSETTING(      0x0800, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x1000, 0x1000, "Stop" )	/* SW1:5 */
	PORT_DIPSETTING(      0x1000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x2000, 0x2000, DEF_STR( Unused ) )	/* SW1:6 */
	PORT_DIPSETTING(      0x2000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x4000, 0x4000, DEF_STR( Unused ) )	/* SW1:7 */
	PORT_DIPSETTING(      0x4000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x8000, 0x8000, "Debug" )	/* SW1:8 */
	PORT_DIPSETTING(      0x8000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )

	PORT_START	/* fake: the IC cards of the four players, inserted or not */
	PORT_DIPNAME( 0x0001, 0x0000, "IC Cards" )
	PORT_DIPSETTING(      0x0000, "Not inserted" )
	PORT_DIPSETTING(      0x0001, "Inserted" )
INPUT_PORTS_END


static INTERRUPT_GEN( pgm2_vblank )
{
	pgm2_draw_sprites();
	aic_set_irq(12, ASSERT_LINE);
}

/* the external program is decrypted in place: after loading a state bring it
   back to the state it had, it is not saved */
static void pgm2_postload(void)
{
	memcpy(pgm2_mainrom, pgm2_encrypted_copy, pgm2_mainrom_size);
	if (pgm2_has_decrypted_kov3_module)
		pgm2_decrypt_kov3_module(pgm2_module_key->addr_xor, pgm2_module_key->data_xor);
	if (pgm2_has_decrypted)
		pgm2_decrypt_program();

	pgm2_realspritekey = BITSWAP32(pgm2_spritekey ^ 0x90055555, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31);
	pgm2_share_bank = pgm2_vidregs[0x30 / 4] >> 16;

	{
		int i;

		for (i = 0; i < 0x4000 / 4; i++)
			pgm2_set_colour(PGM2_SP_PALBASE + i, pgm2_sp_paletteram[i]);
		for (i = 0; i < 0x2000 / 4; i++)
			pgm2_set_colour(PGM2_BG_PALBASE + i, pgm2_bg_paletteram[i]);
		for (i = 0; i < 0x800 / 4; i++)
			pgm2_set_colour(PGM2_TX_PALBASE + i, pgm2_tx_paletteram[i]);
	}
	tilemap_mark_all_tiles_dirty(ALL_TILEMAPS);

	switch ((pgm2_vidregs[0x0c / 4] >> 16) & 3)
	{
		case 0x00:	set_visible_area(0, 320 - 1, 0, 240 - 1); break;
		case 0x01:	set_visible_area(0, 448 - 1, 0, 224 - 1); break;
		case 0x02:	set_visible_area(0, 512 - 1, 0, 240 - 1); break;
	}
}

static MACHINE_INIT( pgm2 )
{
	pgm2_spritekey = 0;
	pgm2_realspritekey = 0;
	pgm2_mcu_last_cmd = 0;
	pgm2_share_bank = 0;
	memset(pgm2_vidregs, 0, sizeof(pgm2_vidregs));

	/* as the decryption is dynamic controlled by the program, restore the encrypted copy */
	memcpy(pgm2_mainrom, pgm2_encrypted_copy, pgm2_mainrom_size);
	pgm2_has_decrypted = 0;
	pgm2_has_decrypted_kov3_module = 0;
	memset(pgm2_card_authenticated, 0, sizeof(pgm2_card_authenticated));

	pgm2_pio_out_data = 0;
	pgm2_module_prev_state = 0;
	pgm2_module_sum_read = 0;
	pgm2_module_clk_cnt = 151;	/* needed because of the "false" clock pulse during the gpio init */

	if (!pgm2_mcu_timer)
		pgm2_mcu_timer = timer_alloc(pgm2_mcu_interrupt);

	memory_set_bankptr(1, (UINT8 *)pgm2_mainrom + pgm2_bank_offset);
	aic_reset();
	ymz770_reset_chip();
}

/* the SRAM is kept as bytes in the file, followed by the four IC cards */
static NVRAM_HANDLER( pgm2 )
{
	UINT8 *buf = malloc(0x10000);
	int i;
	int cards = 0;

	if (!buf)
		return;

	if (read_or_write)
	{
		for (i = 0; i < 0x10000; i++)
			buf[i] = pgm2_sram[i / 4] >> ((i & 3) * 8);
		mame_fwrite(file, buf, 0x10000);
		mame_fwrite(file, pgm2_card_data, sizeof(pgm2_card_data));
	}
	else
	{
		if (file)
		{
			mame_fread(file, buf, 0x10000);
			cards = mame_fread(file, pgm2_card_data, sizeof(pgm2_card_data)) == sizeof(pgm2_card_data);
		}
		else
			memcpy(buf, memory_region(REGION_USER2), 0x10000);	/* factory default */

		for (i = 0; i < 0x10000; i += 4)
			pgm2_sram[i / 4] = buf[i] | (buf[i + 1] << 8) | (buf[i + 2] << 16) | ((data32_t)buf[i + 3] << 24);

		/* new cards: they must contain valid defaults for each game / region */
		if (!cards)
		{
			memset(pgm2_card_data, 0, sizeof(pgm2_card_data));
			if (memory_region(REGION_USER3))
				for (i = 0; i < 4; i++)
					memcpy(pgm2_card_data[i], memory_region(REGION_USER3), PGM2_CARD_SIZE);
		}
	}
	free(buf);
}

static struct GfxLayout pgm2_tx_layout =
{
	8,8,
	RGN_FRAC(1,1),
	4,
	{ 0, 1, 2, 3 },
	{ 1*4, 0*4, 3*4, 2*4, 5*4, 4*4, 7*4, 6*4 },
	{ 0*32, 1*32, 2*32, 3*32, 4*32, 5*32, 6*32, 7*32 },
	32*8
};

/* 32x32, 7bpp: one byte per pixel, used as it is in the ROM (the unused top
   bit is cleared at init) */
static struct GfxLayout pgm2_bg_layout =
{
	32,32,
	RGN_FRAC(1,1),
	7,
	{ GFX_RAW },
	{ 0 },		/* org displacement */
	{ 32*8 },	/* line modulo */
	32*32*8		/* char modulo */
};

static struct GfxDecodeInfo pgm2_gfxdecodeinfo[] =
{
	{ REGION_GFX1, 0, &pgm2_tx_layout, PGM2_TX_PALBASE, 0x800 / 4 / 0x10 },
	{ REGION_GFX2, 0, &pgm2_bg_layout, PGM2_BG_PALBASE, 0x2000 / 4 / 0x80 },
	{ -1 }
};

static MACHINE_DRIVER_START( pgm2 )
	/* basic machine hardware */
	MDRV_CPU_ADD_TAG("main", ARM946ES, 100000000)	/* IGS036, unknown clock / divider */
	MDRV_CPU_PROGRAM_MAP(pgm2_map, 0)
	MDRV_CPU_VBLANK_INT(pgm2_vblank, 1)

	MDRV_FRAMES_PER_SECOND(59.08)	/* 264 total lines @ 15.59KHz */
	MDRV_VBLANK_DURATION(0)

	MDRV_MACHINE_INIT(pgm2)
	MDRV_NVRAM_HANDLER(pgm2)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(64*8, 32*8)
	MDRV_VISIBLE_AREA(0, 448-1, 0, 224-1)
	MDRV_GFXDECODE(pgm2_gfxdecodeinfo)
	MDRV_PALETTE_LENGTH(0x1a00)

	MDRV_VIDEO_START(pgm2)
	MDRV_VIDEO_UPDATE(pgm2)

	/* sound hardware */
	MDRV_SOUND_ATTRIBUTES(SOUND_SUPPORTS_STEREO)
	MDRV_SOUND_ADD(CUSTOM, ymz774_custom_interface)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( pgm2_hires )
	MDRV_IMPORT_FROM(pgm2)
	MDRV_CPU_MODIFY("main")
	MDRV_CPU_PROGRAM_MAP(pgm2_module_map, 0)
	MDRV_VISIBLE_AREA(0, 512-1, 0, 240-1)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( pgm2_lores )
	MDRV_IMPORT_FROM(pgm2)
	MDRV_FRAMES_PER_SECOND(15625.0/264.0)	/* not verified */
	MDRV_VISIBLE_AREA(0, 320-1, 0, 240-1)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( pgm2_ramrom )
	MDRV_IMPORT_FROM(pgm2)
	MDRV_CPU_MODIFY("main")
	MDRV_CPU_PROGRAM_MAP(pgm2_ramrom_map, 0)
MACHINE_DRIVER_END


/***************************************************************************

  ROMs

  REGION_CPU1   internal ROM of the IGS036
  REGION_USER1  external program (encrypted)
  REGION_GFX1   text tiles
  REGION_GFX2   background tiles
  REGION_GFX3   1bpp sprite mask data (packed)
  REGION_GFX4   sprite colour data (6bpp, 2 bits unused)
  REGION_SOUND1 YMZ774 samples
  REGION_USER2  factory default of the SRAM
  REGION_USER3  blank IC card

  The external program revisions are confirmed to be the same between
  regions, even if the label changes; the internal ROMs of China, Japan and
  Oversea are confirmed to differ by just the region byte.

***************************************************************************/

/* Oriental Legend 2 */

#define ORLEG2_VIDEO_SOUND_ROMS \
	ROM_REGION( 0x200000, REGION_GFX1, ROMREGION_ERASE00 ) \
	ROM_LOAD( "ig-a_text.u4",            0x00000000, 0x0200000, CRC(fa444c32) SHA1(31e5e3efa92d52bf9ab97a0ece51e3b77f52ce8a) ) \
	\
	ROM_REGION( 0x1000000, REGION_GFX2, 0 ) \
	ROM_LOAD32_WORD( "ig-a_bgl.u35",     0x00000000, 0x0800000, CRC(083a8315) SHA1(0dba25e132fbb12faa59ced648c27b881dc73478) ) \
	ROM_LOAD32_WORD( "ig-a_bgh.u36",     0x00000002, 0x0800000, CRC(e197221d) SHA1(5574b1e3da4b202db725be906dd868edc2fd4634) ) \
	\
	ROM_REGION( 0x2000000, REGION_GFX3, 0 ) \
	ROM_LOAD32_WORD( "ig-a_bml.u12",     0x00000000, 0x1000000, CRC(113a331c) SHA1(ee6b31bb2b052cc8799573de0d2f0a83f0ab4f6a) ) \
	ROM_LOAD32_WORD( "ig-a_bmh.u16",     0x00000002, 0x1000000, CRC(fbf411c8) SHA1(5089b5cc9bbf6496ef1367c6255e63e9ab895117) ) \
	\
	ROM_REGION( 0x4000000, REGION_GFX4, 0 ) \
	ROM_LOAD32_WORD( "ig-a_cgl.u18",     0x00000000, 0x2000000, CRC(43501fa6) SHA1(58ccce6d393964b771fec3f5c583e3ede57482a3) ) \
	ROM_LOAD32_WORD( "ig-a_cgh.u26",     0x00000002, 0x2000000, CRC(7051d020) SHA1(3d9b24c6fda4c9699bb9f00742e0888059b623e1) ) \
	\
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASEFF ) \
	ROM_LOAD16_WORD_SWAP( "ig-a_sp.u2",  0x00000000, 0x1000000, CRC(8250688c) SHA1(d2488477afc528aeee96826065deba2bce4f0a7d) ) \
	\
	ROM_REGION( 0x10000, REGION_USER2, 0 ) \
	ROM_LOAD( "xyj2_nvram",              0x00000000, 0x10000, CRC(ccccc71c) SHA1(585b5ccbf89dd28d8532da785d7c8af12f31c6d6) )

#define ORLEG2_PROGRAM_104(prefix, extension) \
	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 ) \
	ROM_LOAD( #prefix "_v104" #extension ".u7",  0x000000, 0x800000, CRC(7c24a4f5) SHA1(3cd9f9264ef2aad0869afdf096e88eb8d74b2570) )	/* V104 08-03-03 13:25:37 */

#define ORLEG2_PROGRAM_103(prefix, extension) \
	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 ) \
	ROM_LOAD( #prefix "_v103" #extension ".u7",  0x000000, 0x800000, CRC(21c1fae8) SHA1(36eeb7a5e8dc8ee7c834f3ff1173c28cf6c2f1a3) )	/* V103 08-01-30 14:45:17 */

#define ORLEG2_PROGRAM_101(prefix, extension) \
	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 ) \
	ROM_LOAD( #prefix "_v101" #extension ".u7",  0x000000, 0x800000, CRC(45805b53) SHA1(f2a8399c821b75fadc53e914f6f318707e70787c) )	/* V101 07-12-24 09:32:32 */

#define ORLEG2_INTERNAL_CHINA \
	ROM_REGION( 0x04000, REGION_CPU1, 0 ) \
	ROM_LOAD( "xyj2_cn.igs036", 0x00000000, 0x0004000, CRC(bcce7641) SHA1(c3b5cf6e9f6eae09b6785314777a52b34c3c7657) )	/* Core V100 China */ \
	ROM_REGION( 0x108, REGION_USER3, 0 ) \
	ROM_LOAD( "blank_orleg2_china_card.pg2", 0x000, 0x108, CRC(dc29556f) SHA1(2335cc7af25d4dd9763c6944d3f0eb50276de80a) )

#define ORLEG2_INTERNAL_OVERSEAS \
	ROM_REGION( 0x04000, REGION_CPU1, 0 ) \
	ROM_LOAD( "ol2_fa.igs036", 0x00000000, 0x0004000, CRC(cc4d398a) SHA1(c50bcc81f02cd5aa8ad157d73209dc53bdedc023) )	/* Core V100 Oversea */

#define ORLEG2_INTERNAL_JAPAN \
	ROM_REGION( 0x04000, REGION_CPU1, 0 ) \
	ROM_LOAD( "ol2_a10.igs036", 0x00000000, 0x0004000, CRC(69375284) SHA1(a120c6a3d8d7898cc3ca508abea78e5e54090c66) )	/* Core V100 Japan */

ROM_START( orleg2 )
	ORLEG2_INTERNAL_OVERSEAS
	ORLEG2_PROGRAM_104(ol2,fa)
	ORLEG2_VIDEO_SOUND_ROMS
ROM_END

ROM_START( orleg2_103 )
	ORLEG2_INTERNAL_OVERSEAS
	ORLEG2_PROGRAM_103(ol2,fa)
	ORLEG2_VIDEO_SOUND_ROMS
ROM_END

ROM_START( orleg2_101 )
	ORLEG2_INTERNAL_OVERSEAS
	ORLEG2_PROGRAM_101(ol2,fa)
	ORLEG2_VIDEO_SOUND_ROMS
ROM_END

ROM_START( orleg2_104cn )
	ORLEG2_INTERNAL_CHINA
	ORLEG2_PROGRAM_104(xyj2,cn)
	ORLEG2_VIDEO_SOUND_ROMS
ROM_END

ROM_START( orleg2_103cn )
	ORLEG2_INTERNAL_CHINA
	ORLEG2_PROGRAM_103(xyj2,cn)
	ORLEG2_VIDEO_SOUND_ROMS
ROM_END

ROM_START( orleg2_101cn )
	ORLEG2_INTERNAL_CHINA
	ORLEG2_PROGRAM_101(xyj2,cn)
	ORLEG2_VIDEO_SOUND_ROMS
ROM_END

ROM_START( orleg2_104jp )
	ORLEG2_INTERNAL_JAPAN
	ORLEG2_PROGRAM_104(ol2,a10)
	ORLEG2_VIDEO_SOUND_ROMS
ROM_END

ROM_START( orleg2_103jp )
	ORLEG2_INTERNAL_JAPAN
	ORLEG2_PROGRAM_103(ol2,a10)
	ORLEG2_VIDEO_SOUND_ROMS
ROM_END

ROM_START( orleg2_101jp )
	ORLEG2_INTERNAL_JAPAN
	ORLEG2_PROGRAM_101(ol2,a10)
	ORLEG2_VIDEO_SOUND_ROMS
ROM_END


/* Knights of Valour 2 New Legend */

#define KOV2NL_VIDEO_SOUND_ROMS \
	ROM_REGION( 0x200000, REGION_GFX1, ROMREGION_ERASE00 ) \
	ROM_LOAD( "ig-a3_text.u4",           0x00000000, 0x0200000, CRC(214530ff) SHA1(4231a02054b0345392a077042b95779fd45d6c22) ) \
	\
	ROM_REGION( 0x1000000, REGION_GFX2, 0 ) \
	ROM_LOAD32_WORD( "ig-a3_bgl.u35",    0x00000000, 0x0800000, CRC(2d46b1f6) SHA1(ea8c805eda6292e86a642e9633d8fee7054d10b1) ) \
	ROM_LOAD32_WORD( "ig-a3_bgh.u36",    0x00000002, 0x0800000, CRC(df710c36) SHA1(f826c3f496c4f17b46d18af1d8e02cac7b7027ac) ) \
	\
	ROM_REGION( 0x2000000, REGION_GFX3, 0 ) \
	ROM_LOAD32_WORD( "ig-a3_bml.u12",    0x00000000, 0x1000000, CRC(0bf63836) SHA1(b8e4f1951f8074b475b795bd7840c5a375b6f5ef) ) \
	ROM_LOAD32_WORD( "ig-a3_bmh.u16",    0x00000002, 0x1000000, CRC(4a378542) SHA1(5d06a8a8796285a786ebb690c34610f923ef5570) ) \
	\
	ROM_REGION( 0x4000000, REGION_GFX4, 0 ) \
	ROM_LOAD32_WORD( "ig-a3_cgl.u18",    0x00000000, 0x2000000, CRC(8d923e1f) SHA1(14371cf385dd8857017d3111cd4710f4291b1ae2) ) \
	ROM_LOAD32_WORD( "ig-a3_cgh.u26",    0x00000002, 0x2000000, CRC(5b6fbf3f) SHA1(d1f52e230b91ee6cde939d7c2b74da7fd6527e73) ) \
	\
	ROM_REGION( 0x2000000, REGION_SOUND1, ROMREGION_ERASEFF ) \
	ROM_LOAD16_WORD_SWAP( "ig-a3_sp.u37", 0x00000000, 0x2000000, CRC(45cdf422) SHA1(8005d284bcee73cff37a147fcd1c3e9f039a7203) ) \
	\
	ROM_REGION( 0x10000, REGION_USER2, 0 ) \
	ROM_LOAD( "gsyx_nvram",              0x00000000, 0x10000, CRC(22400c16) SHA1(f775a16299c30f2ce23d683161b910e06eff37c1) )

#define KOV2NL_PROGRAM_302(prefix, extension) \
	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 ) \
	ROM_LOAD( #prefix "_v302" #extension ".u7", 0x000000, 0x800000, CRC(b19cf540) SHA1(25da5804bbfd7ef2cdf5cc5aabaa803d18b98929) )	/* V302 08-12-03 15:27:34 */

#define KOV2NL_PROGRAM_301(prefix, extension) \
	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 ) \
	ROM_LOAD( #prefix "_v301" #extension ".u7", 0x000000, 0x800000, CRC(c4595c2c) SHA1(09e379556ef76f81a63664f46d3f1415b315f384) )	/* V301 08-09-09 09:44:53 */

#define KOV2NL_PROGRAM_300(prefix, extension) \
	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 ) \
	ROM_LOAD( #prefix "_v300" #extension ".u7", 0x000000, 0x800000, CRC(08da7552) SHA1(303b97d7694405474c8133a259303ccb49db48b1) )	/* V300 08-08-06 18:21:23 */

/* Region 0x00 - China */
#define KOV2NL_INTERNAL_CHINA \
	ROM_REGION( 0x04000, REGION_CPU1, 0 ) \
	ROM_LOAD( "gsyx_igs036_china.rom", 0x00000000, 0x0004000, CRC(e09fe4ce) SHA1(c0cac64ef8727cbe79d503ec4df66ddb6f2c925e) )	/* Core V100 China */ \
	ROM_REGION( 0x108, REGION_USER3, 0 ) \
	ROM_LOAD( "blank_gsyx_china.pg2", 0x000, 0x108, CRC(02842ae8) SHA1(a6cda633b09a706039a79b73db2c258094826f85) )

/* Region 0x05 - Overseas */
#define KOV2NL_INTERNAL_OVERSEA \
	ROM_REGION( 0x04000, REGION_CPU1, 0 ) \
	ROM_LOAD( "kov2nl_igs036_oversea.rom", 0x00000000, 0x0004000, CRC(25ec60cd) SHA1(7dd12d2bc642bfa79520676fe5de458ce7d08ef6) )	/* Core V100 oversea */ \
	ROM_REGION( 0x108, REGION_USER3, 0 ) \
	ROM_LOAD( "blank_kov2nl_overseas_card.pg2", 0x000, 0x108, CRC(1155f01f) SHA1(60f7bed1461b362a3da687503cd72ed2d5e96f30) )

ROM_START( kov2nl )
	KOV2NL_INTERNAL_OVERSEA
	KOV2NL_PROGRAM_302(kov2nl, fa)
	KOV2NL_VIDEO_SOUND_ROMS
ROM_END

ROM_START( kov2nl_301 )
	KOV2NL_INTERNAL_OVERSEA
	KOV2NL_PROGRAM_301(kov2nl, fa)
	KOV2NL_VIDEO_SOUND_ROMS
ROM_END

ROM_START( kov2nl_300 )
	KOV2NL_INTERNAL_OVERSEA
	KOV2NL_PROGRAM_300(kov2nl, fa)
	KOV2NL_VIDEO_SOUND_ROMS
ROM_END

ROM_START( kov2nl_302cn )
	KOV2NL_INTERNAL_CHINA
	KOV2NL_PROGRAM_302(gsyx, cn)
	KOV2NL_VIDEO_SOUND_ROMS
ROM_END

ROM_START( kov2nl_301cn )
	KOV2NL_INTERNAL_CHINA
	KOV2NL_PROGRAM_301(gsyx, cn)
	KOV2NL_VIDEO_SOUND_ROMS
ROM_END

ROM_START( kov2nl_300cn )
	KOV2NL_INTERNAL_CHINA
	KOV2NL_PROGRAM_300(gsyx, cn)
	KOV2NL_VIDEO_SOUND_ROMS
ROM_END


/* DoDonPachi Dai-Ou-Jou Tamashii */

ROM_START( ddpdojt )
	ROM_REGION( 0x04000, REGION_CPU1, 0 )
	ROM_LOAD( "ddpdoj_igs036_china.rom", 0x00000000, 0x0004000, CRC(5db91464) SHA1(723d8086285805bd815e62120dfa9a4269bcd932) )	/* Core V100 China */

	ROM_REGION32_LE( 0x0200000, REGION_USER1, 0 )
	ROM_LOAD( "ddpdoj_v201cn.u4",        0x00000000, 0x0200000, CRC(89e4b760) SHA1(9fad1309da31d12a413731b416a8bbfdb304ed9e) )	/* V201 10-03-27 17:45:12 */

	ROM_REGION( 0x200000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "ddpdoj_text.u1",          0x00000000, 0x0200000, CRC(f18141d1) SHA1(a16e0a76bc926a158bb92dfd35aca749c569ef50) )

	ROM_REGION( 0x2000000, REGION_GFX2, 0 )
	ROM_LOAD32_WORD( "ddpdoj_bgl.u23",   0x00000000, 0x1000000, CRC(ff65fdab) SHA1(abdd5ca43599a2daa722547a999119123dd9bb28) )
	ROM_LOAD32_WORD( "ddpdoj_bgh.u24",   0x00000002, 0x1000000, CRC(bb84d2a6) SHA1(a576a729831b5946287fa8f0d923016f43a9bedb) )

	ROM_REGION( 0x1000000, REGION_GFX3, 0 )
	ROM_LOAD32_WORD( "ddpdoj_mapl0.u13", 0x00000000, 0x800000, CRC(bcfbb0fc) SHA1(9ec478eba9905913cf997bd9b46c70c1ad383630) )
	ROM_LOAD32_WORD( "ddpdoj_maph0.u15", 0x00000002, 0x800000, CRC(0cc75d4e) SHA1(6d1b5ef0fdebf1e84fa199b939ffa07b810b12c9) )

	ROM_REGION( 0x2000000, REGION_GFX4, 0 )
	ROM_LOAD32_WORD( "ddpdoj_spa0.u9",   0x00000000, 0x1000000, CRC(1232c1b4) SHA1(ecc1c549ae19d2f052a85fe4a993608aedf49a25) )
	ROM_LOAD32_WORD( "ddpdoj_spb0.u18",  0x00000002, 0x1000000, CRC(6a9e2cbf) SHA1(8e0a4ea90f5ef534820303d62f0873f8ac9f080e) )

	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASEFF )
	ROM_LOAD16_WORD_SWAP( "ddpdoj_wave0.u12", 0x00000000, 0x1000000, CRC(2b71a324) SHA1(f69076cc561f40ca564d804bc7bd455066f8d77c) )

	ROM_REGION( 0x10000, REGION_USER2, 0 )
	ROM_LOAD( "ddpdojt_sram",            0x00000000, 0x10000, CRC(af99e304) SHA1(e44fed22b902431298748eca84533f8685926afd) )
ROM_END

/* Knights of Valour 3: the program is a module with a NOR flash and a FPGA,
   which adds a layer of encryption that is only unlocked by the right
   sequence from the IGS036 */

#define KOV3_VIDEO_SOUND_ROMS \
	ROM_REGION( 0x200000, REGION_GFX1, ROMREGION_ERASE00 ) \
	ROM_LOAD( "kov3_text.u1",            0x00000000, 0x0200000, CRC(198b52d6) SHA1(e4502abe7ba01053d16c02114f0c88a3f52f6f40) ) \
	\
	ROM_REGION( 0x2000000, REGION_GFX2, 0 ) \
	ROM_LOAD32_WORD( "kov3_bgl.u6",      0x00000000, 0x1000000, CRC(49a4c5bc) SHA1(26b7da91067bda196252520e9b4893361c2fc675) ) \
	ROM_LOAD32_WORD( "kov3_bgh.u7",      0x00000002, 0x1000000, CRC(adc1aff1) SHA1(b10490f0dbef9905cdb064168c529f0b5a2b28b8) ) \
	\
	ROM_REGION( 0x4000000, REGION_GFX3, 0 ) \
	ROM_LOAD32_WORD( "kov3_mapl0.u15",   0x00000000, 0x2000000, CRC(9e569bf7) SHA1(03d26e000e9d8e744546be9649628d2130f2ec4c) ) \
	ROM_LOAD32_WORD( "kov3_maph0.u16",   0x00000002, 0x2000000, CRC(6f200ad8) SHA1(cd12c136d4f5d424bd7daeeacd5c4127beb3d565) ) \
	\
	ROM_REGION( 0x8000000, REGION_GFX4, 0 ) \
	ROM_LOAD32_WORD( "kov3_spa0.u17",    0x00000000, 0x4000000, CRC(3a1e58a9) SHA1(6ba251407c69ee62f7ea0baae91bc133acc70c6f) ) \
	ROM_LOAD32_WORD( "kov3_spb0.u10",    0x00000002, 0x4000000, CRC(90396065) SHA1(01bf9f69d77a792d5b39afbba70fbfa098e194f1) ) \
	\
	ROM_REGION( 0x4000000, REGION_SOUND1, ROMREGION_ERASEFF ) \
	ROM_LOAD16_WORD_SWAP( "kov3_wave0.u13", 0x00000000, 0x4000000, CRC(aa639152) SHA1(2314c6bd05524525a31a2a4668a36a938b924ba4) ) \
	\
	ROM_REGION( 0x10000, REGION_USER2, 0 ) \
	ROM_LOAD( "kov3_sram",               0x00000000, 0x10000, CRC(d9608102) SHA1(dec5631642393f4ec76912c81fd60249bb45aa13) )

#define KOV3_INTERNAL_CHINA \
	ROM_REGION( 0x04000, REGION_CPU1, 0 ) \
	ROM_LOAD( "kov3_igs036_china.rom", 0x00000000, 0x0004000, CRC(c7d33764) SHA1(5cd48f876e637d60391d39ac6e40bf243300cc75) )	/* Core V100 China */ \
	ROM_REGION( 0x108, REGION_USER3, 0 ) \
	ROM_LOAD( "blank_kov3_china_card.pg2", 0x000, 0x108, CRC(bd5a968f) SHA1(b9045eb70e02afda7810431c592208053d863980) )

ROM_START( kov3 )
	KOV3_INTERNAL_CHINA

	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 )
	ROM_LOAD( "kov3_v104cn_raw.bin",     0x00000000, 0x0800000, CRC(1b5cbd24) SHA1(6471d4842a08f404420dea2bd1c8b88798c80fd5) )	/* V104 11-12-09 14:29:14 */

	KOV3_VIDEO_SOUND_ROMS
ROM_END

ROM_START( kov3_102 )
	KOV3_INTERNAL_CHINA

	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 )
	ROM_LOAD( "kov3_v102cn_raw.bin",     0x00000000, 0x0800000, CRC(61d0dabd) SHA1(959b22ef4e342ca39c2386549ac7274f9d580ab8) )	/* V102 11-11-01 18:56:07 */

	KOV3_VIDEO_SOUND_ROMS
ROM_END

ROM_START( kov3_101 )
	KOV3_INTERNAL_CHINA

	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 )
	ROM_LOAD( "kov3_v101.bin",           0x00000000, 0x0800000, BAD_DUMP CRC(d6664449) SHA1(64d912425f018c3531951019b33e909657724547) )	/* V101 11-10-03 14:37:29; dump was not raw, manually xored with fake value */

	KOV3_VIDEO_SOUND_ROMS
ROM_END

ROM_START( kov3_100 )
	KOV3_INTERNAL_CHINA

	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 )
	ROM_LOAD( "kov3_v100cn_raw.bin",     0x00000000, 0x0800000, CRC(93bca924) SHA1(ecaf2c4676eb3d9f5e4fdbd9388be41e51afa0e4) )	/* V100 11-09-14 15:13:14 */

	KOV3_VIDEO_SOUND_ROMS
ROM_END

/* The King of Fighters '98: Ultimate Match HERO

   No background tiles on the board (BGL/BGH unpopulated): the region is one
   blank tile. Of the four 128MB banks of sprite colour data only the first
   and the third are populated (SPA0/SPB0, SPA2/SPB2): to save 256MB of
   memory they are loaded one after the other, the sprite drawing maps the
   addresses. */

ROM_START( kof98umh )
	ROM_REGION( 0x04000, REGION_CPU1, 0 )
	ROM_LOAD( "kof98umh_internal_rom.bin", 0x00000000, 0x0004000, CRC(3ed2e50f) SHA1(35310045d375d9dda36c325e35257123a7b5b8c7) )	/* Core V100 China */

	ROM_REGION32_LE( 0x1000000, REGION_USER1, 0 )
	ROM_LOAD( "kof98umh_v100cn.u4",      0x00000000, 0x1000000, CRC(2ea91e3b) SHA1(5a586bb99cc4f1b02e0db462d5aff721512e0640) )	/* V100 09-08-23 17:52:03 */

	ROM_REGION( 0x200000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "ig-d3_text.u1",           0x00000000, 0x0200000, CRC(9a0ea82e) SHA1(7844fd7e46c3fbb2164060f160da528254fd177e) )

	ROM_REGION( 0x400, REGION_GFX2, ROMREGION_ERASE00 )
	/* bgl/bgh unpopulated (no background tilemap) */

	ROM_REGION( 0x08000000, REGION_GFX3, 0 )
	ROM_LOAD32_WORD( "ig-d3_mapl0.u13",  0x00000000, 0x4000000, CRC(5571d63e) SHA1(dad73797a35738013d82e3b8ca96fa001ec56f69) )
	ROM_LOAD32_WORD( "ig-d3_maph0.u15",  0x00000002, 0x4000000, CRC(0da7b1b8) SHA1(87741242bd827eca3788b490df6dcb65f7a89733) )

	ROM_REGION( 0x10000000, REGION_GFX4, 0 )	/* some byte are 0x40 or even 0xff, but verified on 2 boards */
	ROM_LOAD32_WORD( "ig-d3_spa0.u9",    0x00000000, 0x4000000, CRC(cfef8f7d) SHA1(54f58d1b9eb7d2e4bbe13fbdfd98f5b14ce2086b) )
	ROM_LOAD32_WORD( "ig-d3_spb0.u18",   0x00000002, 0x4000000, CRC(f199d5c8) SHA1(91f5e8efd1f6a9e5aada51afdf5a8f52bac24185) )
	/* spa1/spb1 unpopulated */
	ROM_LOAD32_WORD( "ig-d3_spa2.u10",   0x08000000, 0x4000000, CRC(03bfd35c) SHA1(814998cd5ee01c9da775b73f7a0ba4216fe4970e) )
	ROM_LOAD32_WORD( "ig-d3_spb2.u20",   0x08000002, 0x4000000, CRC(9aaa840b) SHA1(3c6078d53bb5eca5c501540214287dd102102ea1) )
	/* spa3/spb3 unpopulated */

	ROM_REGION( 0x08000000, REGION_SOUND1, ROMREGION_ERASEFF )
	ROM_LOAD16_WORD_SWAP( "ig-d3_wave0.u12", 0x00000000, 0x4000000, CRC(edf2332d) SHA1(7e01c7e03e515814d7de117c265c3668d32842fa) )
	ROM_LOAD16_WORD_SWAP( "ig-d3_wave1.u11", 0x04000000, 0x4000000, CRC(62321b20) SHA1(a388c8a2489430fbe92fb26b3ef81c66ce97f318) )

	ROM_REGION( 0x10000, REGION_USER2, 0 )
	ROM_LOAD( "kof98umh_sram",           0x00000000, 0x10000, CRC(60460ed9) SHA1(55cd8de37cee04ff7ad940fb52f8fb8db042c26e) )
ROM_END


/***************************************************************************

  Game inits

***************************************************************************/

/* the mask data of the sprites: the even and the odd 16-bit words have their
   own address based XOR, then the bits of each byte are reversed. The data
   is read as bytes here, so this works on little endian byte pairs. */
static void pgm2_sprite_mask_decode(UINT8 *rom, int len)
{
	int i;

	/* IG-A, U12 */
	for (i = 0; i < len / 2; i += 2)
	{
		int a = i >> 1;
		UINT16 x = 0;
		UINT16 v;

		if (a & 0x000001) x ^= 0x9004;
		if (a & 0x000002) x ^= 0x0028;
		if (a & 0x000004) x ^= 0x0182;
		if (a & 0x000008) x ^= 0x0010;
		if (a & 0x000010) x ^= 0x2040;
		if (a & 0x000020) x ^= 0x0801;
		if (a & 0x000100) x ^= 0x4000;
		if (a & 0x000200) x ^= 0x0600;

		v = (rom[i * 2] | (rom[i * 2 + 1] << 8)) ^ x;
		rom[i * 2] = BITSWAP8(v & 0xff, 0,1,2,3,4,5,6,7);
		rom[i * 2 + 1] = BITSWAP8(v >> 8, 0,1,2,3,4,5,6,7);
	}

	/* IG-A, U16 */
	for (i = 1; i < len / 2; i += 2)
	{
		int a = i >> 1;
		UINT16 x = 0;
		UINT16 v;

		if (a & 0x000001) x ^= 0x0010;
		if (a & 0x000002) x ^= 0x2004;
		if (a & 0x000004) x ^= 0x0801;
		if (a & 0x000008) x ^= 0x0300;
		if (a & 0x000010) x ^= 0x0080;
		if (a & 0x000020) x ^= 0x0020;
		if (a & 0x000040) x ^= 0x4008;
		if (a & 0x000080) x ^= 0x1002;
		if (a & 0x000100) x ^= 0x0400;
		if (a & 0x000200) x ^= 0x0040;
		if (a & 0x000400) x ^= 0x8000;

		v = (rom[i * 2] | (rom[i * 2 + 1] << 8)) ^ x;
		rom[i * 2] = BITSWAP8(v & 0xff, 0,1,2,3,4,5,6,7);
		rom[i * 2 + 1] = BITSWAP8(v >> 8, 0,1,2,3,4,5,6,7);
	}
}

/* the colour data of the sprites: 6 bits per pixel, the bits of two pixels
   are interleaved in each 16-bit word */
static void pgm2_sprite_colour_decode(UINT8 *rom, int len)
{
	int i;

	for (i = 0; i < len; i += 2)
	{
		UINT16 v = rom[i] | (rom[i + 1] << 8);

		v = BITSWAP16(v, 15, 14,	/* unused - 6bpp */
						13, 12, 11,
						5, 4, 3,
						7, 6,		/* unused - 6bpp */
						10, 9, 8,
						2, 1, 0);
		rom[i] = v & 0xff;
		rom[i + 1] = v >> 8;
	}
}

static void pgm2_register_state(void)
{
	state_save_register_UINT8("pgm2", 0, "encryption_table", pgm2_encryption_table, 0x100);
	state_save_register_UINT8("pgm2", 0, "has_decrypted", &pgm2_has_decrypted, 1);
	state_save_register_UINT32("pgm2", 0, "spritekey", &pgm2_spritekey, 1);
	state_save_register_UINT32("pgm2", 0, "mcu_regs", pgm2_mcu_regs, 8);
	state_save_register_UINT32("pgm2", 0, "mcu_result0", &pgm2_mcu_result0, 1);
	state_save_register_UINT32("pgm2", 0, "mcu_result1", &pgm2_mcu_result1, 1);
	state_save_register_UINT8("pgm2", 0, "mcu_last_cmd", &pgm2_mcu_last_cmd, 1);
	state_save_register_UINT8("pgm2", 0, "shareram", pgm2_shareram, 0x100);
	state_save_register_UINT32("pgm2", 0, "vidregs", pgm2_vidregs, 0x40 / 4);
	state_save_register_UINT32("pgm2", 0, "lineram", pgm2_lineram, 0x400 / 4);
	state_save_register_UINT8("pgm2", 0, "card_data", &pgm2_card_data[0][0], sizeof(pgm2_card_data));
	state_save_register_UINT8("pgm2", 0, "card_authenticated", pgm2_card_authenticated, 4);
	state_save_register_UINT8("pgm2", 0, "has_decrypted_kov3_module", &pgm2_has_decrypted_kov3_module, 1);
	state_save_register_UINT32("pgm2", 0, "pio_out_data", &pgm2_pio_out_data, 1);
	state_save_register_UINT8("pgm2", 0, "module_sum_read", &pgm2_module_sum_read, 1);
	state_save_register_UINT32("pgm2", 0, "module_in_latch", &pgm2_module_in_latch, 1);
	state_save_register_UINT32("pgm2", 0, "module_out_latch", &pgm2_module_out_latch, 1);
	state_save_register_INT32("pgm2", 0, "module_prev_state", &pgm2_module_prev_state, 1);
	state_save_register_INT32("pgm2", 0, "module_clk_cnt", &pgm2_module_clk_cnt, 1);
	state_save_register_UINT8("pgm2", 0, "module_rcv_buf", pgm2_module_rcv_buf, 10);
	state_save_register_UINT8("pgm2", 0, "module_send_buf", pgm2_module_send_buf, 9);
	state_save_register_func_postload(pgm2_postload);
	aic_register_state();
}

/* for games with the internal ROMs fully dumped that provide the sprite key
   and program rom key at runtime */
static void pgm2_common_init(void)
{
	UINT8 *bg = memory_region(REGION_GFX2);
	int bglen = memory_region_length(REGION_GFX2);
	int i;

	pgm2_mainrom = (data32_t *)memory_region(REGION_USER1);
	pgm2_mainrom_size = memory_region_length(REGION_USER1);
	pgm2_has_romboard_ram = 0;
	pgm2_bank_offset = 0;
	pgm2_colour_banks = 0;
	pgm2_module_key = NULL;
	pgm2_has_decrypted_kov3_module = 0;

	/* store off a copy of the encrypted rom so we can restore it later when needed */
	pgm2_encrypted_copy = auto_malloc(pgm2_mainrom_size);
	memcpy(pgm2_encrypted_copy, pgm2_mainrom, pgm2_mainrom_size);

	pgm2_sprite_mask_decode(memory_region(REGION_GFX3), memory_region_length(REGION_GFX3));
	pgm2_sprite_colour_decode(memory_region(REGION_GFX4), memory_region_length(REGION_GFX4));

	/* background tiles: 7 bits per pixel */
	for (i = 0; i < bglen; i++)
		bg[i] &= 0x7f;

	pgm2_has_decrypted = 0;
	memset(pgm2_encryption_table, 0, sizeof(pgm2_encryption_table));
	memset(pgm2_shareram, 0, sizeof(pgm2_shareram));
	memset(pgm2_mcu_regs, 0, sizeof(pgm2_mcu_regs));
	pgm2_mcu_result0 = pgm2_mcu_result1 = 0;

	pgm2_mcu_timer = NULL;
	pgm2_register_state();
}

/* the idle loops of the games: as in current MAME */
static READ32_HANDLER( orleg2_speedup_r )
{
	UINT32 pc = activecpu_get_pc();

	if (pc == 0x1002faec || pc == 0x1002f9b8)
	{
		if (pgm2_mainram[0x20114 / 4] == 0x00 && pgm2_mainram[0x20118 / 4] == 0x00)
			cpu_spinuntil_int();
	}
	return pgm2_mainram[0x20114 / 4];
}

static DRIVER_INIT( orleg2 )
{
	pgm2_common_init();
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0x20020114, 0x20020117, 0, 0, orleg2_speedup_r);
}

static READ32_HANDLER( kov2nl_speedup_r )
{
	UINT32 pc = activecpu_get_pc();

	if (pc == 0x10053a94 || pc == 0x1005332c || pc == 0x1005327c)
	{
		if (pgm2_mainram[0x20470 / 4] == 0x00 && pgm2_mainram[0x20474 / 4] == 0x00)
			cpu_spinuntil_int();
	}
	return pgm2_mainram[0x20470 / 4];
}

static READ32_HANDLER( ddpdojt_speedup_r )
{
	UINT32 pc = activecpu_get_pc();

	if (pc == 0x10001a7e)
	{
		if (pgm2_mainram[0x00060 / 4] == 0x00 && pgm2_mainram[0x00064 / 4] == 0x00)
			cpu_spinuntil_int();
	}
	return pgm2_mainram[0x00060 / 4];
}

static READ32_HANDLER( ddpdojt_speedup2_r )
{
	UINT32 pc = activecpu_get_pc();

	if (pc == 0x1008fefe || pc == 0x1008fbe8)
	{
		if ((pgm2_mainram[0x21e04 / 4] & 0x00ff0000) != 0)
			cpu_spinuntil_int();
	}
	return pgm2_mainram[0x21e04 / 4];
}

static DRIVER_INIT( kov2nl )
{
	pgm2_common_init();
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0x20020470, 0x20020473, 0, 0, kov2nl_speedup_r);
}

static DRIVER_INIT( ddpdojt )
{
	pgm2_common_init();
	pgm2_has_romboard_ram = 1;
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0x20000060, 0x20000063, 0, 0, ddpdojt_speedup_r);
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0x20021e04, 0x20021e07, 0, 0, ddpdojt_speedup2_r);
}


static READ32_HANDLER( kov3_speedup_r )
{
	UINT32 pc = activecpu_get_pc();

	if (pc == 0x1000729a || pc == 0x1000729e)
	{
		if (pgm2_mainram[0x000b4 / 4] == 0x00 && pgm2_mainram[0x000b8 / 4] == 0x00)
			cpu_spinuntil_int();
	}
	return pgm2_mainram[0x000b4 / 4];
}

/* the address and data xor values can not be derived from the real keys yet, so both are needed */
static const struct kov3_module_key kov3_104_key = { { 0x40,0xac,0x30,0x00,0x47,0x49,0x00,0x00 }, { 0xeb,0x7d,0x8d,0x90,0x2c,0xf4,0x09,0x82 }, 0x18ec71, 0xb89d };	/* fake zero-key */
static const struct kov3_module_key kov3_102_key = { { 0x49,0xac,0xb0,0xec,0x47,0x49,0x95,0x38 }, { 0x09,0xbd,0xf1,0x31,0xe6,0xf0,0x65,0x2b }, 0x021d37, 0x81d0 };
static const struct kov3_module_key kov3_101_key = { { 0xc1,0x2c,0xc1,0xe5,0x3c,0xc1,0x59,0x9e }, { 0xf2,0xb2,0xf0,0x89,0x37,0xf2,0xc7,0x0b }, 0, 0xffff };	/* real xor values is unknown */
static const struct kov3_module_key kov3_100_key = { { 0x40,0xac,0x30,0x00,0x47,0x49,0x00,0x00 }, { 0x96,0xf0,0x91,0xe1,0xb3,0xf1,0xef,0x90 }, 0x3e8aa8, 0xc530 };	/* fake zero-key */

static void kov3_init(const struct kov3_module_key *key)
{
	pgm2_common_init();
	pgm2_module_key = key;
	pgm2_bank_offset = 0x10;	/* the first 16 bytes are read from the module */
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0x200000b4, 0x200000b7, 0, 0, kov3_speedup_r);
}

static DRIVER_INIT( kov3_104 ) { kov3_init(&kov3_104_key); }
static DRIVER_INIT( kov3_102 ) { kov3_init(&kov3_102_key); }
static DRIVER_INIT( kov3_101 ) { kov3_init(&kov3_101_key); }
static DRIVER_INIT( kov3_100 ) { kov3_init(&kov3_100_key); }


static READ32_HANDLER( kof98umh_speedup_r )
{
	UINT32 pc = activecpu_get_pc();

	if (pc == 0x100028f6)
	{
		if (pgm2_mainram[0x00060 / 4] == 0x00 && pgm2_mainram[0x00064 / 4] == 0x00)
			cpu_spinuntil_int();
	}
	return pgm2_mainram[0x00060 / 4];
}

static DRIVER_INIT( kof98umh )
{
	pgm2_common_init();
	pgm2_colour_banks = 1;
	memory_install_read32_handler(0, ADDRESS_SPACE_PROGRAM, 0x20000060, 0x20000063, 0, 0, kof98umh_speedup_r);
}


/* Oriental Legend 2 - should be a V102 and V100 too */
GAME( 2007, orleg2,       0,      pgm2, pgm2, orleg2, ROT0, "IGS", "Oriental Legend 2 (V104, Oversea)" )
GAME( 2007, orleg2_103,   orleg2, pgm2, pgm2, orleg2, ROT0, "IGS", "Oriental Legend 2 (V103, Oversea)" )
GAME( 2007, orleg2_101,   orleg2, pgm2, pgm2, orleg2, ROT0, "IGS", "Oriental Legend 2 (V101, Oversea)" )
GAME( 2007, orleg2_104cn, orleg2, pgm2, pgm2, orleg2, ROT0, "IGS (Huatong license)", "Xiyou Shi E Chuan 2 (V104, China)" )
GAME( 2007, orleg2_103cn, orleg2, pgm2, pgm2, orleg2, ROT0, "IGS (Huatong license)", "Xiyou Shi E Chuan 2 (V103, China)" )
GAME( 2007, orleg2_101cn, orleg2, pgm2, pgm2, orleg2, ROT0, "IGS (Huatong license)", "Xiyou Shi E Chuan 2 (V101, China)" )
GAME( 2007, orleg2_104jp, orleg2, pgm2, pgm2, orleg2, ROT0, "IGS (Alta license)", "Saiyuu Shakuyakuden 2 (V104, Japan)" )
GAME( 2007, orleg2_103jp, orleg2, pgm2, pgm2, orleg2, ROT0, "IGS (Alta license)", "Saiyuu Shakuyakuden 2 (V103, Japan)" )
GAME( 2007, orleg2_101jp, orleg2, pgm2, pgm2, orleg2, ROT0, "IGS (Alta license)", "Saiyuu Shakuyakuden 2 (V101, Japan)" )

/* Knights of Valour 2 New Legend */
GAME( 2008, kov2nl,       0,      pgm2, pgm2, kov2nl, ROT0, "IGS", "Knights of Valour 2 New Legend / Sanguo Zhan Ji 2 Guang Sao Yu Jun (V302, Oversea)" )
GAME( 2008, kov2nl_301,   kov2nl, pgm2, pgm2, kov2nl, ROT0, "IGS", "Knights of Valour 2 New Legend / Sanguo Zhan Ji 2 Guang Sao Yu Jun (V301, Oversea)" )
GAME( 2008, kov2nl_300,   kov2nl, pgm2, pgm2, kov2nl, ROT0, "IGS", "Knights of Valour 2 New Legend / Sanguo Zhan Ji 2 Guang Sao Yu Jun (V300, Oversea)" )
GAME( 2008, kov2nl_302cn, kov2nl, pgm2, pgm2, kov2nl, ROT0, "IGS (Huatong license)", "Sanguo Zhan Ji 2 Gaishi Yingxiong (V302, China)" )
GAME( 2008, kov2nl_301cn, kov2nl, pgm2, pgm2, kov2nl, ROT0, "IGS (Huatong license)", "Sanguo Zhan Ji 2 Gaishi Yingxiong (V301, China)" )
GAME( 2008, kov2nl_300cn, kov2nl, pgm2, pgm2, kov2nl, ROT0, "IGS (Huatong license)", "Sanguo Zhan Ji 2 Gaishi Yingxiong (V300, China)" )

/* DoDonPachi Dai-Ou-Jou Tamashii: the first 2MB of the program space is RAM */
GAME( 2010, ddpdojt,      0,      pgm2_ramrom, pgm2, ddpdojt, ROT270, "IGS / Cave (Tong Li Animation license)", "DoDonPachi Dai-Ou-Jou Tamashii (V201, China)" )

/* Knights of Valour 3 */
GAME( 2011, kov3,         0,      pgm2_hires, pgm2, kov3_104, ROT0, "IGS (Huatong license)", "Knights of Valour 3 / Sanguo Zhan Ji 3 (V104, China, Hong Kong, Taiwan)" )
GAME( 2011, kov3_102,     kov3,   pgm2_hires, pgm2, kov3_102, ROT0, "IGS (Huatong license)", "Knights of Valour 3 / Sanguo Zhan Ji 3 (V102, China, Hong Kong, Taiwan)" )
GAME( 2011, kov3_101,     kov3,   pgm2_hires, pgm2, kov3_101, ROT0, "IGS (Huatong license)", "Knights of Valour 3 / Sanguo Zhan Ji 3 (V101, China, Hong Kong, Taiwan)" )
GAME( 2011, kov3_100,     kov3,   pgm2_hires, pgm2, kov3_100, ROT0, "IGS (Huatong license)", "Knights of Valour 3 / Sanguo Zhan Ji 3 (V100, China, Hong Kong, Taiwan)" )

/* The King of Fighters '98: Ultimate Match HERO */
GAME( 2009, kof98umh,     0,      pgm2_lores, pgm2, kof98umh, ROT0, "IGS / SNK Playmore / New Channel", "The King of Fighters '98: Ultimate Match HERO (China, V100, 09-08-23)" )
