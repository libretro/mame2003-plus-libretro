#include "driver.h"
#include "state.h"
#include "vidhrdw/generic.h"
#include "vidhrdw/konamiic.h"
#include "cpu/konami/konami.h"
#include "machine/eeprom.h"

/* from vidhrdw */
extern void simpsons_video_banking( int select );
extern unsigned char *simpsons_xtraram;

/* from drivers */
extern int simpsons_z80_bank;

int simpsons_firq_enabled;

/* Bank selections, kept for save states (see simpsons_state_register) */
static int simpsons_rombank;
static int simpsons_videobank;

/***************************************************************************

  EEPROM

***************************************************************************/

static int init_eeprom_count;


static struct EEPROM_interface eeprom_interface =
{
	7,				/* address bits */
	8,				/* data bits */
	"011000",		/*  read command */
	"011100",		/* write command */
	0,				/* erase command */
	"0100000000000",/* lock command */
	"0100110000000" /* unlock command */
};

NVRAM_HANDLER( simpsons )
{
	if (read_or_write)
		EEPROM_save(file);
	else
	{
		EEPROM_init(&eeprom_interface);

		if (file)
		{
			init_eeprom_count = 0;
			EEPROM_load(file);
		}
		else
			init_eeprom_count = 10;
	}
}

READ8_HANDLER( simpsons_eeprom_r )
{
	int res;

	res = (EEPROM_read_bit() << 4);

	res |= 0x20;/*konami_eeprom_ack() << 5;  // add the ack /*/

	res |= readinputport( 5 ) & 1; /* test switch */

	if (init_eeprom_count)
	{
		init_eeprom_count--;
		res &= 0xfe;
	}
	return res;
}

WRITE8_HANDLER( simpsons_eeprom_w )
{
	if ( data == 0xff )
		return;

	EEPROM_write_bit(data & 0x80);
	EEPROM_set_cs_line((data & 0x08) ? CLEAR_LINE : ASSERT_LINE);
	EEPROM_set_clock_line((data & 0x10) ? ASSERT_LINE : CLEAR_LINE);

	simpsons_videobank = data & 3;
	simpsons_video_banking( simpsons_videobank );

	simpsons_firq_enabled = data & 0x04;
}

/***************************************************************************

  Coin Counters, Sound Interface

***************************************************************************/

WRITE8_HANDLER( simpsons_coin_counter_w )
{
	/* bit 0,1 coin counters */
	coin_counter_w(0,data & 0x01);
	coin_counter_w(1,data & 0x02);
	/* bit 2 selects mono or stereo sound */
	/* bit 3 = enable char ROM reading through the video RAM */
	K052109_set_RMRD_line((data & 0x08) ? ASSERT_LINE : CLEAR_LINE);
	/* bit 4 = INIT (unknown) */
	/* bit 5 = enable sprite ROM reading */
	K053246_set_OBJCHA_line((~data & 0x20) ? ASSERT_LINE : CLEAR_LINE);
}

READ8_HANDLER( simpsons_sound_interrupt_r )
{
	cpunum_set_input_line_and_vector( 1, 0, HOLD_LINE, 0xff );
	return 0x00;
}

READ8_HANDLER( simpsons_sound_r )
{
	/* If the sound CPU is running, read the status, otherwise
	   just make it pass the test */
	if (Machine->sample_rate != 0) 	return K053260_0_r(2 + offset);
	else
	{
		static int res = 0x80;

		res = (res & 0xfc) | ((res + 1) & 0x03);
		return offset ? res : 0x00;
	}
}

/***************************************************************************

  Speed up memory handlers

***************************************************************************/

READ8_HANDLER( simpsons_speedup1_r )
{
	unsigned char *RAM = memory_region(REGION_CPU1);

	int data1 = RAM[0x486a];

	if ( data1 == 0 )
	{
		int data2 = ( RAM[0x4942] << 8 ) | RAM[0x4943];

		if ( data2 < memory_region_length(REGION_CPU1) )
		{
			data2 = ( RAM[data2] << 8 ) | RAM[data2 + 1];

			if ( data2 == 0xffff )
				cpu_spinuntil_int();

			return RAM[0x4942];
		}

		return RAM[0x4942];
	}

	if ( data1 == 1 )
		RAM[0x486a]--;

	return RAM[0x4942];
}

READ8_HANDLER( simpsons_speedup2_r )
{
	int data = memory_region(REGION_CPU1)[0x4856];

	if ( data == 1 )
		cpu_spinuntil_int();

	return data;
}

/***************************************************************************

  Banking, initialization

***************************************************************************/

static void simpsons_rombank_set(void)
{
	int lines = simpsons_rombank;

	if ( lines & 0xc0 )
	{
		log_cb(RETRO_LOG_DEBUG, LOGPRE "PC = %04x : Unknown bank selected (%02x)\n", activecpu_get_pc(), lines );
		memory_set_bank( 1, 0x40 );
	}
	else
		memory_set_bank( 1, lines );
}

static void simpsons_banking( int lines )
{
	simpsons_rombank = lines;
	simpsons_rombank_set();
}

/* After loading a save state, map the saved banks again: the CPU ROM bank
   (0x6000-0x7fff) and the video banks (0x0000-0x0fff and 0x2000-0x3fff). */
static void simpsons_postload(void)
{
	simpsons_rombank_set();
	simpsons_video_banking( simpsons_videobank );
}

/* Called once from the driver init: saves the bank selections, the FIRQ
   enable and the banked RAM (palette, extra RAM and sprite RAM live in
   the CPU region at 0x88000-0x8afff, outside the saved address space). */
void simpsons_state_register(void)
{
	unsigned char *RAM = memory_region(REGION_CPU1);

	state_save_register_int("simpsons", 0, "rombank", &simpsons_rombank);
	state_save_register_int("simpsons", 0, "videobank", &simpsons_videobank);
	state_save_register_int("simpsons", 0, "firq_enabled", &simpsons_firq_enabled);
	/* reads left that fake the test switch on a board without NVRAM: a board
	   that boots without it must not enter the service mode after loading */
	state_save_register_int("simpsons", 0, "init_eeprom_count", &init_eeprom_count);
	state_save_register_UINT8("simpsons", 0, "banked_ram", &RAM[0x88000], 0x3000);
	state_save_register_func_postload(simpsons_postload);
}

MACHINE_INIT( simpsons )
{
	unsigned char *RAM = memory_region(REGION_CPU1);

	konami_cpu_setlines_callback = simpsons_banking;

	paletteram = &RAM[0x88000];
	simpsons_xtraram = &RAM[0x89000];
	spriteram16 = (data16_t *)&RAM[0x8a000];

	simpsons_firq_enabled = 0;

	/* init the default banks */
	simpsons_rombank = 0;
	memory_configure_bank( 1, 0, 0x40, &RAM[0x10000], 0x2000 );
	memory_configure_bank( 1, 0x40, 1, RAM, 0 );
	memory_set_bank( 1, 0 );

	RAM = memory_region(REGION_CPU2);

	simpsons_z80_bank = 2;
	memory_configure_bank( 2, 0, 8, &RAM[0x8000], 0x4000 );
	memory_set_bank( 2, 2 );

	simpsons_videobank = 0;
	simpsons_video_banking( 0 );
}
