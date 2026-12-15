/********************************************************************

 dgPIX VRender0 Minus (and similar) hardware

 Ported from current MAME (dgpix.cpp, driver by Pierpaolo Prazzoli and
 others, KS0164 sound by Olivier Galibert).

 CPU:   Hyperstone E1-32XT @ 80MHz (20MHz x4)
 Sound: Samsung KS0164 wavetable chip (with its own 16-bit CPU),
        reached through an MPU-401 style interface
 Video: 16 bit colour, two 320x240 (stride 512) frame buffers
 Flash: up to eight Intel 28F320J5 (4MB, 16-bit): program code, data
        and the game settings

 All the games have a protection PIC (not dumped): as in MAME, the code
 that checks it is patched out at init.

*********************************************************************/

#include "driver.h"
#include "state.h"
#include "cpu/e132xs/e132xs.h"
#include "cpu/ks0164/ks0164.h"

/***************************************************************************
    Intel 28F320J5 flash (only the commands of MAME's intelfsh for it)

    The eight 4MB flash chips are one 32MB region, in the byte order seen
    by the Hyperstone so that the code can run from it: the 16-bit words
    of the files are little endian, both for the code (read directly) and
    through the flash window in "array" mode (as in MAME).
***************************************************************************/

enum
{
	FM_NORMAL,
	FM_READID,
	FM_READSTATUS,
	FM_WRITEPART1,
	FM_CLEARPART1,
	FM_SETMASTER,
	FM_WRITEBUFFER1,
	FM_WRITEBUFFER2
};

#define FLASH_SIZE		0x400000
#define FLASH_WORDS		(FLASH_SIZE / 2)

static UINT8 *dg_flashmem;			/* REGION_USER1, 32MB, native 32-bit order */
static int dg_flash_present[8];
static int dg_flash_mode[8];
static int dg_flash_status[8];
static int dg_flash_master_lock[8];
static int dg_wb_count[8], dg_wb_start[8], dg_wb_bytes[8];
static UINT16 dg_wb_data[8][16];

/* byte of the flash file (k = chip, f = offset in the chip); the CPU sees the
   16-bit words of the file as little endian (ROM_LOAD16_WORD_SWAP) */
#define FLASH_BYTE(k,f)		dg_flashmem[BYTE4_XOR_BE((k) * FLASH_SIZE + ((f) ^ 1))]

static UINT16 flash_word_get(int k, UINT32 w)
{
	/* through the flash window the words of the file are little endian too */
	return (FLASH_BYTE(k, w * 2 + 1) << 8) | FLASH_BYTE(k, w * 2);
}

static void flash_word_set(int k, UINT32 w, UINT16 data)
{
	FLASH_BYTE(k, w * 2 + 1) = data >> 8;
	FLASH_BYTE(k, w * 2) = data & 0xff;
}

static void flash_erase_done(int k)
{
	if (dg_flash_mode[k] == FM_READSTATUS)
		dg_flash_status[k] = 0x80;
}

static UINT16 flash_read(int k, UINT32 w)
{
	switch (dg_flash_mode[k])
	{
		default:
		case FM_NORMAL:
			return flash_word_get(k, w);

		case FM_READSTATUS:
		case FM_WRITEBUFFER2:
			return dg_flash_status[k];

		case FM_WRITEBUFFER1:
			return 0x80;	/* extended status register for write buffer flag */

		case FM_READID:
			switch (w & 0xff)
			{
				case 0: return 0x89;	/* Intel */
				case 1: return 0x14;	/* 28F320J5 */
				case 2: return 0;		/* block lock config */
				case 3: return dg_flash_master_lock[k] ? 1 : 0;
			}
			return 0;
	}
}

static void flash_write(int k, UINT32 w, UINT16 data)
{
	switch (dg_flash_mode[k])
	{
		case FM_NORMAL:
		case FM_READSTATUS:
		case FM_READID:
			switch (data & 0xff)
			{
				case 0xf0:
				case 0xff:	dg_flash_mode[k] = FM_NORMAL; break;			/* reset chip mode */
				case 0x90:	dg_flash_mode[k] = FM_READID; break;			/* read ID */
				case 0x40:
				case 0x10:	dg_flash_mode[k] = FM_WRITEPART1; break;		/* program */
				case 0x50:	dg_flash_status[k] = 0x80; dg_flash_mode[k] = FM_READSTATUS; break;	/* clear status reg */
				case 0x20:	dg_flash_mode[k] = FM_CLEARPART1; break;		/* block erase */
				case 0x60:	dg_flash_mode[k] = FM_SETMASTER; break;			/* set master lock */
				case 0x70:	dg_flash_mode[k] = FM_READSTATUS; break;		/* read status */
				case 0xe8:	dg_flash_mode[k] = FM_WRITEBUFFER1; break;		/* write to buffer (StrataFlash) */
				default:
					logerror("flash %d: unknown mode byte %x\n", k, data & 0xff);
					break;
			}
			break;

		case FM_WRITEPART1:
			flash_word_set(k, w, data);
			dg_flash_status[k] = 0x80;
			dg_flash_mode[k] = FM_READSTATUS;
			break;

		case FM_CLEARPART1:
			if ((data & 0xff) == 0xd0)
			{
				/* clear the 64k block containing the current address (as in MAME) */
				UINT32 base = (w * 2) & ~0xffff;
				int i;
				for (i = 0; i < 0x10000; i++)
					FLASH_BYTE(k, base + i) = 0xff;
				timer_set(TIME_IN_SEC(1), k, flash_erase_done);
				dg_flash_status[k] = 0x00;
				dg_flash_mode[k] = FM_READSTATUS;
			}
			else
				logerror("flash %d: unexpected %02x in FM_CLEARPART1\n", k, data & 0xff);
			break;

		case FM_SETMASTER:
			if ((data & 0xff) == 0xf1)
				dg_flash_master_lock[k] = 1;
			else if ((data & 0xff) == 0xd0)
				dg_flash_master_lock[k] = 0;
			dg_flash_mode[k] = FM_READSTATUS;
			break;

		case FM_WRITEBUFFER1:
			dg_wb_count[k] = ((data > 0xf) ? 0xf : data) + 1;
			dg_flash_status[k] = 0x80;
			dg_flash_mode[k] = FM_WRITEBUFFER2;
			dg_wb_bytes[k] = 0;
			break;

		case FM_WRITEBUFFER2:
			if (dg_wb_bytes[k] < dg_wb_count[k])
			{
				if (dg_wb_bytes[k] == 0)
					dg_wb_start[k] = w;
				if (w >= (UINT32)(dg_wb_start[k] + dg_wb_count[k]))
				{
					/* outside the buffer: error, abort */
					dg_flash_status[k] = (1 << 4) | (1 << 5);
					dg_flash_mode[k] = FM_READSTATUS;
				}
				else
					dg_wb_data[k][dg_wb_bytes[k]++] = data;
			}
			else
			{
				if ((data & 0xff) == 0xd0)
				{
					/* confirmation: commit the buffered data */
					int i;
					for (i = 0; i < dg_wb_count[k]; i++)
						flash_word_set(k, (dg_wb_start[k] + i) % FLASH_WORDS, dg_wb_data[k][i]);
					dg_flash_status[k] = 0x80;
				}
				else
					dg_flash_status[k] = (1 << 4) | (1 << 5);
				dg_flash_mode[k] = FM_READSTATUS;
			}
			break;
	}
}


static UINT16 dg_flash_r(UINT32 woffset)
{
	int k = (woffset / FLASH_WORDS) & 7;

	if (!dg_flash_present[k])
		return 0;
	return flash_read(k, woffset % FLASH_WORDS);
}

