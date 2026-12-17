/******************************************************************************

	Video Hardware for Video System Games.

	Quiz & Variety Sukusuku Inufuku
	(c)1998 Video System Co.,Ltd.

	Driver by Takahiro Nogi <nogi@kt.rim.or.jp> 2003/08/09 -

	based on other Video System drivers

******************************************************************************/

#include "driver.h"
#include "state.h"
#include "vidhrdw/generic.h"


extern data16_t *inufuku_spriteram1;
extern int inufuku_is_dunk;
static UINT16 *dunk_sprite_buffer;
extern data16_t *inufuku_spriteram2;
extern size_t inufuku_spriteram1_size;

extern data16_t *inufuku_bg_videoram;
extern data16_t *inufuku_bg_rasterram;
extern data16_t *inufuku_text_videoram;

static int inufuku_bg_scrollx, inufuku_bg_scrolly;
static int inufuku_text_scrollx, inufuku_text_scrolly;
static int inufuku_bg_raster;
static int inufuku_bg_palettebank;
static int inufuku_text_palettebank;

static struct tilemap *inufuku_bg_tilemap;
static struct tilemap *inufuku_text_tilemap;


/******************************************************************************

	Memory handlers

******************************************************************************/

WRITE16_HANDLER( inufuku_palettereg_w )
{
	switch (offset) {
		case 0x02:	inufuku_bg_palettebank = (data & 0xf000) >> 12;
					tilemap_mark_all_tiles_dirty(inufuku_bg_tilemap);
					break;
		case 0x03:	inufuku_text_palettebank = (data & 0xf000) >> 12;
					tilemap_mark_all_tiles_dirty(inufuku_text_tilemap);
					break;
	}
}

WRITE16_HANDLER( inufuku_scrollreg_w )
{
	switch (offset) {
		case 0x00:	inufuku_bg_scrollx = data + 1; break;
		case 0x01:	inufuku_bg_scrolly = data + 0; break;
		case 0x02:	inufuku_text_scrollx = data - 3; break;
		case 0x03:	inufuku_text_scrolly = data + 1; break;
		case 0x04:	inufuku_bg_raster = (data & 0x0200) ? 0 : 1; break;
	}
}


/******************************************************************************

	Sprite routines

******************************************************************************/

static void dunk_draw_sprites(struct mame_bitmap *bitmap, const struct rectangle *cliprect)
{
	int end, offs;
	UINT16 *ram = dunk_sprite_buffer;
	for (end = 0; end < 0x200; ++end)
		if (ram[end] & 0x4000) break;

	/* Priority drawing walks the sorting list backwards and stops at its terminator. */
	for (offs = end - 1; offs >= 0; --offs)
	{
		UINT16 *attr;
		int ox, oy, width, height, zx, zy, fx, fy, color, mask;
		int x, y, map;
		static const int masks[4] = { 0x00, 0xf0, 0xfc, 0xfe };
		if (ram[offs] & 0x8000) continue;
		attr = &ram[(ram[offs] & 0x3ff) * 4];
		ox = attr[1] & 0x1ff;
		oy = (attr[0] & 0x1ff) + 1;
		width = (attr[1] >> 9) & 7;
		height = (attr[0] >> 9) & 7;
		zx = 32 - (attr[1] >> 12);
		zy = 32 - (attr[0] >> 12);
		fx = attr[2] & 0x4000;
		fy = attr[2] & 0x8000;
		color = (attr[2] >> 8) & 0x3f;
		mask = masks[color >> 4];
		map = attr[3] | ((attr[2] & 1) << 16);
		for (y = 0; y <= height; ++y)
			for (x = 0; x <= width; ++x)
			{
				int index = (map++ * 2) & 0xffff;
				int code = ((inufuku_spriteram2[index] & 7) << 16) | inufuku_spriteram2[index + 1];
				int sx = (ox + (fx ? width - x : x) * zx / 2) & 0x1ff;
				int sy = (oy + (fy ? height - y : y) * zy / 2) & 0x1ff;
				int wrapx, wrapy;
				for (wrapy = 0; wrapy <= 1; ++wrapy)
					for (wrapx = 0; wrapx <= 1; ++wrapx)
						pdrawgfxzoom(bitmap, Machine->gfx[2], code, color, fx, fy,
							sx - wrapx * 512, sy - wrapy * 512, cliprect,
							TRANSPARENCY_PEN, 15, zx << 11, zy << 11, mask);
			}
	}
}

