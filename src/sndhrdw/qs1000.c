/***************************************************************************

    QS1000 wavetable synthesizer

    Port of the MAME qs1000 device (Philip Bennett). The QS1000 is a
    32-voice wavetable synthesizer with an 8052 core; commands reach the
    8052 from the host through a latch (on the boards emulated so far),
    and the 8052 drives the wavetable engine through its MOVX space.

    As in MAME: looping, envelopes and filters are not emulated, sounds
    stop at their loop end.

    The engine runs at 24MHz / 32 (750kHz) like in MAME, and is averaged
    down to the output sample rate.

***************************************************************************/

#include <math.h>
#include "driver.h"
#include "state.h"
#include "cpu/i8051/i8051.h"
#include "qs1000.h"

#define QS1000_CHANNELS		32
#define QS1000_ADDRESS_MASK	0x00ffffff
#define QS1000_CLOCK		24000000
#define QS1000_RATE			(QS1000_CLOCK / 32)

#define QS1000_KEYON	1
#define QS1000_PLAYING	2
#define QS1000_ADPCM	4

struct qs1000_adpcm
{
	INT32 signal;
	INT32 step;
};

struct qs1000_channel
{
	UINT32 acc;
	INT32 adpcm_signal;
	UINT32 start;
	UINT32 addr;
	UINT32 adpcm_addr;
	UINT32 loop_start;
	UINT32 loop_end;
	UINT16 freq;
	UINT16 flags;
	UINT8 regs[16];
	struct qs1000_adpcm adpcm;
};

static struct qs1000_channel qs_channels[QS1000_CHANNELS];
static UINT8 qs_wave_regs[18];
static int qs_stream = -1;
static UINT8 *qs_samples;
static UINT32 qs_samples_mask;
static UINT32 qs_samples_len;
static int qs_cpunum;
static UINT8 *qs_cpurom;
static UINT32 qs_cpurom_len;
static UINT8 qs_xram[0x100];
static int qs_bank;
static UINT32 qs_bank_stride;	/* 0 = no banked ROM */
static UINT32 qs_frac;