static void dg_flash_w(UINT32 woffset, UINT16 data)
{
	int k = (woffset / FLASH_WORDS) & 7;
	if (!dg_flash_present[k])
		return;
	flash_write(k, woffset % FLASH_WORDS, data);
}

static READ32_HANDLER( flash32_r )
{
	UINT32 w = offset * 2;
	UINT32 res = 0;
	/* any access to a 16-bit half reads it (byte reads included) */
	if ((mem_mask & 0xffff0000) != 0xffff0000)
		res |= dg_flash_r(w) << 16;
	if ((mem_mask & 0x0000ffff) != 0x0000ffff)
		res |= dg_flash_r(w + 1);
	return res;
}

static WRITE32_HANDLER( flash32_w )
{
	UINT32 w = offset * 2;
	if ((mem_mask & 0xffff0000) != 0xffff0000)
		dg_flash_w(w, data >> 16);
	if ((mem_mask & 0x0000ffff) != 0x0000ffff)
		dg_flash_w(w + 1, data & 0xffff);
}

static NVRAM_HANDLER( dgpix )
{
	int k, i;
	static UINT8 buf[FLASH_SIZE];

	for (k = 0; k < 8; k++)
	{
		if (!dg_flash_present[k])
			continue;
		/* MAME's format: the 16-bit words of the flash window, big endian */
		if (read_or_write)
		{
			for (i = 0; i < FLASH_SIZE; i++)
				buf[i] = FLASH_BYTE(k, i ^ 1);
			mame_fwrite(file, buf, FLASH_SIZE);
		}
		else if (file && mame_fread(file, buf, FLASH_SIZE) == FLASH_SIZE)
		{
			for (i = 0; i < FLASH_SIZE; i++)
				FLASH_BYTE(k, i ^ 1) = buf[i];
		}
		/* otherwise the region (with the patches of the driver init) */
	}
}

/***************************************************************************
    KS0164 sound
***************************************************************************/

#define KS_CPU		1

#define MPUS_RX_FULL	0x01
#define MPUS_TX_FULL	0x02
#define MPUS_RX_CTRL	0x04
#define MPUS_TX_INT		0x40
#define MPUS_RX_INT		0x80

static UINT8 *ks_rom;
static UINT32 ks_rom_len;
static UINT32 ks_rom_mask;
static UINT32 ks_rom_base;		/* bank offset (BMkey boards) */
static int ks_swap;				/* byte order of the sample ROM, see dgpix_ks0164_init() */
static int ks_stream = -1;

static UINT32 ks_bank1_base, ks_bank2_base;
static UINT16 ks_bank1_select, ks_bank2_select;
static UINT16 ks_sregs[0x20][0x20];
static UINT8 ks_mpu_in, ks_mpu_out, ks_mpu_status;
static UINT8 ks_midi_in;
static int ks_midi_in_active;
static UINT8 ks_unk60, ks_voice_select, ks_irqen_76, ks_irqen_77;
static int ks_timer_interrupt;

static const UINT16 ks_sample_dec[0x100] =
{
	0x8000, 0x8400, 0x8800, 0x8c00, 0x9000, 0x9400, 0x9800, 0x9c00,
	0xa000, 0xa400, 0xa800, 0xac00, 0xb000, 0xb400, 0xb800, 0xbc00,
	0x4000, 0x4400, 0x4800, 0x4c00, 0x5000, 0x5400, 0x5800, 0x5c00,
	0x6000, 0x6400, 0x6800, 0x6c00, 0x7000, 0x7400, 0x7800, 0x7c00,
	0xc000, 0xc200, 0xc400, 0xc600, 0xc800, 0xca00, 0xcc00, 0xce00,
	0xd000, 0xd200, 0xd400, 0xd600, 0xd800, 0xda00, 0xdc00, 0xde00,
	0x2000, 0x2200, 0x2400, 0x2600, 0x2800, 0x2a00, 0x2c00, 0x2e00,
	0x3000, 0x3200, 0x3400, 0x3600, 0x3800, 0x3a00, 0x3c00, 0x3e00,
	0xe000, 0xe100, 0xe200, 0xe300, 0xe400, 0xe500, 0xe600, 0xe700,
	0xe800, 0xe900, 0xea00, 0xeb00, 0xec00, 0xed00, 0xee00, 0xef00,
	0x1000, 0x1100, 0x1200, 0x1300, 0x1400, 0x1500, 0x1600, 0x1700,
	0x1800, 0x1900, 0x1a00, 0x1b00, 0x1c00, 0x1d00, 0x1e00, 0x1f00,
	0xf000, 0xf080, 0xf100, 0xf180, 0xf200, 0xf280, 0xf300, 0xf380,
	0xf400, 0xf480, 0xf500, 0xf580, 0xf600, 0xf680, 0xf700, 0xf780,
	0x0800, 0x0880, 0x0900, 0x0980, 0x0a00, 0x0a80, 0x0b00, 0x0b80,
	0x0c00, 0x0c80, 0x0d00, 0x0d80, 0x0e00, 0x0e80, 0x0f00, 0x0f80,
	0xf800, 0xf840, 0xf880, 0xf8c0, 0xf900, 0xf940, 0xf980, 0xf9c0,
	0xfa00, 0xfa40, 0xfa80, 0xfac0, 0xfb00, 0xfb40, 0xfb80, 0xfbc0,
	0x0400, 0x0440, 0x0480, 0x04c0, 0x0500, 0x0540, 0x0580, 0x05c0,
	0x0600, 0x0640, 0x0680, 0x06c0, 0x0700, 0x0740, 0x0780, 0x07c0,
	0xfc00, 0xfc20, 0xfc40, 0xfc60, 0xfc80, 0xfca0, 0xfcc0, 0xfce0,
	0xfd00, 0xfd20, 0xfd40, 0xfd60, 0xfd80, 0xfda0, 0xfdc0, 0xfde0,
	0x0200, 0x0220, 0x0240, 0x0260, 0x0280, 0x02a0, 0x02c0, 0x02e0,
	0x0300, 0x0320, 0x0340, 0x0360, 0x0380, 0x03a0, 0x03c0, 0x03e0,
	0xfe00, 0xfe10, 0xfe20, 0xfe30, 0xfe40, 0xfe50, 0xfe60, 0xfe70,
	0xfe80, 0xfe90, 0xfea0, 0xfeb0, 0xfec0, 0xfed0, 0xfee0, 0xfef0,
	0x0100, 0x0110, 0x0120, 0x0130, 0x0140, 0x0150, 0x0160, 0x0170,
	0x0180, 0x0190, 0x01a0, 0x01b0, 0x01c0, 0x01d0, 0x01e0, 0x01f0,
	0x0000, 0x0008, 0x0010, 0x0018, 0x0020, 0x0028, 0x0030, 0x0038,
	0x0040, 0x0048, 0x0050, 0x0058, 0x0060, 0x0068, 0x0070, 0x0078,
	0xff80, 0xff88, 0xff90, 0xff98, 0xffa0, 0xffa8, 0xffb0, 0xffb8,
	0xffc0, 0xffc8, 0xffd0, 0xffd8, 0xffe0, 0xffe8, 0xfff0, 0xfff8,
};

static UINT32 ks_rom_lenmask;	/* ks_rom_len - 1 when it is a power of 2 */

static INLINE UINT8 ks_byte(UINT32 a)
{
	UINT32 i = ks_rom_base + ((a & ks_rom_mask) ^ ks_swap);
	return ks_rom[ks_rom_lenmask ? (i & ks_rom_lenmask) : (i % ks_rom_len)];
}

