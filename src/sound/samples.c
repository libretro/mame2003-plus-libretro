#include "driver.h"
#include "state.h"

void readsample(struct GameSample *SampleInfo, int channel, struct GameSamples *SamplesData, int load);

static int firstchannel,numchannels;
int leftSampleNum;
int rightSampleNum;

static INT32 ss_samplenum[MIXER_MAX_CHANNELS];
static INT32 ss_playing[MIXER_MAX_CHANNELS], ss_looping[MIXER_MAX_CHANNELS], ss_paused[MIXER_MAX_CHANNELS];
static UINT32 ss_pos[MIXER_MAX_CHANNELS];

static void samples_presave(void)
{
	int ch;
	for (ch = 0; ch < numchannels; ch++)
		mixer_get_sample_state(firstchannel + ch, &ss_playing[ch], &ss_looping[ch], &ss_paused[ch], &ss_pos[ch]);
}

static void samples_postload(void)
{
	int ch;
	if (Machine->sample_rate == 0)
		return;
	for (ch = 0; ch < numchannels; ch++)
	{
		struct GameSample *sample = NULL;
		int n = ss_samplenum[ch];
		if (ss_playing[ch] && Machine->samples && n >= 0 && n < Machine->samples->total)
			sample = Machine->samples->sample[n];
		if (sample && sample->b_decoded == 0)
		{
			readsample(sample, n, Machine->samples, 1);
			sample = Machine->samples->sample[n];
		}
		if (sample)
			mixer_restore_sample(firstchannel + ch, sample->data, sample->length, sample->resolution != 8,
					ss_pos[ch], 1, ss_looping[ch], ss_paused[ch]);
		else
			mixer_restore_sample(firstchannel + ch, NULL, 0, 0, 0, 0, 0, ss_paused[ch]);
	}
}

/* Start one of the samples loaded from disk. Note: channel must be in the range */
/* 0 .. Samplesinterface->channels-1. It is NOT the discrete channel to pass to */
/* mixer_play_sample() */
void sample_start(int channel,int samplenum,int loop)
{
	if (Machine->sample_rate == 0) return;
	if (Machine->samples == 0) return;
	if (Machine->samples->sample[samplenum] == 0) return;
	if (channel >= numchannels)
	{
		log_cb(RETRO_LOG_DEBUG, LOGPRE"error: sample_start() called with channel = %d, but only %d channels allocated\n",channel,numchannels);
		return;
	}
	if (samplenum >= Machine->samples->total)
	{
		log_cb(RETRO_LOG_DEBUG, LOGPRE"error: sample_start() called with samplenum = %d, but only %d samples available\n",samplenum,Machine->samples->total);
		return;
	}

	if (Machine->samples->sample[samplenum] != NULL)
	{
		if (Machine->samples->sample[samplenum]->b_decoded == 0)
		{
			/* Lets decode this sample before playing it. */
			readsample(Machine->samples->sample[samplenum], samplenum, Machine->samples, 1);
		}

		if (Machine->samples->sample[samplenum]->b_decoded == 1)
		{
			if (channel == 0)
				leftSampleNum = samplenum;

			if (channel == 1)
				rightSampleNum = samplenum;
		}

		ss_samplenum[channel] = samplenum;
		if (Machine->samples->sample[samplenum]->resolution == 8 )
		{
			log_cb(RETRO_LOG_DEBUG, LOGPRE"play 8 bit sample %d, channel %d\n",samplenum,channel);
			mixer_play_sample(firstchannel + channel,
			Machine->samples->sample[samplenum]->data,
			Machine->samples->sample[samplenum]->length,
			Machine->samples->sample[samplenum]->smpfreq,
			loop);
		}
		else
		{
			log_cb(RETRO_LOG_DEBUG, LOGPRE"play 16 bit sample %d, channel %d\n",samplenum,channel);
			mixer_play_sample_16(firstchannel + channel,
			(short *) Machine->samples->sample[samplenum]->data,
			Machine->samples->sample[samplenum]->length,
			Machine->samples->sample[samplenum]->smpfreq,
			loop);
		}

	}
}

void sample_set_freq(int channel,int freq)
{
	if (Machine->sample_rate == 0) return;
	if (Machine->samples == 0) return;
	if (channel >= numchannels)
	{
		log_cb(RETRO_LOG_DEBUG, LOGPRE"error: sample_adjust() called with channel = %d, but only %d channels allocated\n",channel,numchannels);
		return;
	}

	mixer_set_sample_frequency(channel + firstchannel,freq);
}