void dunk_buffer_sprites(void)
{
	/* The display consumes the completed attribute list from the preceding frame. */
	memcpy(dunk_sprite_buffer, inufuku_spriteram1, 0x2000);
}

static void inufuku_draw_sprites(struct mame_bitmap *bitmap, const struct rectangle *cliprect)
{
	int offs;
	if (inufuku_is_dunk)
	{
		dunk_draw_sprites(bitmap, cliprect);
		return;
	}

	for (offs = (inufuku_spriteram1_size / 16) - 1; offs >= 0; offs--) {

		if ((inufuku_spriteram1[offs] & 0x8000) == 0x0000) {

			int attr_start;
			int map_start;
			int ox, oy, x, y, xsize, ysize, zoomx, zoomy, flipx, flipy, color;
			int priority, priority_mask;

			attr_start = 4 * (inufuku_spriteram1[offs] & 0x03ff);

			/*
				attr_start + 0x0000
				---- ---x xxxx xxxx oy
				---- xxx- ---- ---- ysize
				xxxx ---- ---- ---- zoomy

				attr_start + 0x0001
				---- ---x xxxx xxxx ox
				---- xxx- ---- ---- xsize
				xxxx ---- ---- ---- zoomx

				attr_start + 0x0002
				-x-- ---- ---- ---- flipx
				x--- ---- ---- ---- flipy
				--xx xxxx ---- ---- color
				--xx ---- ---- ---- priority?
				---- ---- xxxx xxxx unused?

				attr_start + 0x0003
				-xxx xxxx xxxx xxxx map start
				x--- ---- ---- ---- unused?
			*/

			ox = (inufuku_spriteram1[attr_start + 1] & 0x01ff) + 0;
			xsize = (inufuku_spriteram1[attr_start + 1] & 0x0e00) >> 9;
			zoomx = (inufuku_spriteram1[attr_start + 1] & 0xf000) >> 12;
			oy = (inufuku_spriteram1[attr_start + 0] & 0x01ff) + 1;
			ysize = (inufuku_spriteram1[attr_start + 0] & 0x0e00) >> 9;
			zoomy = (inufuku_spriteram1[attr_start + 0] & 0xf000) >> 12;
			flipx = inufuku_spriteram1[attr_start + 2] & 0x4000;
			flipy = inufuku_spriteram1[attr_start + 2] & 0x8000;
			color = (inufuku_spriteram1[attr_start + 2] & 0x3f00) >> 8;
			priority = (inufuku_spriteram1[attr_start + 2] & 0x3000) >> 12;
			map_start = (inufuku_spriteram1[attr_start + 3] & 0x7fff) << 1;

			switch (priority) {
				default:
				case 0: priority_mask = 0x00; break;
				case 3:	priority_mask = 0xfe; break;
				case 2:	priority_mask = 0xfc; break;
				case 1:	priority_mask = 0xf0; break;
			}

			ox += (xsize * zoomx + 2) / 4;
			oy += (ysize * zoomy + 2) / 4;

			zoomx = 32 - zoomx;
			zoomy = 32 - zoomy;

			for (y = 0; y <= ysize; y++) {
				int sx, sy;

				if (flipy)
					sy = (oy + zoomy * (ysize - y) / 2 + 16) & 0x1ff;
				else
					sy = (oy + zoomy * y / 2 + 16) & 0x1ff;

				for (x = 0; x <= xsize; x++) {
					int code;

					if (flipx)
						sx = (ox + zoomx * (xsize - x) / 2 + 16) & 0x1ff;
					else
						sx = (ox + zoomx * x / 2 + 16) & 0x1ff;

					code  = ((inufuku_spriteram2[map_start] & 0x0007) << 16) + inufuku_spriteram2[map_start + 1];

					pdrawgfxzoom(bitmap, Machine->gfx[2],
							code,
							color,
							flipx, flipy,
							sx - 16, sy - 16,
							cliprect, TRANSPARENCY_PEN, 15,
							zoomx << 11, zoomy << 11,
							priority_mask);

					map_start += 2;
				}
			}
		}
	}
}


/******************************************************************************

	Tilemap callbacks

******************************************************************************/

static void get_inufuku_bg_tile_info(int tile_index)
{
	SET_TILE_INFO(
			0,
			inufuku_bg_videoram[tile_index],
			inufuku_bg_palettebank,
			0)
}