static INLINE UINT16 ks_word(UINT32 a)
{
	a &= ~1;
	return (ks_byte(a) << 8) | ks_byte(a + 1);
}

static void ks_set_irq(int line, int state)
{
	/* from the KS0164 itself (its registers), change the line at once: the
	   interrupt handlers acknowledge the timer and re-enable interrupts a few
	   instructions later */
	if (cpu_getactivecpu() == KS_CPU)
		ks0164_set_irq_line(line, state);
	else
		cpu_set_irq_line(KS_CPU, line, state);
}

/* program ROM words for the CPU core, same as ks_rom_r */
static UINT16 ks_fetch_r(UINT32 address)
{
	return ks_word(address);
}

/* KS0164 CPU memory map */
static READ16_HANDLER( ks_vec_r )		{ return ks_word(offset << 1); }
static READ16_HANDLER( ks_rom_r )		{ return ks_word((offset << 1) + 0x80); }
static READ16_HANDLER( ks_bank1_r )		{ return ks_word(((offset << 1) & 0x3fff) | ks_bank1_base); }
static READ16_HANDLER( ks_bank2_r )		{ return ks_word(((offset << 1) & 0x3fff) | ks_bank2_base); }

static READ16_HANDLER( ks_voice_r )
{
	stream_update(ks_stream, 0);
	return ks_sregs[ks_voice_select & 0x1f][offset];
}

static WRITE16_HANDLER( ks_voice_w )
{
	stream_update(ks_stream, 0);
	COMBINE_DATA(&ks_sregs[ks_voice_select & 0x1f][offset]);
}

static READ16_HANDLER( ks_6061_r )		{ return (ks_unk60 << 8) | ks_voice_select; }

static WRITE16_HANDLER( ks_6061_w )
{
	if (ACCESSING_MSB16)
		ks_unk60 = data >> 8;
	if (ACCESSING_LSB16)
		ks_voice_select = data & 0xff;
}

static READ16_HANDLER( ks_bank1_select_r )	{ return ks_bank1_select; }
static READ16_HANDLER( ks_bank2_select_r )	{ return ks_bank2_select; }

static WRITE16_HANDLER( ks_bank1_select_w )
{
	COMBINE_DATA(&ks_bank1_select);
	ks_bank1_base = ks_bank1_select << 14;
}

static WRITE16_HANDLER( ks_bank2_select_w )
{
	COMBINE_DATA(&ks_bank2_select);
	ks_bank2_base = ks_bank2_select << 14;
}

/* 0x68: MPU-401 data (from the host), 0x69: MPU-401 interrupt status */
static READ16_HANDLER( ks_mpu_r )
{
	UINT16 res = ks_mpu_status;
	if (ACCESSING_MSB16)
	{
		ks_mpu_status &= ~MPUS_RX_FULL;
		ks_set_irq(11, CLEAR_LINE);
		res |= ks_mpu_in << 8;
	}
	return res;
}

static WRITE16_HANDLER( ks_mpu_w )
{
	if (ACCESSING_MSB16)
	{
		ks_mpu_out = data >> 8;
		ks_mpu_status |= MPUS_TX_FULL;
	}
	if (ACCESSING_LSB16)
	{
		ks_mpu_status = (ks_mpu_status & ~(MPUS_RX_INT|MPUS_TX_INT)) | (data & (MPUS_RX_INT|MPUS_TX_INT));
		ks_set_irq(11, (ks_mpu_status & (MPUS_RX_INT|MPUS_RX_FULL)) == (MPUS_RX_INT|MPUS_RX_FULL) ? ASSERT_LINE : CLEAR_LINE);
	}
}

/* 0x6c: MIDI data, 0x6d: MIDI status (the MIDI port is not connected here) */
static READ16_HANDLER( ks_midi_r )
{
	UINT16 res = ks_midi_in_active ? 1 : 0;
	if (ACCESSING_MSB16)
	{
		ks_midi_in_active = 0;
		ks_set_irq(6, CLEAR_LINE);
		res |= ks_midi_in << 8;
	}
	return res;
}

static WRITE16_HANDLER( ks_midi_w )
{
}

/* 0x76/0x77: interrupt enables */
static READ16_HANDLER( ks_irqen_r )		{ return (ks_irqen_76 << 8) | ks_irqen_77; }

static WRITE16_HANDLER( ks_irqen_w )
{
	if (ACCESSING_MSB16)
	{
		ks_irqen_76 = data >> 8;
		if (ks_irqen_76 & 0x40)
			ks_set_irq(14, ks_timer_interrupt ? ASSERT_LINE : CLEAR_LINE);
		else
		{
			ks_timer_interrupt = 0;
			ks_set_irq(14, CLEAR_LINE);
		}
	}
	if (ACCESSING_LSB16)
		ks_irqen_77 = data & 0xff;
}

static MEMORY_READ16_START( ks0164_readmem )
	{ 0x0000, 0x001f, ks_vec_r },
	{ 0x0020, 0x005f, ks_voice_r },
	{ 0x0060, 0x0061, ks_6061_r },
	{ 0x0062, 0x0063, ks_bank1_select_r },
	{ 0x0064, 0x0065, ks_bank2_select_r },
	{ 0x0068, 0x0069, ks_mpu_r },
	{ 0x006c, 0x006d, ks_midi_r },
	{ 0x0076, 0x0077, ks_irqen_r },
	{ 0x0080, 0x3fff, ks_rom_r },
	{ 0x4000, 0x7fff, ks_bank1_r },
	{ 0x8000, 0xbfff, ks_bank2_r },
	{ 0xe000, 0xffff, MRA16_RAM },
MEMORY_END

static MEMORY_WRITE16_START( ks0164_writemem )
	{ 0x0020, 0x005f, ks_voice_w },
	{ 0x0060, 0x0061, ks_6061_w },
	{ 0x0062, 0x0063, ks_bank1_select_w },
	{ 0x0064, 0x0065, ks_bank2_select_w },
	{ 0x0068, 0x0069, ks_mpu_w },
	{ 0x006c, 0x006d, ks_midi_w },
	{ 0x0076, 0x0077, ks_irqen_w },
	{ 0x4000, 0xbfff, MWA16_NOP },	/* the banks map the (read only) sound ROM */
	{ 0xe000, 0xffff, MWA16_RAM },
MEMORY_END

static void ks_timer_tick(int param)
{
	ks_timer_interrupt = 1;
	if (ks_irqen_76 & 0x40)
		ks_set_irq(14, ASSERT_LINE);
}

/* host side of the MPU-401 interface */
static void ks_mpuin_set(int control, UINT8 data)
{
	ks_mpu_in = data;
	if (control)
		ks_mpu_status |= MPUS_RX_CTRL;
	else
		ks_mpu_status &= ~MPUS_RX_CTRL;
	ks_mpu_status |= MPUS_RX_FULL;
	if (ks_mpu_status & MPUS_RX_INT)
		ks_set_irq(11, ASSERT_LINE);
}

