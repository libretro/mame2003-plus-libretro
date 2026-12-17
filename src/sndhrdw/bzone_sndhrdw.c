/*

Battlezone sound info, courtesy of Al Kossow:

D7	motor enable			this enables the engine sound
D6	start LED
D5	sound enable			this enables ALL sound outputs
							including the POKEY output
D4	engine rev en			this controls the engine speed
							the engine sound is an integrated square
							wave (saw tooth) that is frequency modulated
							by engine rev.
D3	shell loud, soft/		explosion volume
D2	shell enable
D1	explosion loud, soft/	explosion volume
D0	explosion enable		gates a noise generator

*/

#include <math.h>
#include "driver.h"
#include "state.h"
#include "bzone.h"

static void bzone_snd_statics_register(void);


/* Statics */
static INT16 *discharge = NULL;
#define EXP(charge,n) (charge ? 0x7fff - discharge[0x7fff-n] : discharge[n])

static int channel;
static int latch;
static int poly_counter;
static int poly_shift;

static int explosion_clock;
static int explosion_out;
static int explosion_amp;
static int explosion_amp_counter;

static int shell_clock;
static int shell_out;
static int shell_amp;
static int shell_amp_counter;

static int motor_counter;
static int motor_counter_a;
static int motor_counter_b;
static int motor_rate;
static int motor_rate_new;
static int motor_rate_counter;
static int motor_amp;
static int motor_amp_new;
static int motor_amp_step;
static int motor_amp_counter;

WRITE8_HANDLER( bzone_sounds_w )
{
	if( data == latch )
		return;

	stream_update(channel, 0);
    latch = data;

    mixer_sound_enable_global_w(latch & 0x20);
}

static int bzone_sound_update_last_val = 0;
static double bzone_sound_update_r0 = 1.0/1e12;
static double bzone_sound_update_r1 = 1.0/1e12;

