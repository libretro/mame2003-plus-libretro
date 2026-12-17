#include "driver.h"
#include "state.h"


/* macro to convert 4-bit unsigned samples to 8-bit signed samples */
#define SAMPLE_CONV4(a) (0x11*((a&0x0f))-0x80)

#define SND_CLOCK 3072000	/* 3.072 MHz */


static signed char *samplebuf;	/* buffer to decode samples at run time */
static int channel;
static int sample_num,sample_freq,sample_volume;
static int decoded_start, decoded_volume;
static void cclimber_sound_postload(void);



static int cclimber_sh_start(const struct MachineSound *msound)
{
	channel = mixer_allocate_channel(50);
	mixer_set_name(channel,"Samples");

	samplebuf = 0;
	if (memory_region(REGION_SOUND1))
	{
		samplebuf = auto_malloc(2*memory_region_length(REGION_SOUND1));
		if (!samplebuf)
			return 1;
	}

	decoded_start = -1;
	decoded_volume = 0;
	state_save_register_int("cclimber_snd", 0, "sample_num", &sample_num);
	state_save_register_int("cclimber_snd", 0, "sample_freq", &sample_freq);
	state_save_register_int("cclimber_snd", 0, "sample_volume", &sample_volume);
	state_save_register_int("cclimber_snd", 0, "decoded_start", &decoded_start);
	state_save_register_int("cclimber_snd", 0, "decoded_volume", &decoded_volume);
	state_save_register_func_postload(cclimber_sound_postload);

	return 0;
}


static int cclimber_decode_sample(int start,int volume)
{
	int len;
	const UINT8 *rom = memory_region(REGION_SOUND1);

	decoded_start = start;
	decoded_volume = volume;

	/* decode the rom samples */
	len = 0;
	while (start + len < memory_region_length(REGION_SOUND1) && rom[start+len] != 0x70)
	{
		int sample;

		sample = (rom[start + len] & 0xf0) >> 4;
		samplebuf[2*len] = SAMPLE_CONV4(sample) * volume / 31;

		sample = rom[start + len] & 0x0f;
		samplebuf[2*len + 1] = SAMPLE_CONV4(sample) * volume / 31;

		len++;
	}
	return len;
}

static void cclimber_sound_postload(void)
{
	if (samplebuf && decoded_start >= 0)
		cclimber_decode_sample(decoded_start, decoded_volume);
}

static void cclimber_play_sample(int start,int freq,int volume)
{
	int len;

	if (!memory_region(REGION_SOUND1)) return;

	len = cclimber_decode_sample(start, volume);
	mixer_play_sample(channel,samplebuf,2 * len,freq,0);
}

static WRITE8_HANDLER( cclimber_sample_select_w )
{
	sample_num = data;
}

WRITE8_HANDLER( cclimber_sample_rate_w )
{
	/* calculate the sampling frequency */
	sample_freq = SND_CLOCK / 4 / (256 - data);
}

WRITE8_HANDLER( cclimber_sample_volume_w )
{
	sample_volume = data & 0x1f;	/* range 0-31 */
}

WRITE8_HANDLER( cclimber_sample_trigger_w )
{
	if (data == 0 || Machine->sample_rate == 0)
		return;

	cclimber_play_sample(32 * sample_num,sample_freq,sample_volume);
}


struct AY8910interface cclimber_ay8910_interface =
{
	1,      /* 1 chip */
	1536000,	/* 1.536 MHz */
	{ 50 },
	{ 0 },
	{ 0 },
	{ cclimber_sample_select_w },
	{ 0 }
};

struct AY8910interface swimmer_ay8910_interface =
{
	2,      /* 2 chips */
	4000000/2,	/* 2 MHz */
	{ 25, 25 },
	{ 0 },
	{ 0 },
	{ 0 },
	{ 0 }
};

struct CustomSound_interface cclimber_custom_interface =
{
	cclimber_sh_start,
	0,
	0
};