static void ks0164_update(int param, INT16 **buffer, int length)
{
	INT16 *bl = buffer[0], *br = buffer[1];
	int sample, voice;

	for (sample = 0; sample < length; sample++)
	{
		INT32 suml = 0, sumr = 0;

		for (voice = 0; voice < 0x20; voice++)
		{
			UINT16 *regs = ks_sregs[voice];
			if (regs[0] & 0x0001)
			{
				UINT64 current = ((UINT64)regs[1] << 32) | ((UINT64)regs[2] << 16) | regs[3];
				UINT32 adr = (UINT32)(current >> 16);
				INT16 samp0, samp1, samp;
				UINT32 step, shift;
				UINT64 end;

				switch (regs[0] & 0x8400)
				{
					case 0x0000:	/* 16 bits linear */
						samp0 = ks_word(2 * adr);
						samp1 = ks_word(2 * adr + 2);
						break;
					case 0x8400:	/* 8 bits compressed */
						samp0 = ks_sample_dec[ks_byte(adr)];
						samp1 = ks_sample_dec[ks_byte(adr + 1)];
						break;
					default:
						samp0 = samp1 = 0;
						break;
				}

				samp = samp0 + (INT16)((((INT32)samp1 - samp0) * (INT32)(current & 0xffff)) >> 16);
				step = 0x10000 | (regs[8] & ~0xf);
				shift = regs[8] & 0xf;
				if (shift >= 0x8)
					step >>= 0x10 - shift;
				else if (shift)
					step <<= shift;
				current += step;
				end = ((UINT64)regs[0xd] << 32) | ((UINT64)regs[0xe] << 16) | regs[0xf];
				if (current >= end)
				{
					if (regs[0] & 8)
					{
						UINT64 loop = ((UINT64)regs[9] << 32) | ((UINT64)regs[0xa] << 16) | regs[0xb];
						while (current >= end)
							current = current - end + loop;
					}
					else
					{
						regs[0] = ~1;
						regs[0xc] = 0;
						regs[0x10] = regs[0x12] = regs[0x14] = regs[0x16] = 0;
					}
				}
				regs[1] = (UINT16)(current >> 32);
				regs[2] = (UINT16)(current >> 16);
				regs[3] = (UINT16)current;

				suml += (INT32)(((INT64)samp * regs[0x12] * regs[0x16]) >> 32);
				sumr += (INT32)(((INT64)samp * regs[0x10] * regs[0x14]) >> 32);
				if (regs[0xc])
				{
					regs[0x10] += regs[0x11];
					regs[0x12] += regs[0x13];
					regs[0x14] += regs[0x15];
					regs[0x16] += regs[0x17];
					regs[0xc]--;
				}
			}
		}

		/* MAME: put_int(sample, sum, 32768 * 32) */
		suml /= 32;
		sumr /= 32;
		bl[sample] = (suml > 32767) ? 32767 : (suml < -32768) ? -32768 : suml;
		br[sample] = (sumr > 32767) ? 32767 : (sumr < -32768) ? -32768 : sumr;
	}
}

static int ks0164_sh_start(const struct MachineSound *msound)
{
	const char *names[] = { "KS0164 L", "KS0164 R" };
	int vols[] = { MIXER(100, MIXER_PAN_LEFT), MIXER(100, MIXER_PAN_RIGHT) };

	ks_stream = stream_init_multi(2, names, vols, 16934400 / 3 / 2 / 2 / 32, 0, ks0164_update);
	return 0;
}

static void ks0164_sh_stop(void)
{
	ks_stream = -1;
}

static struct CustomSound_interface ks0164_custom_interface =
{
	ks0164_sh_start,
	ks0164_sh_stop,
	0
};

static void ks0164_reset_state(void)
{
	ks_bank1_select = ks_bank2_select = 0;
	ks_bank1_base = ks_bank2_base = 0;
	memset(ks_sregs, 0, sizeof(ks_sregs));
	ks_unk60 = 0;
	ks_voice_select = 0;
	ks_irqen_76 = ks_irqen_77 = 0;
	ks_timer_interrupt = 0;
	ks_mpu_in = ks_mpu_out = ks_mpu_status = 0;
	ks_midi_in = 0;
	ks_midi_in_active = 0;
}

/***************************************************************************
    Main CPU
***************************************************************************/

static data16_t *dg_vram;
static int dg_vbuffer;
static int dg_old_vbuf;
static int dg_bmkey;

static void dg_vram_word_w(UINT32 offset, UINT16 data)
{
	if (~data & 0x8000)
		dg_vram[offset + (0x40000 / 2) * dg_vbuffer] = data;
}

static READ32_HANDLER( dg_vram_r )
{
	data16_t *v = &dg_vram[offset * 2 + (0x40000 / 2) * dg_vbuffer];
	return (v[0] << 16) | v[1];
}

static WRITE32_HANDLER( dg_vram_w )
{
	/* only full 16-bit writes */
	if (!(mem_mask & 0xffff0000))
		dg_vram_word_w(offset * 2, data >> 16);
	if (!(mem_mask & 0x0000ffff))
		dg_vram_word_w(offset * 2 + 1, data & 0xffff);
}

/* Wait loops that only poll the vblank port (King of Dynast Gear): when the
   loop has just gone round once with the same port value, it will keep doing
   exactly the same until the end of the time slice (the port only changes
   between slices), so the whole iterations left in the slice are skipped by
   taking their cycles: the CPU stops at the same instruction, with the same
   cycle count, as if it had run them. */
static UINT32 dg_poll_pc;
static UINT64 dg_poll_last_cycles;
static UINT32 dg_poll_last_delta;
static UINT32 dg_poll_last_value;

static READ32_HANDLER( dg_vblank_r )
{
	UINT32 value = readinputport(0);

	/* burn a bunch of cycles because this is polled frequently during busy loops */
	activecpu_adjust_icount(-100);

	if (dg_poll_pc && activecpu_get_pc() == dg_poll_pc)
	{
		UINT64 now = activecpu_gettotalcycles64();
		UINT32 delta = (UINT32)(now - dg_poll_last_cycles);

		if (delta != 0 && delta < 1000 && delta == dg_poll_last_delta && value == dg_poll_last_value && hyperstone_ICount > 0)
		{
			UINT32 skip = ((UINT32)(hyperstone_ICount - 1) / delta) * delta;
			activecpu_adjust_icount(-(int)skip);
			now += skip;
		}
		dg_poll_last_delta = delta;
		dg_poll_last_cycles = now;
		dg_poll_last_value = value;
	}
	return value;
}

static WRITE32_HANDLER( dg_vbuffer_w )
{
	if (dg_old_vbuf == 3 && (data & 3) == 2)
		dg_vbuffer ^= 1;
	dg_old_vbuf = data & 3;
}

static WRITE32_HANDLER( dg_coin_w )
{
	coin_counter_w(0, data & 1);
	coin_counter_w(1, data & 2);
}

static READ32_HANDLER( dg_inputs_r )
{
	return readinputport(1) | (readinputport(2) << 16);
}

static READ32_HANDLER( dg_mpu_data_r )
{
	if (!(mem_mask & 0xff))
	{
		ks_mpu_status &= ~MPUS_TX_FULL;
		return ks_mpu_out;
	}
	return 0;
}

static WRITE32_HANDLER( dg_mpu_data_w )
{
	if (!(mem_mask & 0xff))
		ks_mpuin_set(0, data & 0xff);
}

static READ32_HANDLER( dg_mpu_status_r )
{
	UINT8 res = 0x3f;
	if (!(ks_mpu_status & MPUS_TX_FULL))
		res |= 0x80;
	if (ks_mpu_status & MPUS_RX_FULL)
		res |= 0x40;
	return res;
}

static WRITE32_HANDLER( dg_mpu_ctrl_w )
{
	if (!(mem_mask & 0xff))
		ks_mpuin_set(1, data & 0xff);
}