static void get_inufuku_text_tile_info(int tile_index)
{
	SET_TILE_INFO(
			1,
			inufuku_text_videoram[tile_index],
			inufuku_text_palettebank,
			0)
}

READ16_HANDLER( inufuku_bg_videoram_r )
{
	return inufuku_bg_videoram[offset];
}

WRITE16_HANDLER( inufuku_bg_videoram_w )
{
	int oldword = inufuku_bg_videoram[offset];
	COMBINE_DATA(&inufuku_bg_videoram[offset]);
	if (oldword != inufuku_bg_videoram[offset])
		tilemap_mark_tile_dirty(inufuku_bg_tilemap, offset);
}

READ16_HANDLER( inufuku_text_videoram_r )
{
	return inufuku_text_videoram[offset];
}

WRITE16_HANDLER( inufuku_text_videoram_w )
{
	int oldword = inufuku_text_videoram[offset];
	COMBINE_DATA(&inufuku_text_videoram[offset]);
	if (oldword != inufuku_text_videoram[offset])
		tilemap_mark_tile_dirty(inufuku_text_tilemap, offset);
}


/******************************************************************************

	Start the video hardware emulation

******************************************************************************/

void inufuku_driver_register_state(void);

VIDEO_START( inufuku )
{
	dunk_sprite_buffer = auto_malloc(0x2000);
	memset(dunk_sprite_buffer, 0, 0x2000);
	inufuku_bg_tilemap = tilemap_create(get_inufuku_bg_tile_info, tilemap_scan_rows, TILEMAP_TRANSPARENT, 8, 8, 64, 64);
	inufuku_text_tilemap = tilemap_create(get_inufuku_text_tile_info, tilemap_scan_rows, TILEMAP_TRANSPARENT, 8, 8, 64, 64);

	if (!inufuku_bg_tilemap || !inufuku_text_tilemap) return 1;

	tilemap_set_transparent_pen(inufuku_bg_tilemap, 255);
	tilemap_set_transparent_pen(inufuku_text_tilemap, 255);

	state_save_register_UINT16("inufuku", 0, "dunk_sprite_buffer", dunk_sprite_buffer, 0x2000/2);
	state_save_register_int("inufuku", 0, "bg_scrollx", &inufuku_bg_scrollx);
	state_save_register_int("inufuku", 0, "bg_scrolly", &inufuku_bg_scrolly);
	state_save_register_int("inufuku", 0, "text_scrollx", &inufuku_text_scrollx);
	state_save_register_int("inufuku", 0, "text_scrolly", &inufuku_text_scrolly);
	state_save_register_int("inufuku", 0, "bg_raster", &inufuku_bg_raster);
	state_save_register_int("inufuku", 0, "bg_palettebank", &inufuku_bg_palettebank);
	state_save_register_int("inufuku", 0, "text_palettebank", &inufuku_text_palettebank);
	inufuku_driver_register_state();

	return 0;
}


/******************************************************************************

	Display refresh

******************************************************************************/

VIDEO_UPDATE( inufuku )
{
	int i;

	fillbitmap(bitmap, get_black_pen(), cliprect);
	fillbitmap(priority_bitmap, 0, NULL);

	if (inufuku_bg_raster) {
		tilemap_set_scroll_rows(inufuku_bg_tilemap, 512);
		for (i = 0; i < 256; i++) tilemap_set_scrollx(inufuku_bg_tilemap, (inufuku_bg_scrolly + i) & 0x1ff, inufuku_bg_rasterram[i] + (inufuku_is_dunk ? inufuku_bg_scrollx : 0));
	}
	else {
		tilemap_set_scroll_rows(inufuku_bg_tilemap, 1);
		tilemap_set_scrollx(inufuku_bg_tilemap, 0, inufuku_bg_scrollx);
	}
	tilemap_set_scrolly(inufuku_bg_tilemap, 0, inufuku_bg_scrolly);
	tilemap_draw(bitmap, cliprect, inufuku_bg_tilemap, 0, 0);

	tilemap_set_scrollx(inufuku_text_tilemap, 0, inufuku_text_scrollx);
	tilemap_set_scrolly(inufuku_text_tilemap, 0, inufuku_text_scrolly);
	tilemap_draw(bitmap, cliprect, inufuku_text_tilemap, 0, 4);

	inufuku_draw_sprites(bitmap, cliprect);
}