static void bzone_sound_update(int param, INT16 *buffer, int length)
{
	while( length-- )
	{
		int sum = 0;

		/* polynome shifter H5 and H4 (LS164) clocked with 6kHz */
		poly_counter -= 6000;
		while( poly_counter <= 0 )
		{
			int clock;

			poly_counter += Machine->sample_rate;
			if( ((poly_shift & 0x0008) == 0) == ((poly_shift & 0x4000) == 0) )
				poly_shift = (poly_shift << 1) | 1;
			else
				poly_shift <<= 1;

			/* NAND gate J4 */
			clock = ((poly_shift & 0x7000) == 0x7000) ? 0 : 1;

			/* raising edge on pin 3 of J5 (LS74)? */
			if( clock && !explosion_clock )
				explosion_out ^= 1;

			/* save explo clock level */
			explosion_clock = clock;

			/* input 11 of J5 (LS74) */
			clock = (poly_shift >> 15) & 1;

			/* raising edge on pin 11 of J5 (LS74)? */
			if( clock && !shell_clock )
				shell_out ^= 1;

			/* save shell clock level */
			shell_clock = clock;
		}

		/* explosion enable: charge C14 */
		if( latch & 0x01 )
			explosion_amp = 32767;

		/* explosion output? */
		if( explosion_out )
		{
			if( explosion_amp > 0 )
			{
				/*
				 * discharge C14 through R17 + R16
				 * time constant is 10e-6 * 23000 = 0.23 seconds
				 * (samples were decaying much slower: 1/4th rate? )
				 */
				explosion_amp_counter -= (int)(32767 / (0.23*4));
				if( explosion_amp_counter < 0 )
				{
					int n = (-explosion_amp_counter / Machine->sample_rate) + 1;
					explosion_amp_counter += n * Machine->sample_rate;
					if( (explosion_amp -= n) < 0 )
						explosion_amp = 0;
				}
			}
			/*
			 * I don't know the amplification of the op-amp
			 * and feedback, so the loud/soft values are arbitrary
			 */
			if( latch & 0x02 )	/* explosion loud ? */
				sum += EXP(0,explosion_amp)/3;
			else
				sum += EXP(0,explosion_amp)/4;
		}

		/* shell enable: charge C9 */
		if( latch & 0x04 )
			shell_amp = 32767;

		/* shell output? */
		if( shell_out )
		{
			if( shell_amp > 0 )
			{
				/*
				 * discharge C9 through R14 + R15
				 * time constant is 4.7e-6 * 23000 = 0.1081 seconds
				 * (samples were decaying much slower: 1/4th rate? )
				 */
				shell_amp_counter -= (int)(32767 / (0.1081*4));
				if( shell_amp_counter < 0 )
				{
					int n = (-shell_amp_counter / Machine->sample_rate) + 1;
					shell_amp_counter += n * Machine->sample_rate;
					if( (shell_amp -= n) < 0 )
						shell_amp = 0;
				}
			}
			/*
			 * I don't know the amplification of the op-amp
			 * and feedback, so the loud/soft values are arbitrary
			 */
			if( latch & 0x08 )	/* shell loud ? */
				sum += EXP(0,shell_amp)/3;
			else
				sum += EXP(0,shell_amp)/4;
		}

		if( latch & 0x80 )
		{

			/* NE5555 timer
			 * C = 0.018u, Ra = 100k, Rb = 125k
			 * charge time = 0.693 * (Ra + Rb) * C = 3870us
			 * discharge time = 0.693 * Rb * C = 1559.25us
			 * freq approx. 184 Hz
			 * I have no idea what frequencies are coming from the NE555
			 * with "MOTOR REV EN" being high or low. I took 240Hz as
			 * higher rate and sweep up or down to the new rate in 0.25s
			 */
			motor_rate_new = (latch & 0x10) ? 240 : 184;
			if( motor_rate != motor_rate_new )
			{
				/* sweep rate to new rate */
				motor_rate_counter -= (int)((240 - 184) / 0.25);
				while( motor_rate_counter <= 0 )
				{
					motor_rate_counter += Machine->sample_rate;
					motor_rate += (motor_rate < motor_rate_new) ? +1 : -1;
				}
			}
			motor_counter -= motor_rate;
			while( motor_counter <= 0 )
			{
				motor_counter += Machine->sample_rate;

				bzone_sound_update_r0 = 1.0/1e12;
				bzone_sound_update_r1 = 1.0/1e12;

				if( ++motor_counter_a == 16 )
					motor_counter_a = 6;
				if( ++motor_counter_b == 16 )
					motor_counter_b = 4;

				if( motor_counter_a & 8 )	/* bit 3 */
					bzone_sound_update_r1 += 1.0/33000;
				else
					bzone_sound_update_r0 += 1.0/33000;
				if( motor_counter_a == 15 ) /* ripple carry */
					bzone_sound_update_r1 += 1.0/33000;
				else
					bzone_sound_update_r0 += 1.0/33000;

				if( motor_counter_b & 8 )	/* bit 3 */
					bzone_sound_update_r1 += 1.0/33000;
				else
					bzone_sound_update_r0 += 1.0/33000;
				if( motor_counter_b == 15 ) /* ripple carry */
					bzone_sound_update_r1 += 1.0/33000;
				else
					bzone_sound_update_r0 += 1.0/33000;

				/* new voltage at C29 */
				bzone_sound_update_r0 = 1.0/bzone_sound_update_r0;
				bzone_sound_update_r1 = 1.0/bzone_sound_update_r1;
				motor_amp_new = (int)(32767 * bzone_sound_update_r0 / (bzone_sound_update_r0 + bzone_sound_update_r1));

				/* charge/discharge C29 (0.47uF) */
				if( motor_amp_new > motor_amp )
					motor_amp_step = (int)((motor_amp_new - motor_amp) / (bzone_sound_update_r1*0.47e-6));
				else
					motor_amp_step = (int)((motor_amp - motor_amp_new) / (bzone_sound_update_r0*0.47e-6));
			}
			if( motor_amp != motor_amp_new )
			{
				motor_amp_counter -= motor_amp_step;
				if( motor_amp_counter < 0 )
				{
					int n = (-motor_amp_counter / Machine->sample_rate) + 1;
					motor_amp_counter += n * Machine->sample_rate;
					if( motor_amp > motor_amp_new )
					{
						motor_amp -= n;
						if( motor_amp < motor_amp_new )
							motor_amp = motor_amp_new;
					}
					else
					{
						motor_amp += n;
						if( motor_amp > motor_amp_new )
							motor_amp = motor_amp_new;
					}
				}
			}
			sum += EXP((motor_amp<motor_amp_new),motor_amp)/3;
		}

		*buffer++ = (sum + bzone_sound_update_last_val) / 2;

		/* crude 75% low pass filter */
		bzone_sound_update_last_val = (sum + bzone_sound_update_last_val * 3) / 4;
	}
}