static void dg_sound_bank(int data)
{
	UINT32 bank_addr = data * 0x400000;
	if (bank_addr >= ks_rom_len)
		return;
	ks_rom_base = bank_addr;

	/* as in MAME: the program of the KS0164 changed, disable all the voices and reset its CPU */
	{
		int voice;
		for (voice = 0; voice < 0x20; voice++)
			ks_sregs[voice][0] &= ~1;
	}
	cpu_set_reset_line(KS_CPU, PULSE_LINE);
}

static WRITE32_HANDLER( dg_sound_bank_w )
{
	/* 16-bit register at 0xe1000000 */
	if (!(mem_mask & 0xffff0000))
		dg_sound_bank(data >> 16);
}

static MEMORY_READ32_START( dgpix_readmem )
	{ 0x00000000, 0x007fffff, MRA32_RAM },
	{ 0x40000000, 0x4003ffff, dg_vram_r },
	{ 0xf0c8b440, 0xf0c8b447, MRA32_NOP },	/* polled by xfiles (protection related?), unmapped in MAME */
	{ 0xe0000000, 0xe3ffffff, flash32_r },
	{ 0xfe000000, 0xffffffff, MRA32_BANK1 },
MEMORY_END

static MEMORY_WRITE32_START( dgpix_writemem )
	{ 0x00000000, 0x007fffff, MWA32_RAM },
	{ 0x40000000, 0x4003ffff, dg_vram_w },
	{ 0xe0000000, 0xe3ffffff, flash32_w },
	{ 0xfe000000, 0xffffffff, MWA32_ROM },
MEMORY_END

static PORT_READ32_START( dgpix_readport )
	{ 0x0200, 0x0203, MRA32_NOP },	/* used to sync with the protection PIC? tested bits 0 and 1 */
	{ 0x0400, 0x0403, dg_vblank_r },
	{ 0x0a10, 0x0a13, dg_inputs_r },
	{ 0x0c80, 0x0c83, dg_mpu_data_r },
	{ 0x0c84, 0x0c87, dg_mpu_status_r },
PORT_END

static PORT_WRITE32_START( dgpix_writeport )
	{ 0x0200, 0x0203, dg_coin_w },
	{ 0x0400, 0x0403, dg_vbuffer_w },
	{ 0x0c00, 0x0c03, MWA32_NOP },	/* writes only: 1, 0, 1 at startup */
	{ 0x0c80, 0x0c83, dg_mpu_data_w },
	{ 0x0c84, 0x0c87, dg_mpu_ctrl_w },
PORT_END

/***************************************************************************
    Video
***************************************************************************/

static PALETTE_INIT( dgpix )
{
	int i;
	for (i = 0; i < 0x8000; i++)	/* BGR_555 */
		palette_set_color(i, pal5bit(i), pal5bit(i >> 5), pal5bit(i >> 10));
}

static VIDEO_START( dgpix )
{
	dg_vram = auto_malloc(0x40000 * sizeof(data16_t));
	memset(dg_vram, 0, 0x40000 * sizeof(data16_t));
	state_save_register_UINT16("dgpix", 0, "vram", dg_vram, 0x40000);
	return 0;
}

static VIDEO_UPDATE( dgpix )
{
	int x, y;
	for (y = cliprect->min_y; y <= cliprect->max_y; y++)
	{
		const data16_t *src = &dg_vram[(dg_vbuffer ? 0 : 0x20000) | (y << 9)];
		UINT16 *dest = (UINT16 *)bitmap->line[y];
		for (x = cliprect->min_x; x <= cliprect->max_x; x++)
			dest[x] = Machine->pens[src[x] & 0x7fff];
	}
}

/***************************************************************************
    Input ports
***************************************************************************/

#define DGPIX_VBLANK \
	PORT_START	/* VBLANK */ \
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_VBLANK ) \
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_VBLANK )	/* value 2 is used by fmaniac3 */ \
	PORT_BIT( 0xfffc, IP_ACTIVE_LOW, IPT_UNUSED )

#define DGPIX_INPUTS_HI \
	PORT_START	/* INPUTS bits 16-31 */ \
	PORT_SERVICE_NO_TOGGLE( 0x0001, IP_ACTIVE_LOW ) \
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_UNUSED ) \
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_SERVICE1 ) \
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_UNUSED ) \
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_COIN1 ) \
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_COIN2 ) \
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_START1 ) \
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START2 ) \
	PORT_BIT( 0xff00, IP_ACTIVE_LOW, IPT_UNUSED )

INPUT_PORTS_START( dgpix )
	DGPIX_VBLANK

	PORT_START	/* INPUTS bits 0-15 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x00c0, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_8WAY | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0xc000, IP_ACTIVE_LOW, IPT_UNUSED )

	DGPIX_INPUTS_HI
INPUT_PORTS_END

INPUT_PORTS_START( btplay2k )
	DGPIX_VBLANK

	PORT_START	/* INPUTS bits 0-15 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON5 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON5 | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNUSED )

	DGPIX_INPUTS_HI
INPUT_PORTS_END

INPUT_PORTS_START( letsdnce )
	DGPIX_VBLANK

	PORT_START	/* INPUTS bits 0-15 */
	PORT_BITX(0x0001, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1, "P1 Up", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0002, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1, "P1 Down", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0004, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1, "P1 Left", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0008, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1, "P1 Right", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON5 | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON6 | IPF_PLAYER1 )
	PORT_BIT( 0x00c0, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BITX(0x0100, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2, "P2 Up", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0200, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2, "P2 Down", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0400, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2, "P2 Left", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BITX(0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2, "P2 Right", IP_KEY_DEFAULT, IP_JOY_DEFAULT )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_BUTTON5 | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON6 | IPF_PLAYER2 )
	PORT_BIT( 0xc000, IP_ACTIVE_LOW, IPT_UNUSED )

	DGPIX_INPUTS_HI
INPUT_PORTS_END

/***************************************************************************
    Machine drivers
***************************************************************************/

static MACHINE_INIT( dgpix )
{
	dg_vbuffer = 0;
	dg_old_vbuf = 3;
	ks0164_reset_state();
	timer_pulse(TIME_IN_MSEC(1), 0, ks_timer_tick);
	if (dg_bmkey)
	{
		ks_rom_base = 0;
		cpu_set_reset_line(KS_CPU, PULSE_LINE);
	}
}

static MACHINE_DRIVER_START( dgpix )
	MDRV_CPU_ADD(E132XT, 20000000*4)	/* 4x internal multiplier */
	MDRV_CPU_MEMORY(dgpix_readmem,dgpix_writemem)
	MDRV_CPU_PORTS(dgpix_readport,dgpix_writeport)

	MDRV_CPU_ADD(KS0164, 16934400/6)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU)
	MDRV_CPU_MEMORY(ks0164_readmem,ks0164_writemem)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(2500)	/* not accurate */

	MDRV_MACHINE_INIT(dgpix)
	MDRV_NVRAM_HANDLER(dgpix)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER)
	MDRV_SCREEN_SIZE(512, 256)
	MDRV_VISIBLE_AREA(0, 319, 0, 239)
	MDRV_PALETTE_LENGTH(0x8000)

	MDRV_PALETTE_INIT(dgpix)
	MDRV_VIDEO_START(dgpix)
	MDRV_VIDEO_UPDATE(dgpix)

	/* sound hardware */
	MDRV_SOUND_ATTRIBUTES(SOUND_SUPPORTS_STEREO)
	MDRV_SOUND_ADD(CUSTOM, ks0164_custom_interface)
MACHINE_DRIVER_END

/***************************************************************************
    ROMs
***************************************************************************/