/* Set sample volume by speaker. */
void sample_set_stereo_volume(int channel,int volume_left, int volume_right)
{
	if (Machine->sample_rate == 0) return;
	if (Machine->samples == 0) return;
	if (channel >= numchannels)
	{
		log_cb(RETRO_LOG_DEBUG, LOGPRE"error: sample_adjust() called with channel = %d, but only %d channels allocated\n",channel,numchannels);
		return;
	}

	mixer_set_stereo_volume(channel + firstchannel,volume_left,volume_right);
}

void sample_set_volume(int channel,int volume)
{
	if (Machine->sample_rate == 0) return;
	if (Machine->samples == 0) return;
	if (channel >= numchannels)
	{
		log_cb(RETRO_LOG_DEBUG, LOGPRE"error: sample_adjust() called with channel = %d, but only %d channels allocated\n",channel,numchannels);
		return;
	}

	mixer_set_volume(channel + firstchannel,volume);
}

void sample_stop(int channel)
{
	int c_sample=0;

	if (channel == 0)
		c_sample = leftSampleNum;
	else if (channel == 1)
		c_sample = rightSampleNum;

	if (Machine->sample_rate == 0) return;
	if (channel >= numchannels)
	{
		log_cb(RETRO_LOG_DEBUG, LOGPRE"error: sample_stop() called with channel = %d, but only %d channels allocated\n",channel,numchannels);
		return;
	}

	mixer_stop_sample(channel + firstchannel);

	/*respect samples being disabled */
	if ( !options.use_samples ) return;
	if ( (!options.use_alt_sound) || (!options.content_flags[CONTENT_ALT_SOUND]) ) return;
	if ( ( channel != 0) || (channel !=1) ) return; /* return normally if not matching ost channel specs */

	if (Machine->samples->sample[c_sample] != NULL) {
		if (Machine->samples->sample[c_sample]->b_decoded == 1) {
			/* A non pre loaded sample, lets free from memory. Useful for devices with limited amount of RAM using large sample files. */
			if (Machine->samples->sample[c_sample]->length > GAME_SAMPLE_LARGE)
				readsample(Machine->samples->sample[c_sample], c_sample, Machine->samples, 0);

			if (channel == 0)
				leftSampleNum = 0;

			if (channel == 1)
				rightSampleNum = 0;
		}
	}
}

int sample_playing(int channel)
{
	if (Machine->sample_rate == 0) return 0;
	if (channel >= numchannels)
	{
		log_cb(RETRO_LOG_DEBUG, LOGPRE"error: sample_playing() called with channel = %d, but only %d channels allocated\n",channel,numchannels);
		return 0;
	}

	return mixer_is_sample_playing(channel + firstchannel);
}



int samples_sh_start(const struct MachineSound *msound)
{
	int i;
	int vol[MIXER_MAX_CHANNELS];
	const struct Samplesinterface *intf = msound->sound_interface;

	/* read audio samples if available */
	Machine->samples = readsamples(intf->samplenames,Machine->gamedrv->name);

	numchannels = intf->channels;
	for (i = 0;i < numchannels;i++)
		vol[i] = intf->volume;
	firstchannel = mixer_allocate_channels(numchannels,vol);
	for (i = 0;i < numchannels;i++)
	{
		char buf[40];

		sprintf(buf,"Sample #%d",i);
		mixer_set_name(firstchannel + i,buf);
	}

	state_save_register_int("samples", 0, "left_num", &leftSampleNum);
	state_save_register_int("samples", 0, "right_num", &rightSampleNum);
	for (i = 0;i < numchannels;i++)
	{
		char name[32];
		ss_samplenum[i] = -1;
		sprintf(name, "c%02d_num", i);     state_save_register_INT32("samples", 0, name, &ss_samplenum[i], 1);
		sprintf(name, "c%02d_playing", i); state_save_register_INT32("samples", 0, name, &ss_playing[i], 1);
		sprintf(name, "c%02d_looping", i); state_save_register_INT32("samples", 0, name, &ss_looping[i], 1);
		sprintf(name, "c%02d_paused", i);  state_save_register_INT32("samples", 0, name, &ss_paused[i], 1);
		sprintf(name, "c%02d_pos", i);     state_save_register_UINT32("samples", 0, name, &ss_pos[i], 1);
	}
	state_save_register_func_presave(samples_presave);
	state_save_register_func_postload(samples_postload);
	return 0;
}

int sample_set_pause(int channel,int pause)
{
  if (Machine->sample_rate == 0) return 0;
	if (channel >= numchannels)
	{
		log_cb(RETRO_LOG_DEBUG, LOGPRE"error: sample_pause() called with channel = %d, but only %d channels allocated\n",channel,numchannels);
		return 0;
	}
  mixer_set_pause(channel + firstchannel, pause);
  return 1;
}