static int qs_diff_lookup[49 * 16];
static const int qs_index_shift[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static void qs1000_compute_tables(void)
{
	static const int nbl2bit[16][4] =
	{
		{ 1, 0, 0, 0}, { 1, 0, 0, 1}, { 1, 0, 1, 0}, { 1, 0, 1, 1},
		{ 1, 1, 0, 0}, { 1, 1, 0, 1}, { 1, 1, 1, 0}, { 1, 1, 1, 1},
		{-1, 0, 0, 0}, {-1, 0, 0, 1}, {-1, 0, 1, 0}, {-1, 0, 1, 1},
		{-1, 1, 0, 0}, {-1, 1, 0, 1}, {-1, 1, 1, 0}, {-1, 1, 1, 1}
	};
	int step, nib;

	for (step = 0; step <= 48; step++)
	{
		double sv = floor(16.0 * pow(11.0 / 10.0, (double)step));
		int stepval = (int)sv;
		for (nib = 0; nib < 16; nib++)
			qs_diff_lookup[step * 16 + nib] = nbl2bit[nib][0] *
				(stepval   * nbl2bit[nib][1] +
				 stepval/2 * nbl2bit[nib][2] +
				 stepval/4 * nbl2bit[nib][3] +
				 stepval/8);
	}
}

INLINE void adpcm_reset(struct qs1000_adpcm *a)
{
	a->signal = -2;
	a->step = 0;
}

INLINE INT32 adpcm_clock(struct qs1000_adpcm *a, UINT8 nibble)
{
	a->signal += qs_diff_lookup[a->step * 16 + (nibble & 15)];
	if (a->signal > 2047)
		a->signal = 2047;
	else if (a->signal < -2048)
		a->signal = -2048;

	a->step += qs_index_shift[nibble & 7];
	if (a->step > 48)
		a->step = 48;
	else if (a->step < 0)
		a->step = 0;

	return a->signal;
}

INLINE UINT8 qs_read_byte(UINT32 addr)
{
	addr &= QS1000_ADDRESS_MASK;
	if (qs_samples_mask)
		return qs_samples[addr & qs_samples_mask];
	return qs_samples[addr % qs_samples_len];
}

/***************************************************************************
    Wavetable registers
***************************************************************************/

static void qs1000_start_voice(int ch)
{
	struct qs1000_channel *c = &qs_channels[ch];
	UINT32 table_addr = (c->regs[0x01] << 16) | (c->regs[0x02] << 8) | c->regs[0x03];
	UINT16 freq = (qs_read_byte(table_addr + 0) << 8) | qs_read_byte(table_addr + 1);
	UINT16 base = (qs_read_byte(table_addr + 4) << 8) | qs_read_byte(table_addr + 5);
	UINT8 byte0, byte8;
	UINT32 start_addr, loop_start, loop_end;

	/* see Raccoon World and Wyvern Wings null sound */
	if (freq == 0)
		return;

	byte0 = qs_read_byte(base);
	start_addr  = byte0 << 16;
	start_addr |= qs_read_byte(base + 1) << 8;
	start_addr |= qs_read_byte(base + 2) << 0;
	start_addr &= QS1000_ADDRESS_MASK;

	loop_start  = (byte0 & 0xf0) << 16;
	loop_start |= qs_read_byte(base + 3) << 12;
	loop_start |= qs_read_byte(base + 4) << 4;
	loop_start |= qs_read_byte(base + 5) >> 4;
	loop_start &= QS1000_ADDRESS_MASK;

	loop_end  = (byte0 & 0xf0) << 16;
	loop_end |= (qs_read_byte(base + 5) & 0xf) << 16;
	loop_end |= qs_read_byte(base + 6) << 8;
	loop_end |= qs_read_byte(base + 7);
	loop_end &= QS1000_ADDRESS_MASK;

	byte8 = qs_read_byte(base + 8);

	c->acc = 0;
	c->start = start_addr;
	c->addr = start_addr;
	c->loop_start = loop_start;
	c->loop_end = loop_end;
	c->freq = freq;
	c->flags = QS1000_PLAYING | QS1000_KEYON;

	if (byte8 & 0x08)
	{
		adpcm_reset(&c->adpcm);
		c->adpcm_addr = (UINT32)-1;
		c->flags |= QS1000_ADPCM;
	}
}

static void qs1000_wave_w(int offset, UINT8 data)
{
	if (qs_stream != -1)
		stream_update(qs_stream, 0);

	switch (offset)
	{
		case 0x00:
		{
			int ch = qs_wave_regs[0xe] & (QS1000_CHANNELS - 1);
			if (data == 0)
			{
				int i;
				for (i = 0; i < 16; ++i)
					qs_channels[ch].regs[i] = qs_wave_regs[i];

				/* key on */
				qs1000_start_voice(ch);
			}
			if (data == 1)
			{
				/* ? */
			}
			else if (data == 2)
			{
				/* key off */
				qs_channels[ch].flags &= ~QS1000_KEYON;
			}
			break;
		}

		case 0x01: case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07:
		case 0x08: case 0x09: case 0x0a: case 0x0b: case 0x0c: case 0x0d:
			if (qs_wave_regs[0x11] == 3)
				qs_channels[qs_wave_regs[0xe] & (QS1000_CHANNELS - 1)].regs[offset] = data;	/* channel-specific write? */
			else
				qs_wave_regs[offset] = data;	/* global write? */
			break;

		default:
			qs_wave_regs[offset] = data;
			break;
	}
}

/***************************************************************************
    8052 external data space (MOVX)
***************************************************************************/

static READ8_HANDLER( qs1000_movx_r )
{
	if (offset < 0x100)
		return qs_xram[offset];

	if (!qs_bank_stride)
		return 0;

	/* ROM bank, as in MAME: entries of bank_stride bytes starting at 0x100 */
	{
		UINT32 a = 0x100 + qs_bank * qs_bank_stride + (offset - 0x100);
		return (a < qs_cpurom_len) ? qs_cpurom[a] : 0xff;
	}
}

static WRITE8_HANDLER( qs1000_movx_w )
{
	if (offset < 0x100)
		qs_xram[offset] = data;
	else if (offset >= 0x200 && offset <= 0x211)
		qs1000_wave_w(offset - 0x200, data);
}

ADDRESS_MAP_START( qs1000_data_map, ADDRESS_SPACE_DATA, 8 )
	AM_RANGE(0x0000, 0xffff) AM_READWRITE(qs1000_movx_r, qs1000_movx_w)
ADDRESS_MAP_END

void qs1000_set_bank(int bank)
{
	qs_bank = bank;
}

void qs1000_set_irq(int state)
{
	/* signal to the CPU that data is available */
	cpunum_set_input_line(qs_cpunum, I8051_INT1_LINE, state ? ASSERT_LINE : CLEAR_LINE);
}

void qs1000_init(int cpunum, int cpu_region, int sample_region, UINT32 bank_stride)
{
	int i;

	qs_cpunum = cpunum;
	qs_cpurom = memory_region(cpu_region);
	qs_cpurom_len = memory_region_length(cpu_region);
	qs_samples = memory_region(sample_region);
	qs_samples_len = memory_region_length(sample_region);
	qs_samples_mask = ((qs_samples_len & (qs_samples_len - 1)) == 0) ? qs_samples_len - 1 : 0;
	qs_bank = 0;
	qs_bank_stride = bank_stride;
	memset(qs_xram, 0, sizeof(qs_xram));

	state_save_register_UINT8("qs1000", 0, "xram", qs_xram, 0x100);
	state_save_register_int  ("qs1000", 0, "bank", &qs_bank);
	state_save_register_UINT32("qs1000", 0, "frac", &qs_frac, 1);
	state_save_register_UINT8("qs1000", 0, "wave_regs", qs_wave_regs, 18);
	for (i = 0; i < QS1000_CHANNELS; i++)
	{
		struct qs1000_channel *c = &qs_channels[i];
		char name[32];
#define QS_REG(type, field, n) sprintf(name, "ch%02d_" #field, i); state_save_register_##type("qs1000", 0, name, n, 1)
		QS_REG(UINT32, acc, &c->acc);
		QS_REG(INT32,  adpcm_signal, &c->adpcm_signal);
		QS_REG(UINT32, start, &c->start);
		QS_REG(UINT32, addr, &c->addr);
		QS_REG(UINT32, adpcm_addr, &c->adpcm_addr);
		QS_REG(UINT32, loop_start, &c->loop_start);
		QS_REG(UINT32, loop_end, &c->loop_end);
		QS_REG(UINT16, freq, &c->freq);
		QS_REG(UINT16, flags, &c->flags);
		QS_REG(INT32,  adpcm_sig, &c->adpcm.signal);
		QS_REG(INT32,  adpcm_step, &c->adpcm.step);
#undef QS_REG
		sprintf(name, "ch%02d_regs", i);
		state_save_register_UINT8("qs1000", 0, name, c->regs, 16);
	}
}

/***************************************************************************
    Sound generation
***************************************************************************/

/* one sample at the engine rate, in MAME's output units (x 32768), of the
   channels in the list (the ones that were playing when the update began) */
static void qs1000_tick(struct qs1000_channel **list, int count, INT32 *outl, INT32 *outr)
{
	INT32 l = 0, r = 0;
	int i;

	for (i = 0; i < count; i++)
	{
		struct qs1000_channel *c = list[i];
		INT32 lvol, rvol, vol, result;

		if (!(c->flags & QS1000_PLAYING))
			continue;

		lvol = c->regs[6];
		rvol = c->regs[7];
		vol  = c->regs[8];

		if (c->addr >= c->loop_end)
		{
			/* looping disabled until envelopes work (as in MAME) */
			c->flags &= ~QS1000_PLAYING;
			continue;
		}

		if (c->flags & QS1000_ADPCM)
		{
			while (c->start + c->adpcm_addr != c->addr)
			{
				UINT8 data, nibble;

				c->adpcm_addr++;
				if (c->start + c->adpcm_addr >= c->loop_end)
					c->adpcm_addr = c->loop_start - c->start;

				data = qs_read_byte(c->start + (c->adpcm_addr >> 1));
				nibble = (c->adpcm_addr & 1 ? data : data >> 4) & 0xf;
				c->adpcm_signal = adpcm_clock(&c->adpcm, nibble);
			}

			result = (INT8)(c->adpcm_signal >> 4);
			l += result * 4 * lvol * vol;
			r += result * 4 * rvol * vol;
		}
		else
		{
			result = (INT8)(qs_read_byte(c->addr) - 128);
			l += result * lvol * vol;
			r += result * rvol * vol;
		}

		c->acc += c->freq;
		c->addr = (c->addr + (c->acc >> 18)) & QS1000_ADDRESS_MASK;
		c->acc &= ((1 << 18) - 1);
	}

	*outl = l;
	*outr = r;
}

static void qs1000_update(int param, INT16 **buffer, int length)
{
	INT16 *bl = buffer[0], *br = buffer[1];
	UINT32 outrate = Machine->sample_rate;
	struct qs1000_channel *list[QS1000_CHANNELS];
	int count = 0;
	int i;

	/* the engine runs at 750 kHz: only go through the playing channels
	   (channels are started by the sound CPU, never during an update) */
	for (i = 0; i < QS1000_CHANNELS; i++)
		if (qs_channels[i].flags & QS1000_PLAYING)
			list[count++] = &qs_channels[i];

	for (i = 0; i < length; i++)
	{
		INT32 suml = 0, sumr = 0;
		UINT32 n, k;

		/* engine samples in this output sample */
		qs_frac += QS1000_RATE;
		n = qs_frac / outrate;
		qs_frac -= n * outrate;

		if (count == 0 || n == 0)
		{
			bl[i] = br[i] = 0;
			continue;
		}

		for (k = 0; k < n; k++)
		{
			INT32 l, r;
			qs1000_tick(list, count, &l, &r);
			suml += l;
			sumr += r;
		}

		/* MAME: sample * 32768 / (32768 << 12) */
		suml = suml / (INT32)n / 4096;
		sumr = sumr / (INT32)n / 4096;
		bl[i] = (suml > 32767) ? 32767 : (suml < -32768) ? -32768 : suml;
		br[i] = (sumr > 32767) ? 32767 : (sumr < -32768) ? -32768 : sumr;
	}
}

static int qs1000_sh_start(const struct MachineSound *msound)
{
	const char *names[] = { "QS1000 L", "QS1000 R" };
	int vols[] = { MIXER(100, MIXER_PAN_LEFT), MIXER(100, MIXER_PAN_RIGHT) };
	int i;

	qs1000_compute_tables();
	memset(qs_wave_regs, 0, sizeof(qs_wave_regs));
	memset(qs_channels, 0, sizeof(qs_channels));
	for (i = 0; i < QS1000_CHANNELS; i++)
		qs_channels[i].flags = 0;
	qs_frac = 0;

	qs_stream = stream_init_multi(2, names, vols, Machine->sample_rate, 0, qs1000_update);
	return 0;
}

static void qs1000_sh_stop(void)
{
	qs_stream = -1;
}

struct CustomSound_interface qs1000_custom_interface =
{
	qs1000_sh_start,
	qs1000_sh_stop,
	0
};