ROM_START( elfin )
	ROM_REGION32_BE( 0x800000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x10000, REGION_CPU2, ROMREGION_ERASE00 ) /* KS0164 internal RAM */
	ROM_REGION32_BE( 0x2000000, REGION_USER1, ROMREGION_ERASE00 ) /* flash 0-7 (Hyperstone code and data) */
	ROM_LOAD16_WORD_SWAP( "flash.u8", 0x1800000, 0x400000, CRC(eb56d7ca) SHA1(7c1cfcc68579cf3bdd9707da7d745a410223b8d9) )
	ROM_LOAD16_WORD_SWAP( "flash.u9", 0x1c00000, 0x400000, CRC(cbf64ef4) SHA1(1a231872ee14e6d718c3f8888185ede7483e79dd) ) /* game settings & highscores are saved in here */

	ROM_REGION( 0x400000, REGION_SOUND1, 0 ) /* sound ROM */
	ROM_LOAD( "flash.u10", 0x0000000, 0x400000, CRC(d378fe55) SHA1(5cc7bc5ae258cd48816857793a262e7c6c330795) )

	ROM_REGION( 0x1000, REGION_USER2, ROMREGION_DISPOSE ) /* PIC */
	ROM_LOAD( "elfin_pic",  0x0000, 0x1000, NO_DUMP ) /* protected */
ROM_END

ROM_START( jumpjump )
	ROM_REGION32_BE( 0x800000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x10000, REGION_CPU2, ROMREGION_ERASE00 ) /* KS0164 internal RAM */
	ROM_REGION32_BE( 0x2000000, REGION_USER1, ROMREGION_ERASE00 ) /* flash 0-7 (Hyperstone code and data) */
	ROM_LOAD16_WORD_SWAP( "jumpjump.u8", 0x1800000, 0x400000, CRC(210dfd8b) SHA1(a1aee4ec8c01832e77d2e4e334a62c246d7e3635) )
	ROM_LOAD16_WORD_SWAP( "jumpjump.u9", 0x1c00000, 0x400000, CRC(16d1e352) SHA1(3c43974fb8d90b0c84472dd9f2167eb983142095) )

	ROM_REGION( 0x400000, REGION_SOUND1, 0 ) /* sound ROM */
	ROM_LOAD( "jumpjump.u10", 0x0000000, 0x400000, CRC(2152ecce) SHA1(522d389952a07fa0830ca8aaa6de3aacf834e32e) )

	ROM_REGION( 0x1000, REGION_USER2, ROMREGION_DISPOSE ) /* PIC */
	ROM_LOAD( "jumpjump_pic",  0x0000, 0x1000, NO_DUMP ) /* protected - labeled S831D dgPIX-PR1 */
ROM_END

ROM_START( xfiles )
	ROM_REGION32_BE( 0x800000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x10000, REGION_CPU2, ROMREGION_ERASE00 ) /* KS0164 internal RAM */
	ROM_REGION32_BE( 0x2000000, REGION_USER1, ROMREGION_ERASE00 ) /* flash 0-7 (Hyperstone code and data) */
	ROM_LOAD16_WORD_SWAP( "flash.u8", 0x1800000, 0x400000, CRC(231ad82a) SHA1(a1cc5c4122605e564d51137f1dca2afa82616202) )
	ROM_LOAD16_WORD_SWAP( "flash.u9", 0x1c00000, 0x400000, CRC(d68994b7) SHA1(c1752d6795f7aaa6beef73643327205a1c32f0f5) )

	ROM_REGION( 0x400000, REGION_SOUND1, 0 ) /* sound ROM */
	ROM_LOAD( "flash.u10", 0x0000000, 0x400000, CRC(1af33cda) SHA1(9bbcfb07a4a5bcff3efc1c7bcc51bc16c47ca9e6) )

	ROM_REGION( 0x1000, REGION_USER2, ROMREGION_DISPOSE ) /* PIC */
	ROM_LOAD( "xfiles_pic",  0x0000, 0x1000, NO_DUMP ) /* protected */
ROM_END

ROM_START( xfilesk )
	ROM_REGION32_BE( 0x800000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x10000, REGION_CPU2, ROMREGION_ERASE00 ) /* KS0164 internal RAM */
	ROM_REGION32_BE( 0x2000000, REGION_USER1, ROMREGION_ERASE00 ) /* flash 0-7 (Hyperstone code and data) */
	ROM_LOAD16_WORD_SWAP( "u8.bin", 0x1800000, 0x400000, CRC(3b2c2bc1) SHA1(1c07fb5bd8a8c9b5fb169e6400fef845f3aee7aa) )
	ROM_LOAD16_WORD_SWAP( "u9.bin", 0x1c00000, 0x400000, CRC(6ecdd1eb) SHA1(e26c9711e589865cc75ec693d382758fa52528b8) )

	ROM_REGION( 0x400000, REGION_SOUND1, 0 ) /* sound ROM */
	ROM_LOAD( "u10.bin", 0x0000000, 0x400000, CRC(f2ef1eb9) SHA1(d033d140fce6716d7d78509aa5387829f0a1404c) )

	ROM_REGION( 0x1000, REGION_USER2, ROMREGION_DISPOSE ) /* PIC */
	ROM_LOAD( "xfilesk_pic",  0x0000, 0x1000, NO_DUMP ) /* protected - same PIC as parent?? */
ROM_END

ROM_START( kdynastg )
	ROM_REGION32_BE( 0x800000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x10000, REGION_CPU2, ROMREGION_ERASE00 ) /* KS0164 internal RAM */
	ROM_REGION32_BE( 0x2000000, REGION_USER1, ROMREGION_ERASE00 ) /* flash 0-7 (Hyperstone code and data) */
	ROM_LOAD16_WORD_SWAP( "flash.u6", 0x1000000, 0x400000, CRC(280dd64e) SHA1(0e23b227b1183fb5591c3a849b5a5fe7faa23cc8) )
	ROM_LOAD16_WORD_SWAP( "flash.u7", 0x1400000, 0x400000, CRC(f9125894) SHA1(abaad31f7a02143ea7029e47e6baf2976365f70c) )
	ROM_LOAD16_WORD_SWAP( "flash.u8", 0x1800000, 0x400000, CRC(1016b61c) SHA1(eab4934e1f41cc26259e5187a94ceebd45888a94) )
	ROM_LOAD16_WORD_SWAP( "flash.u9", 0x1c00000, 0x400000, CRC(093d9243) SHA1(2a643acc7144193aaa3606a84b0c67aadb4c543b) )

	ROM_REGION( 0x400000, REGION_SOUND1, 0 ) /* sound ROM */
	ROM_LOAD( "flash.u10", 0x0000000, 0x400000, CRC(3f103cb1) SHA1(2ff9bd73f3005f09d872018b81c915b01d6703f5) )

	ROM_REGION( 0x1000, REGION_USER2, ROMREGION_DISPOSE ) /* PIC */
	ROM_LOAD( "kdynastg_pic",  0x0000, 0x1000, NO_DUMP ) /* protected */
ROM_END