int bzone_sh_start(const struct MachineSound *msound)
{
    int i;

	discharge = (INT16 *)auto_malloc(32768 * sizeof(INT16));
	if( !discharge )
        return 1;

    for( i = 0; i < 0x8000; i++ )
		discharge[0x7fff-i] = (INT16) (0x7fff/exp(1.0*i/4096));

	channel = stream_init("Custom", 50, Machine->sample_rate, 0, bzone_sound_update);
    if( channel == -1 )
        return 1;

	state_save_register_int("bzone_snd", 0, "latch", &latch);
	state_save_register_int("bzone_snd", 0, "poly_counter", &poly_counter);
	state_save_register_int("bzone_snd", 0, "poly_shift", &poly_shift);
	state_save_register_int("bzone_snd", 0, "explosion_clock", &explosion_clock);
	state_save_register_int("bzone_snd", 0, "explosion_out", &explosion_out);
	state_save_register_int("bzone_snd", 0, "explosion_amp", &explosion_amp);
	state_save_register_int("bzone_snd", 0, "explosion_amp_counter", &explosion_amp_counter);
	state_save_register_int("bzone_snd", 0, "shell_clock", &shell_clock);
	state_save_register_int("bzone_snd", 0, "shell_out", &shell_out);
	state_save_register_int("bzone_snd", 0, "shell_amp", &shell_amp);
	state_save_register_int("bzone_snd", 0, "shell_amp_counter", &shell_amp_counter);
	state_save_register_int("bzone_snd", 0, "motor_counter", &motor_counter);
	state_save_register_int("bzone_snd", 0, "motor_counter_a", &motor_counter_a);
	state_save_register_int("bzone_snd", 0, "motor_counter_b", &motor_counter_b);
	state_save_register_int("bzone_snd", 0, "motor_rate", &motor_rate);
	state_save_register_int("bzone_snd", 0, "motor_rate_new", &motor_rate_new);
	state_save_register_int("bzone_snd", 0, "motor_rate_counter", &motor_rate_counter);
	state_save_register_int("bzone_snd", 0, "motor_amp", &motor_amp);
	state_save_register_int("bzone_snd", 0, "motor_amp_new", &motor_amp_new);
	state_save_register_int("bzone_snd", 0, "motor_amp_step", &motor_amp_step);
	state_save_register_int("bzone_snd", 0, "motor_amp_counter", &motor_amp_counter);
	bzone_snd_statics_register();
	return 0;
}

void bzone_sh_stop(void)
{
}

void bzone_sh_update(void)
{
	stream_update(channel, 0);
}


static void bzone_snd_statics_register(void)
{
	state_save_register_int("bzone_sndhrdw", 0, "bzone_sound_update_last_val", &bzone_sound_update_last_val);
	state_save_register_double("bzone_sndhrdw", 0, "bzone_sound_update_r0", &bzone_sound_update_r0, 1);
	state_save_register_double("bzone_sndhrdw", 0, "bzone_sound_update_r1", &bzone_sound_update_r1, 1);
}