ROM_START( letsdnce )
	ROM_REGION32_BE( 0x800000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x10000, REGION_CPU2, ROMREGION_ERASE00 ) /* KS0164 internal RAM */
	ROM_REGION32_BE( 0x2000000, REGION_USER1, ROMREGION_ERASE00 ) /* flash 0-7 (Hyperstone code and data) */
	ROM_LOAD16_WORD_SWAP( "flash.u9", 0x1800000, 0x400000, CRC(90e181d6) SHA1(c698b842c045f95a5f3a5483b5e5d12ca06c8f08) )
	ROM_LOAD16_WORD_SWAP( "flash.u10", 0x1c00000, 0x400000, CRC(1416acb3) SHA1(097b89d5cebeaa29742abec8ed84b50313f0b387) )

	ROM_REGION( 0x1c00000, REGION_SOUND1, 0 ) /* sound ROMs */
	ROM_LOAD( "flash.u20", 0x0000000, 0x400000, CRC(e88ccc12) SHA1(6d988fe337a166f6e77ed67e83de7a64688958d1) )
	ROM_LOAD( "flash.u21", 0x0400000, 0x400000, CRC(ffbbde83) SHA1(a6307d782024cd1b6c9fd83ffeef64c31c6bd22d) )
	ROM_LOAD( "flash.u22", 0x0800000, 0x400000, CRC(068c376a) SHA1(622db2b76d84d53bc235fd77aea85cdb2d8c286c) )
	ROM_LOAD( "flash.u23", 0x0c00000, 0x400000, CRC(ab033dc7) SHA1(e46c0902bc5cc2608011bbb27fb136d9ccae1789) )
	ROM_LOAD( "flash.u24", 0x1000000, 0x400000, CRC(23a556d8) SHA1(8ed58febbb1c51f4315494859afa04c916155471) )
	ROM_LOAD( "flash.u25", 0x1400000, 0x400000, CRC(2a0f0e06) SHA1(9b1d6978a72c354aa1ef97ca4aa5902985f0aaed) )
	ROM_LOAD( "flash.u26", 0x1800000, 0x400000, CRC(2a0c396b) SHA1(a8eead3de11c85997c930f000ed48c783bcee07c) )

	ROM_REGION( 0x1000, REGION_USER2, ROMREGION_DISPOSE ) /* PIC */
	ROM_LOAD( "letsdnce_pic",  0x0000, 0x1000, NO_DUMP ) /* protected - labeled S831D dgPIX-PR1 */

	ROM_REGION( 0x117, REGION_USER3, ROMREGION_DISPOSE )
	ROM_LOAD( "palce16v8h.u11",  0x0000, 0x117, CRC(47e474c9) SHA1(f13ef4050072ab000a45140c180a3b97dacd8675) )
ROM_END

ROM_START( btplay2k )
	ROM_REGION32_BE( 0x800000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x10000, REGION_CPU2, ROMREGION_ERASE00 ) /* KS0164 internal RAM */
	ROM_REGION32_BE( 0x2000000, REGION_USER1, ROMREGION_ERASE00 ) /* flash 0-7 (Hyperstone code and data) */
	ROM_LOAD16_WORD_SWAP( "flash.u9", 0x1800000, 0x400000, CRC(28d5a2cb) SHA1(69082810849031379018babe6d87c5528e97cfba) )
	ROM_LOAD16_WORD_SWAP( "flash.u10", 0x1c00000, 0x400000, CRC(4f6c963b) SHA1(775df9c33ff73a85bf478e695f09577d3a07c997) )

	ROM_REGION( 0x1c00000, REGION_SOUND1, 0 )
	ROM_LOAD( "flash.u20", 0x0000000, 0x400000, CRC(cbbb5c11) SHA1(dfc9eeadb077efb86277ff73fbd0e51608c2a2eb) )
	ROM_LOAD( "flash.u21", 0x0400000, 0x400000, CRC(f1dc0d33) SHA1(6e1e4f8da2a8ea59703e8684613c05a05c60d0ac) )
	ROM_LOAD( "flash.u22", 0x0800000, 0x400000, CRC(b783feb6) SHA1(86ca43262a4ccd64f4bd079ad8eaa0a3c113db1f) )
	ROM_LOAD( "flash.u23", 0x0c00000, 0x400000, CRC(fa298e11) SHA1(9c54d4f37fd2ed367b6f9fdb01c361b25b6f2048) )
	ROM_LOAD( "flash.u24", 0x1000000, 0x400000, CRC(29827f0c) SHA1(050e6ed33cf38d5ed45b7d05d039e618f06b5c5b) )
	ROM_LOAD( "flash.u25", 0x1400000, 0x400000, CRC(81b974fa) SHA1(30c11fa926437f144fa6929df2eb85751777bcac) )
	ROM_LOAD( "flash.u26", 0x1800000, 0x400000, CRC(6ff2f3ec) SHA1(8193851b5fdf5248d328f14c0edc2501d12233f3) )

	ROM_REGION( 0x1000, REGION_USER2, ROMREGION_DISPOSE ) /* PIC */
	ROM_LOAD( "btplay2k_pic",  0x0000, 0x1000, NO_DUMP ) /* protected - labeled S831D dgPIX-PR1 */

	ROM_REGION( 0x117, REGION_USER3, ROMREGION_DISPOSE )
	ROM_LOAD( "palce16v8h.u11",  0x0000, 0x117, CRC(47e474c9) SHA1(f13ef4050072ab000a45140c180a3b97dacd8675) )
ROM_END

ROM_START( fmaniac2p )
	ROM_REGION32_BE( 0x800000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x10000, REGION_CPU2, ROMREGION_ERASE00 ) /* KS0164 internal RAM */
	ROM_REGION32_BE( 0x2000000, REGION_USER1, ROMREGION_ERASE00 ) /* flash 0-7 (Hyperstone code and data) */
	ROM_LOAD16_WORD_SWAP( "flash.u8", 0x1800000, 0x400000, CRC(acc7da30) SHA1(8c4ffbf646777104a0e108c9d1b49446c12adddc) )
	ROM_LOAD16_WORD_SWAP( "flash.u9", 0x1c00000, 0x400000, CRC(b7f7079d) SHA1(2c97d106a8a28e6fa2a18fb324412533e24f46cc) )

	ROM_REGION( 0x400000, REGION_SOUND1, 0 ) /* sound ROM */
	ROM_LOAD( "flash.u10", 0x0000000, 0x400000, CRC(9a4b15fa) SHA1(64a7c6eff049b15a005a9f2d87b340c81c2ee69c) )

	ROM_REGION( 0x1000, REGION_USER2, ROMREGION_DISPOSE ) /* PIC */
	/* not present */
ROM_END

ROM_START( fmaniac3 )
	ROM_REGION32_BE( 0x800000, REGION_CPU1, ROMREGION_ERASE00 ) /* work RAM */
	ROM_REGION16_BE( 0x10000, REGION_CPU2, ROMREGION_ERASE00 ) /* KS0164 internal RAM */
	ROM_REGION32_BE( 0x2000000, REGION_USER1, ROMREGION_ERASE00 ) /* flash 0-7 (Hyperstone code and data) */
	ROM_LOAD16_WORD_SWAP( "flash.u8", 0x1800000, 0x400000, CRC(dc08a224) SHA1(4d14145eb84ad13674296f81e90b9d60403fa0de) )
	ROM_LOAD16_WORD_SWAP( "flash.u9", 0x1c00000, 0x400000, CRC(c1fee95f) SHA1(0ed5ed9fa18e7da9242a6df2c210c46de25a2281) )

	ROM_REGION( 0x400000, REGION_SOUND1, 0 ) /* sound ROM */
	ROM_LOAD( "flash.u10", 0x0000000, 0x400000, CRC(dfeb91a0) SHA1(a4a79073c3f6135957ea8a4a66a9c71a3a39893c) )

	ROM_REGION( 0x1000, REGION_USER2, ROMREGION_DISPOSE ) /* PIC */
	/* not present */
ROM_END

/***************************************************************************
    Driver init
***************************************************************************/

static void dg_patch(UINT32 addr, UINT8 data)
{
	/* byte of flash 7 (BYTE4_XOR_LE in MAME, on a little endian region) */
	FLASH_BYTE(7, addr) = data;
}

static void dg_patch_nop3(UINT32 addr)
{
	int i;
	for (i = 0; i < 6; i += 2)
	{
		dg_patch(addr + i, 0);
		dg_patch(addr + i + 1, 3);
	}
}

static void dgpix_init_common(int bmkey, int first_flash)
{
	int k;

	dg_poll_pc = 0;

	dg_flashmem = memory_region(REGION_USER1);
	cpu_setbank(1, dg_flashmem);

	dg_bmkey = bmkey;
	for (k = 0; k < 8; k++)
	{
		dg_flash_present[k] = (k >= first_flash);
		dg_flash_mode[k] = FM_NORMAL;
		dg_flash_status[k] = 0x80;
		dg_flash_master_lock[k] = 0;
	}

	ks_rom = memory_region(REGION_SOUND1);
	ks_rom_len = memory_region_length(REGION_SOUND1);
	ks_rom_lenmask = (ks_rom_len & (ks_rom_len - 1)) ? 0 : ks_rom_len - 1;
	ks0164_set_fetch(0x0080, 0x3fff, ks_fetch_r);
	ks_rom_mask = 0x3fffff;
	ks_rom_base = 0;
	/* the KS0164 is big endian, and its ROM files have little endian 16-bit
	   words (ROM_LOAD16_WORD_SWAP of the type A sound ROM in MAME; the BMkey
	   banks have the same layout, see their vectors) */
	ks_swap = 1;

	if (bmkey)
		install_mem_write32_handler(0, 0xe1000000, 0xe1000003, dg_sound_bank_w);

	state_save_register_int   ("dgpix", 0, "vbuffer", &dg_vbuffer);
	state_save_register_int   ("dgpix", 0, "old_vbuf", &dg_old_vbuf);
	state_save_register_INT32 ("dgpix", 0, "flash_mode", (INT32 *)dg_flash_mode, 8);
	state_save_register_INT32 ("dgpix", 0, "flash_status", (INT32 *)dg_flash_status, 8);
	state_save_register_INT32 ("dgpix", 0, "flash_master_lock", (INT32 *)dg_flash_master_lock, 8);
	state_save_register_INT32 ("dgpix", 0, "wb_count", (INT32 *)dg_wb_count, 8);
	state_save_register_INT32 ("dgpix", 0, "wb_start", (INT32 *)dg_wb_start, 8);
	state_save_register_INT32 ("dgpix", 0, "wb_bytes", (INT32 *)dg_wb_bytes, 8);
	state_save_register_UINT16("dgpix", 0, "wb_data", &dg_wb_data[0][0], 8 * 16);
	for (k = first_flash; k < 8; k++)
	{
		char name[16];
		sprintf(name, "flash%d", k);
		state_save_register_UINT8("dgpix", 0, name, dg_flashmem + k * FLASH_SIZE, FLASH_SIZE);
	}

	state_save_register_UINT32("ks0164", 0, "rom_base", &ks_rom_base, 1);
	state_save_register_UINT32("ks0164", 0, "bank1_base", &ks_bank1_base, 1);
	state_save_register_UINT32("ks0164", 0, "bank2_base", &ks_bank2_base, 1);
	state_save_register_UINT16("ks0164", 0, "bank1_select", &ks_bank1_select, 1);
	state_save_register_UINT16("ks0164", 0, "bank2_select", &ks_bank2_select, 1);
	state_save_register_UINT16("ks0164", 0, "sregs", &ks_sregs[0][0], 0x20 * 0x20);
	state_save_register_UINT8 ("ks0164", 0, "mpu_in", &ks_mpu_in, 1);
	state_save_register_UINT8 ("ks0164", 0, "mpu_out", &ks_mpu_out, 1);
	state_save_register_UINT8 ("ks0164", 0, "mpu_status", &ks_mpu_status, 1);
	state_save_register_UINT8 ("ks0164", 0, "unk60", &ks_unk60, 1);
	state_save_register_UINT8 ("ks0164", 0, "voice_select", &ks_voice_select, 1);
	state_save_register_UINT8 ("ks0164", 0, "irqen_76", &ks_irqen_76, 1);
	state_save_register_UINT8 ("ks0164", 0, "irqen_77", &ks_irqen_77, 1);
	state_save_register_int   ("ks0164", 0, "timer_interrupt", &ks_timer_interrupt);
}

static DRIVER_INIT( dgpix )		{ dgpix_init_common(0, 6); }
static DRIVER_INIT( elfin )		{ dgpix_init_common(0, 6); dg_patch_nop3(0x3a9e94); hyperstone_set_tr_wait(0x11742, 0x10570); }
static DRIVER_INIT( jumpjump )	{ dgpix_init_common(0, 6); dg_patch_nop3(0x3a829a); }
static DRIVER_INIT( xfiles )	{ dgpix_init_common(0, 6); dg_patch_nop3(0x3a9a2a); hyperstone_set_tr_wait(0x8782, 0x145ac); }
static DRIVER_INIT( xfilesk )	{ dgpix_init_common(0, 6); dg_patch_nop3(0x3aa92e); }
static DRIVER_INIT( letsdnce )	{ dgpix_init_common(1, 6); dg_patch_nop3(0x3a9eb2); }
static DRIVER_INIT( btplay2k )	{ dgpix_init_common(1, 6); dg_patch_nop3(0x3a7914); }

static DRIVER_INIT( kdynastg )
{
	dgpix_init_common(0, 4);
	dg_poll_pc = 0xe88e;		/* vblank wait loop at e884 */
	dg_patch_nop3(0x3aaa10);	/* 129f0 - nopped call */
	dg_patch(0x3a45c8, 0);		/* c5a8 - added ret */
	dg_patch(0x3a45c9, 5);
}

/***************************************************************************
    Game drivers
***************************************************************************/

GAMEX( 1999, elfin,     0,      dgpix, dgpix,    elfin,    ROT0, "dgPIX Entertainment Inc.", "Elfin", GAME_IMPERFECT_SOUND )
GAMEX( 1999, jumpjump,  0,      dgpix, dgpix,    jumpjump, ROT0, "dgPIX Entertainment Inc.", "Jump Jump", GAME_IMPERFECT_SOUND )
GAMEX( 1999, xfiles,    0,      dgpix, dgpix,    xfiles,   ROT0, "dgPIX Entertainment Inc.", "The X-Files", GAME_IMPERFECT_SOUND )
GAMEX( 1999, xfilesk,   xfiles, dgpix, dgpix,    xfilesk,  ROT0, "dgPIX Entertainment Inc.", "The X-Files (Censored, Korea)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, kdynastg,  0,      dgpix, dgpix,    kdynastg, ROT0, "EZ Graphics", "King of Dynast Gear (version 1.8)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, letsdnce,  0,      dgpix, letsdnce, letsdnce, ROT0, "dgPIX Entertainment Inc.", "Let's Dance", GAME_NOT_WORKING | GAME_IMPERFECT_SOUND )
GAMEX( 2000, btplay2k,  0,      dgpix, btplay2k, btplay2k, ROT0, "dgPIX Entertainment Inc.", "Beat Player 2000", GAME_NOT_WORKING | GAME_IMPERFECT_SOUND )
GAMEX( 2000, fmaniac2p, 0,      dgpix, dgpix,    dgpix,    ROT0, "Saero Entertainment", "Fishing Maniac 2+", GAME_IMPERFECT_SOUND )
GAMEX( 2002, fmaniac3,  0,      dgpix, dgpix,    dgpix,    ROT0, "Saero Entertainment", "Fishing Maniac 3", GAME_IMPERFECT_SOUND )
