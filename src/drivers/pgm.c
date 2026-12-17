/* PGM System (c)1997 IGS

Based on Information from ElSemi

A flexible cartridge based platform some would say was designed to compete with
SNK's NeoGeo and Capcom's CPS Hardware systems, despite its age it only uses a
68000 for the main processor and a Z80 to drive the sound, just like the two
previously mentioned systems in that respect..

Resolution is 448x224, 15 bit colour

Sound system is ICS WaveFront 2115 Wavetable midi synthesizer, used in some
actual sound cards (Turtle Beach)

Later games are encrypted.  Latest games (kov2, ddp2) include an arm7
coprocessor with an internal rom and an encrypted external rom.

Roms Contain the Following Data

Pxxxx - 68k Program
Txxxx - TX & BG Graphics (2 formats within the same rom)
Mxxxx - Music samples (8 bit mono 11025Hz)
Axxxx - Colour Data (for sprites)
Bxxxx - Masks & A Rom Colour Indexes (for sprites)

There is no rom for the Z80, the program is uploaded by the 68k

Known Games on this Platform
----------------------------

Oriental Legend
Oriental Legend Super
Sengoku Senki / Knights of Valour Series
-
Sangoku Senki (c)1999 IGS
Sangoku Senki Super Heroes (c)1999 IGS
Sangoku Senki 2 Knights of Valour (c)2000 IGS
Sangoku Senki Busyou Souha (c)2001 IGS
-
DoDonPachi II (Bee Storm)
Photo Y2K
Photo Y2K II
Martial Masters
The Killing Blade
Dragon World 2
Dragon World 3
Dragon World 2001
Demon Front (c) 2002
The Gladiator (c) 2002
Puzzli II

There is also a single board version of the PGM system used by

Demon Front
Later Cave shooters (with different bios?)


To Do / Notes:

some sprite problems
optimize?
layer enables?
sprites use dma?
verify some things
protection in many games

General Notes:

the current 'kov' sets were from 'sango' boards but the protection determines the region so
it makes more sense to name them kov since the roms are probably the same on the various
boards.  The current sets were taken from taiwan boards incase somebody finds
it not to be the case however due to the previous note.

dragon world 2 still has strange protection issues, we have to patch the code for now, what
should really happen, it jumps to invalid code, should the protection device cause the 68k
to see valid code there or something?

kov superheroes uses a different protection chip / different protection commands and doesn't
work, some of the gfx also need redumping to check they're the same as kov, its using invalid
codes for the ones we have (could just be protection tho)


Protection Devices / Co-processors

IGS used a variety of additional ASIC chips on the game boards, these act as protection and
also give additional power to the board to make up for the limited power of the 68000
processor.  Some protection devices use external data roms, others have internal code only.
Most of these are not emulated correctly.

ASIC 3:
	used by:
	different per region, supplies region code
	used by:
	Oriental Legend
	function:

ASIC 12 + ASIC 25
	these seem to be used together
	ASIC 25 appears to perform some kind of bitswap operations
	used by:
	Dragon World 2

ASIC 22 + ASIC 25
	these seem to be used together, ASIC22 (could be 25..) has an external software decrypted? data rom
	ASIC 22 might be an updated version of ASIC12 ?
	used by:
	Dragon World 3
	The Killing Blade
	Oriental Legend Super (maybe, not confirmed)

ASIC 28:
	performs a variety of calculations, quite complex, different per region, supplies region code
	used by:
	Knights of Valour 1 / Plus / Superheroes (plus & superheroes seems to use extra functions, emulation issues reported in places in plus)
	Photo Y2k / Real and Fake (maybe..)

ASIC 27:
	arm9? cpu with 64kb internal rom (different per game) + external data rom
	probably used to give extra power to the system, lots of calculations are offloaded to it
	used by:
	DoDonPachi II
	Knights of Valor 2 / 2 Plus
	Martial Masters
	Demon Front
	Puzzli II

there are probably more...

PCB Layout
----------

IGS PCB NO-0133-2 (Main Board)
|-------------------------------------------------------------------------------------|
|   |----------------------------|   |----------|   |----------------------------|    |
|   |----------------------------|   |----------|   |----------------------------|    |
|                                      PGM_T01S.U29  UM61256    SRM2B61256  SRM2B61256|
| |---------|  33.8688MHz   |----------|                        SRM2B61256  SRM2B61256|
| |WAVEFRONT|               |L8A0290   |   UM6164  UM6164                             |
| |ICS2115V |               |IGS023    |                 PGM_P01S.U20              SW2|
| |(PLCC84) |               |(QFP256)  |                                              |
| |         |               |          |                                              |
| |---------|        50MHz  |----------|                                              |
|    UPD6379  PGM_M01S.U18                             |----------|                   |
|VOL                                                   |MC68HC000 |          74HC132  |
|                                                      |FN20      |   20MHz  74HC132  |
|  UPC844C    |------|                                 |(PLCC68)  |                   |
|             |Z80   |                                 |          |          V3021    |
|             |PLCC44|                  PAL            |----------|                   |
|             |------|    |--------|                                      32.768kHz   |-|
|                         |IGS026  |                                                    |
|                         |(QFP144)|           |--------|                              I|
|                         |        |           |IGS026  |                              D|
|                         |--------|           |(QFP144)|                              C|
|TDA1519A    UM61256 UM61256                   |        |                              3|
|                              TD62064         |--------|                              4|
|                                                                          3.6V_BATT    |
|                                                                                     |-|
|              |----|                                           |-----|     SW3       |
|              |    |               J  A  M  M  A               |     | SW1           |
|--------------|    |-------------------------------------------|     |---------------|


IGS PCB NO-0136 (Riser)
|-------------------------------------------------------------------------------------|
|      |---------------------------------|  |---------------------------------|       |
|      |---------------------------------|  |---------------------------------|       |
|                                                                                     |
|      |---------------------------------|  |---------------------------------|       |
|      |---------------------------------|  |---------------------------------|       |
|                                                                                     |
|   |----------------------------|   |----------|   |----------------------------|    |
|---|                            |---|          |---|                            |----|
    |----------------------------|   |----------|   |----------------------------|

Notes:
      All IC's are shown.

      CPU's
      -----
         68HC000FN20 - Motorola 68000 processor, clocked at 20.000MHz (PLCC68)
         Z80         - Zilog Z0840008VSC Z80 processor, clocked at 8.468MHz (PLCC44)

      SOUND
      -----
         ICS2115     - ICS WaveFront ICS2115V Wavetable Midi Synthesizer, clocked at 33.8688MHz (PLCC84)

      RAM
      ---
         SRM2B256 - Epson SRM2B256SLMX55 8K x8 SRAM (x4, SOP28)
         UM6164   - Unicorn Microelectronics UM6164DS-12 8K x8 SRAM (x2, SOJ28)
         UM61256  - Unicorn Microelectronics UM61256FS-15 32K x8 SRAM (x3, SOJ28)

      ROMs
      ----
         PGM_M01S.U18 - 16MBit MASKROM (TSOP48)
         PGM_P01S.U20 - 1MBit  MASKROM (DIP40, socketed, equivalent to 27C1024 EPROM)
         PGM_T01S.U29 - 16MBit MASKROM (SOP44)

      CUSTOM IC's
      -----------
         IGS023 (QFP256)
         IGS026 (x2, QFP144)

      OTHER
      -----
         3.6V_BATT - 3.6V NICad battery, connected to the V3021 RTC
         IDC34     - IDC34 way flat cable plug, doesn't appear to be used for any games. Might be for
                     re-programming some of the custom IC's or on-board surface mounted ROMs?
         PAL       - Atmel ATF16V8B PAL (DIP20)
         SW1       - Push button switch to enter Test Mode
         SW2       - 8 position DIP Switch (for configuration of PCB/game options)
         SW3       - SPDT switch (purpose unknown)
         TD62064   - Toshiba NPN 50V 1.5A Quad Darlinton Switch; for driving coin meters (DIP16)
         TDA1519A  - Philips 2x 6W Stereo Power AMP (SIL9)
         uPD6379   - NEC 2-channel 16-bit D/A converter 10mW typ. (SOIC8)
         uPC844C   - NEC Quad High Speed Wide Band Operational Amplifier (DIP14)
         V3021     - EM Microelectronic-Marin SA Ultra Low Power 32kHz CMOS Real Time Clock (DIP8)
         VOL       - Volume potentiometer

*/

#include "driver.h"
#include "state.h"
#include <time.h>
#include "cpu/z80/z80.h"
#include "cpu/arm7/arm7.h"
#include "sound/ics2115.h"


static MACHINE_INIT( killbld );
static MACHINE_INIT( olds );
data16_t *pgm_mainram, *pgm_bg_videoram, *pgm_tx_videoram, *pgm_videoregs, *pgm_rowscrollram;
static data8_t *z80_mainram;
WRITE16_HANDLER( pgm_tx_videoram_w );
WRITE16_HANDLER( pgm_bg_videoram_w );
VIDEO_START( pgm );
VIDEO_EOF( pgm );
WRITE16_HANDLER( pgm_videoregs_w );
void pgm_video_vblank( void );
void pgm_video_reset( void );
VIDEO_UPDATE( pgm );
void pgm_kov_decrypt(void);
void pgm_kovsh_decrypt(void);
void pgm_dw2_decrypt(void);
void pgm_djlzz_decrypt(void);
void pgm_killbld_decrypt(void);
void pgm_pstar_decrypt(void);
void pgm_ket_decrypt(void);
void pgm_espgal_decrypt(void);
void pgm_py2k2_decrypt(void);
void pgm_puzzli2_decrypt(void);
void pgm_ddp2_decrypt(void);
void pgm_kov2_decrypt(void);
void pgm_kov2p_decrypt(void);
void pgm_mm_decrypt(void);
void pgm_dwpc_decrypt(void);
void pgm_dfront_decrypt(void);
void pgm_theglad_decrypt(void);
void pgm_killbldp_decrypt(void);
void pgm_svg_decrypt(void);
void pgm_svgpcb_decrypt(void);
void pgm_happy6_decrypt(void);
void pgm_photoy2k_decrypt(void);

READ16_HANDLER( pgm_calendar_r );
READ16_HANDLER( pgm_asic3_r );
WRITE16_HANDLER( pgm_asic3_w );
WRITE16_HANDLER( pgm_asic3_reg_w );

READ16_HANDLER (sango_protram_r);
READ16_HANDLER (ASIC28_r16);
WRITE16_HANDLER (ASIC28_w16);

READ16_HANDLER (dw2_d80000_r );


READ16_HANDLER ( pgm_mirror_r )
{
	return pgm_mainram[offset & 0xffff];
}

WRITE16_HANDLER ( pgm_mirror_w )
{
	COMBINE_DATA(pgm_mainram+(offset & 0xffff));
}

static READ16_HANDLER ( z80_ram_r )
{
	return (z80_mainram[offset*2] << 8)|z80_mainram[offset*2+1];
}

static WRITE16_HANDLER ( z80_ram_w )
{
	int pc = activecpu_get_pc();
	if(ACCESSING_MSB)
		z80_mainram[offset*2] = data >> 8;
	if(ACCESSING_LSB)
		z80_mainram[offset*2+1] = data;

	if(pc != 0xf12 && pc != 0xde2 && pc != 0x100c50 && pc != 0x100b20)
		log_cb(RETRO_LOG_DEBUG, LOGPRE "Z80: write %04x, %04x @ %04x (%06x)\n", offset*2, data, mem_mask, activecpu_get_pc());
}

static WRITE16_HANDLER ( z80_reset_w )
{
	log_cb(RETRO_LOG_DEBUG, LOGPRE "Z80: reset %04x @ %04x (%06x)\n", data, mem_mask, activecpu_get_pc());

	if(data == 0x5050) {
		ics2115_reset();
			cpunum_set_input_line(1, INPUT_LINE_HALT, CLEAR_LINE);
			cpunum_set_input_line(1, INPUT_LINE_RESET, PULSE_LINE);
		if(0) {
			FILE *out;
			out = fopen("z80ram.bin", "wb");
			fwrite(z80_mainram, 1, 65536, out);
			fclose(out);
		}
	}
	else
	{
		/* this might not be 100% correct, but several of the games (ddp2, puzzli2 etc. expect the z80 to be turned
           off during data uploads, they write here before the upload  */
         cpunum_set_input_line(1, INPUT_LINE_HALT, ASSERT_LINE);
		/*Note Puzzle Star needs this also*/
	}
}

static WRITE16_HANDLER ( z80_ctrl_w )
{
	log_cb(RETRO_LOG_DEBUG, LOGPRE "Z80: ctrl %04x @ %04x (%06x)\n", data, mem_mask, activecpu_get_pc());
}

static WRITE16_HANDLER ( m68k_l1_w )
{
	if(ACCESSING_LSB) {
		log_cb(RETRO_LOG_DEBUG, LOGPRE "SL 1 m68.w %02x (%06x) IRQ\n", data & 0xff, activecpu_get_pc());
		soundlatch_w(0, data);
		cpunum_set_input_line(1, INPUT_LINE_NMI, PULSE_LINE );
	}
}

static WRITE8_HANDLER( z80_l3_w )
{
	log_cb(RETRO_LOG_DEBUG, LOGPRE "SL 3 z80.w %02x (%04x)\n", data, activecpu_get_pc());
	soundlatch3_w(0, data);
}

static void sound_irq(int level)
{
	cpunum_set_input_line(1, 0, level);
}

struct ics2115_interface pgm_ics2115_interface = {
	{ MIXER(100, MIXER_PAN_LEFT), MIXER(100, MIXER_PAN_RIGHT) },
	REGION_SOUND1,
	sound_irq
};

/* Calendar Emulation */

static unsigned char CalVal, CalMask, CalCom=0, CalCnt=0;

static UINT16 value0, value1, valuekey, ddp3lastcommand;
static UINT32 valueresponse;
extern int ddp3internal_slot;
extern UINT32 ddp3slots[0xff];

static unsigned char bcd(unsigned char data)
{
	return ((data / 10) << 4) | (data % 10);
}

READ16_HANDLER( pgm_calendar_r )
{
	unsigned char calr;
	calr = (CalVal & CalMask) ? 1 : 0;
	CalMask <<= 1;
	return calr;
}

WRITE16_HANDLER( pgm_calendar_w )
{
	static time_t ltime;
	static struct tm *today;

	/* initialize the time, otherwise it crashes*/
	if( !ltime )
	{
		time(&ltime);
		today = localtime(&ltime);
	}

	CalCom <<= 1;
	CalCom |= data & 1;
	++CalCnt;
	if(CalCnt==4)
	{
		CalMask = 1;
		CalVal = 1;
		CalCnt = 0;
		switch(CalCom & 0xf)
		{
			case 1: case 3: case 5: case 7: case 9: case 0xb: case 0xd:
				CalVal++;
				break;

			case 0:
				CalVal=bcd(today->tm_wday); /*??*/
				break;

			case 2:  /*Hours*/
				CalVal=bcd(today->tm_hour);
				break;

			case 4:  /*Seconds*/
				CalVal=bcd(today->tm_sec);
				break;

			case 6:  /*Month*/
				CalVal=bcd(today->tm_mon + 1); /*?? not bcd in MVS*/
				break;

			case 8:
				CalVal=0; /*Controls blinking speed, maybe milliseconds*/
				break;

			case 0xa: /*Day*/
				CalVal=bcd(today->tm_mday);
				break;

			case 0xc: /*Minute*/
				CalVal=bcd(today->tm_min);
				break;

			case 0xe:  /*Year*/
				CalVal=bcd(today->tm_year % 100);
				break;

			case 0xf:  /*Load Date*/
				time(&ltime);
				today = localtime(&ltime);
				break;
		}
	}
}

/*************************************
 *
 *	NVRAM
 *
 *************************************/

static READ16_HANDLER( nvram_r ) /* ddp3blk needs this to boot */
{
	return ((data16_t *)generic_nvram)[offset] | 0xfff0;
}

/*** Memory Maps *************************************************************/


static ADDRESS_MAP_START( pgm_map, ADDRESS_SPACE_PROGRAM, 16 )
	AM_RANGE(0x000000, 0x01ffff) AM_READWRITE(MRA16_ROM, MWA16_ROM)	/* BIOS ROM */
	AM_RANGE(0x100000, 0x5fffff) AM_READWRITE(MRA16_BANK1, MWA16_BANK1)	/* Game ROM */
	AM_RANGE(0x700006, 0x700007) AM_WRITE(MWA16_NOP) /* Watchdog?*/

	AM_RANGE(0x800000, 0x81ffff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&pgm_mainram)	/* Main Ram, Sprites, SRAM? */
	AM_RANGE(0x820000, 0x8fffff) AM_READWRITE(pgm_mirror_r, pgm_mirror_w)

	AM_RANGE(0x900000, 0x903fff) AM_READWRITE(MRA16_RAM, pgm_bg_videoram_w) AM_BASE(&pgm_bg_videoram)	/* Backgrounds */
	AM_RANGE(0x904000, 0x905fff) AM_READWRITE(MRA16_RAM, pgm_tx_videoram_w) AM_BASE(&pgm_tx_videoram)	/* Text Layer */
	AM_RANGE(0x907000, 0x9077ff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&pgm_rowscrollram)
	AM_RANGE(0xa00000, 0xa013ff) AM_READWRITE(MRA16_RAM, paletteram16_xRRRRRGGGGGBBBBB_word_w) AM_BASE(&paletteram16)
	AM_RANGE(0xb00000, 0xb0ffff) AM_READWRITE(MRA16_RAM, pgm_videoregs_w) AM_BASE(&pgm_videoregs)	/* Video Regs inc. Zoom Table */

	AM_RANGE(0xc00002, 0xc00003) AM_READWRITE(soundlatch_word_r, m68k_l1_w)
	AM_RANGE(0xc00004, 0xc00005) AM_READWRITE(soundlatch2_word_r, soundlatch2_word_w)
	AM_RANGE(0xc00006, 0xc00007) AM_READWRITE(pgm_calendar_r, pgm_calendar_w)
	AM_RANGE(0xc00008, 0xc00009) AM_WRITE(z80_reset_w)
	AM_RANGE(0xc0000a, 0xc0000b) AM_WRITE(z80_ctrl_w)
	AM_RANGE(0xc0000c, 0xc0000d) AM_READWRITE(soundlatch3_word_r, soundlatch3_word_w)

	AM_RANGE(0xC08000, 0xC08001) AM_READ(input_port_0_word_r) /* p1+p2 controls*/
	AM_RANGE(0xC08002, 0xC08003) AM_READ(input_port_1_word_r) /* p3+p4 controls*/
	AM_RANGE(0xC08004, 0xC08005) AM_READ(input_port_2_word_r) /* extra controls*/
	AM_RANGE(0xC08006, 0xC08007) AM_READ(input_port_3_word_r) /* dipswitches*/

	AM_RANGE(0xc10000, 0xc1ffff) AM_READWRITE(z80_ram_r, z80_ram_w)	/* Z80 Program */
ADDRESS_MAP_END

static ADDRESS_MAP_START( cavepgm_map, ADDRESS_SPACE_PROGRAM, 16 )
	AM_RANGE(0x000000, 0x3fffff) AM_READWRITE(MRA16_ROM, MWA16_ROM)	/* BIOS ROM */

	AM_RANGE(0x700006, 0x700007) AM_WRITE(MWA16_NOP) /* Watchdog?*/

	AM_RANGE(0x800000, 0x81ffff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&pgm_mainram)	/* Main Ram, Sprites, SRAM? */
	AM_RANGE(0x820000, 0x8fffff) AM_READWRITE(pgm_mirror_r, pgm_mirror_w)
	AM_RANGE(0x800000, 0x81ffff) AM_READWRITE(nvram_r, MWA16_RAM) AM_BASE((data16_t **)&generic_nvram) AM_SIZE(&generic_nvram_size)	/* ddp3blk */

	AM_RANGE(0x900000, 0x903fff) AM_READWRITE(MRA16_RAM, pgm_bg_videoram_w) AM_BASE(&pgm_bg_videoram)	/* Backgrounds */
	AM_RANGE(0x904000, 0x905fff) AM_READWRITE(MRA16_RAM, pgm_tx_videoram_w) AM_BASE(&pgm_tx_videoram)	/* Text Layer */
	AM_RANGE(0x907000, 0x9077ff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&pgm_rowscrollram)
	AM_RANGE(0xa00000, 0xa013ff) AM_READWRITE(MRA16_RAM, paletteram16_xRRRRRGGGGGBBBBB_word_w) AM_BASE(&paletteram16)
	AM_RANGE(0xb00000, 0xb0ffff) AM_READWRITE(MRA16_RAM, pgm_videoregs_w) AM_BASE(&pgm_videoregs)	/* Video Regs inc. Zoom Table */

	AM_RANGE(0xc00002, 0xc00003) AM_READWRITE(soundlatch_word_r, m68k_l1_w)
	AM_RANGE(0xc00004, 0xc00005) AM_READWRITE(soundlatch2_word_r, soundlatch2_word_w)
	AM_RANGE(0xc00006, 0xc00007) AM_READWRITE(pgm_calendar_r, pgm_calendar_w)
	AM_RANGE(0xc00008, 0xc00009) AM_WRITE(z80_reset_w)
	AM_RANGE(0xc0000a, 0xc0000b) AM_WRITE(z80_ctrl_w)
	AM_RANGE(0xc0000c, 0xc0000d) AM_READWRITE(soundlatch3_word_r, soundlatch3_word_w)

	AM_RANGE(0xC08000, 0xC08001) AM_READ(input_port_0_word_r) /* p1+p2 controls*/
	AM_RANGE(0xC08002, 0xC08003) AM_READ(input_port_1_word_r) /* p3+p4 controls*/
	AM_RANGE(0xC08004, 0xC08005) AM_READ(input_port_2_word_r) /* extra controls*/
	AM_RANGE(0xC08006, 0xC08007) AM_READ(input_port_3_word_r) /* dipswitches*/

	AM_RANGE(0xc10000, 0xc1ffff) AM_READWRITE(z80_ram_r, z80_ram_w)	/* Z80 Program */
ADDRESS_MAP_END

static UINT16 *killbld_sharedprotram;

static ADDRESS_MAP_START( killbld_map, ADDRESS_SPACE_PROGRAM, 16 )
	AM_RANGE(0x000000, 0x01ffff) AM_READWRITE(MRA16_ROM, MWA16_ROM)	/* BIOS ROM */
	AM_RANGE(0x100000, 0x2fffff) AM_READWRITE(MRA16_BANK1, MWA16_BANK1)	/* Game ROM */
	AM_RANGE(0x300000, 0x303fff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&killbld_sharedprotram)	/* Shared with protection device */
	AM_RANGE(0x700006, 0x700007) AM_WRITE(MWA16_NOP) /* Watchdog?*/

	AM_RANGE(0x800000, 0x81ffff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&pgm_mainram)	/* Main Ram, Sprites, SRAM? */
	AM_RANGE(0x820000, 0x8fffff) AM_READWRITE(pgm_mirror_r, pgm_mirror_w)

	AM_RANGE(0x900000, 0x903fff) AM_READWRITE(MRA16_RAM, pgm_bg_videoram_w) AM_BASE(&pgm_bg_videoram)	/* Backgrounds */
	AM_RANGE(0x904000, 0x905fff) AM_READWRITE(MRA16_RAM, pgm_tx_videoram_w) AM_BASE(&pgm_tx_videoram)	/* Text Layer */
	AM_RANGE(0x907000, 0x9077ff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&pgm_rowscrollram)
	AM_RANGE(0xa00000, 0xa013ff) AM_READWRITE(MRA16_RAM, paletteram16_xRRRRRGGGGGBBBBB_word_w) AM_BASE(&paletteram16)
	AM_RANGE(0xb00000, 0xb0ffff) AM_READWRITE(MRA16_RAM, pgm_videoregs_w) AM_BASE(&pgm_videoregs)	/* Video Regs inc. Zoom Table */

	AM_RANGE(0xc00002, 0xc00003) AM_READWRITE(soundlatch_word_r, m68k_l1_w)
	AM_RANGE(0xc00004, 0xc00005) AM_READWRITE(soundlatch2_word_r, soundlatch2_word_w)
	AM_RANGE(0xc00006, 0xc00007) AM_READWRITE(pgm_calendar_r, pgm_calendar_w)
	AM_RANGE(0xc00008, 0xc00009) AM_WRITE(z80_reset_w)
	AM_RANGE(0xc0000a, 0xc0000b) AM_WRITE(z80_ctrl_w)
	AM_RANGE(0xc0000c, 0xc0000d) AM_READWRITE(soundlatch3_word_r, soundlatch3_word_w)

	AM_RANGE(0xC08000, 0xC08001) AM_READ(input_port_0_word_r) /* p1+p2 controls*/
	AM_RANGE(0xC08002, 0xC08003) AM_READ(input_port_1_word_r) /* p3+p4 controls*/
	AM_RANGE(0xC08004, 0xC08005) AM_READ(input_port_2_word_r) /* extra controls*/
	AM_RANGE(0xC08006, 0xC08007) AM_READ(input_port_3_word_r) /* dipswitches*/

	AM_RANGE(0xc10000, 0xc1ffff) AM_READWRITE(z80_ram_r, z80_ram_w)	/* Z80 Program */
ADDRESS_MAP_END

static UINT16 *sharedprotram;

static ADDRESS_MAP_START( olds_map, ADDRESS_SPACE_PROGRAM, 16 )
	AM_RANGE(0x000000, 0x01ffff) AM_READWRITE(MRA16_ROM, MWA16_ROM)	/* BIOS ROM */
	AM_RANGE(0x100000, 0x3fffff) AM_READWRITE(MRA16_BANK1, MWA16_BANK1)	/* Game ROM */
	AM_RANGE(0x400000, 0x403fff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&sharedprotram)	/* Shared with protection device */
	AM_RANGE(0x700006, 0x700007) AM_WRITE(MWA16_NOP) /* Watchdog?*/

	AM_RANGE(0x800000, 0x81ffff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&pgm_mainram)	/* Main Ram, Sprites, SRAM? */
	AM_RANGE(0x820000, 0x8fffff) AM_READWRITE(pgm_mirror_r, pgm_mirror_w)

	AM_RANGE(0x900000, 0x903fff) AM_READWRITE(MRA16_RAM, pgm_bg_videoram_w) AM_BASE(&pgm_bg_videoram)	/* Backgrounds */
	AM_RANGE(0x904000, 0x905fff) AM_READWRITE(MRA16_RAM, pgm_tx_videoram_w) AM_BASE(&pgm_tx_videoram)	/* Text Layer */
	AM_RANGE(0x907000, 0x9077ff) AM_READWRITE(MRA16_RAM, MWA16_RAM) AM_BASE(&pgm_rowscrollram)
	AM_RANGE(0xa00000, 0xa013ff) AM_READWRITE(MRA16_RAM, paletteram16_xRRRRRGGGGGBBBBB_word_w) AM_BASE(&paletteram16)
	AM_RANGE(0xb00000, 0xb0ffff) AM_READWRITE(MRA16_RAM, pgm_videoregs_w) AM_BASE(&pgm_videoregs)	/* Video Regs inc. Zoom Table */

	AM_RANGE(0xc00002, 0xc00003) AM_READWRITE(soundlatch_word_r, m68k_l1_w)
	AM_RANGE(0xc00004, 0xc00005) AM_READWRITE(soundlatch2_word_r, soundlatch2_word_w)
	AM_RANGE(0xc00006, 0xc00007) AM_READWRITE(pgm_calendar_r, pgm_calendar_w)
	AM_RANGE(0xc00008, 0xc00009) AM_WRITE(z80_reset_w)
	AM_RANGE(0xc0000a, 0xc0000b) AM_WRITE(z80_ctrl_w)
	AM_RANGE(0xc0000c, 0xc0000d) AM_READWRITE(soundlatch3_word_r, soundlatch3_word_w)

	AM_RANGE(0xC08000, 0xC08001) AM_READ(input_port_0_word_r) /* p1+p2 controls*/
	AM_RANGE(0xC08002, 0xC08003) AM_READ(input_port_1_word_r) /* p3+p4 controls*/
	AM_RANGE(0xC08004, 0xC08005) AM_READ(input_port_2_word_r) /* extra controls*/
	AM_RANGE(0xC08006, 0xC08007) AM_READ(input_port_3_word_r) /* dipswitches*/

	AM_RANGE(0xc10000, 0xc1ffff) AM_READWRITE(z80_ram_r, z80_ram_w)	/* Z80 Program */
ADDRESS_MAP_END

static ADDRESS_MAP_START( z80_map, ADDRESS_SPACE_PROGRAM, 8 )
    AM_RANGE(0x0000, 0xffff) AM_RAM AM_BASE(&z80_mainram)
ADDRESS_MAP_END

static ADDRESS_MAP_START( z80_portmap, ADDRESS_SPACE_IO, 8 )
    AM_RANGE(0x8000, 0x8003) AM_READWRITE(ics2115_r, ics2115_w)
    AM_RANGE(0x8100, 0x81ff) AM_READWRITE(soundlatch3_r, z80_l3_w)
    AM_RANGE(0x8200, 0x82ff) AM_READWRITE(soundlatch_r, soundlatch_w)
    AM_RANGE(0x8400, 0x84ff) AM_READWRITE(soundlatch2_r, soundlatch2_w)
ADDRESS_MAP_END



/*** Input Ports *************************************************************/

/* enough for 4 players, the basic dips mapped are listed in the test mode */

INPUT_PORTS_START( pgm )
	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START2                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER2 )

	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START3                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER3 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER3 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER3 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER3 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER3 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER3 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START4                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER4 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER4 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER4 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER4 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER4 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER4 )

	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_COIN4 )
/*	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON5 ) */ /* test 1p+2p*/
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNKNOWN ) /*  what should i use?*/
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_SERVICE1 ) /* service 1p+2p*/
/*	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON6 ) */ /* test 3p+4p*/
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* what should i use?*/
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_SERVICE2 ) /* service 3p+4p*/
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER3 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/

	PORT_START	/* DSW */
	PORT_SERVICE( 0x0001, IP_ACTIVE_LOW )
	PORT_DIPNAME( 0x0002, 0x0002, "Music" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0002, DEF_STR( On ) )
	PORT_DIPNAME( 0x0004, 0x0004, "Voice" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0004, DEF_STR( On ) )
	PORT_DIPNAME( 0x0008, 0x0008, "Free" )
	PORT_DIPSETTING(      0x0008, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0010, 0x0010, "Stop" )
	PORT_DIPSETTING(      0x0010, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0020, 0x0020, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0040, 0x0040, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0080, 0x0080, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0080, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )

	PORT_START	/* Region */
	PORT_DIPNAME( 0x0003, 0x0000, "Region" )
	PORT_DIPSETTING(      0x0000, "World" )
/*	PORT_DIPSETTING(      0x0001, "World" ) */ /* again?*/
	PORT_DIPSETTING(      0x0002, "Korea" )
	PORT_DIPSETTING(      0x0003, "China" )
INPUT_PORTS_END

INPUT_PORTS_START( sango )
	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START2                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER2 )

	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START3                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER3 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER3 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER3 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER3 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER3 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER3 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START4                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER4 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER4 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER4 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER4 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER4 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER4 )
	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_COIN4 )
/*	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON5 ) */ /* test 1p+2p*/
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNKNOWN ) /*  what should i use?*/
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_SERVICE1 ) /* service 1p+2p*/
/*	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON6 ) */ /* test 3p+4p*/
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* what should i use?*/
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_SERVICE2 ) /* service 3p+4p*/
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER3 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/

	PORT_START	/* DSW */
	PORT_SERVICE( 0x0001, IP_ACTIVE_LOW )
	PORT_DIPNAME( 0x0002, 0x0002, "Music" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0002, DEF_STR( On ) )
	PORT_DIPNAME( 0x0004, 0x0004, "Voice" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0004, DEF_STR( On ) )
	PORT_DIPNAME( 0x0008, 0x0008, "Free" )
	PORT_DIPSETTING(      0x0008, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0010, 0x0010, "Stop" )
	PORT_DIPSETTING(      0x0010, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0020, 0x0020, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0040, 0x0040, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0080, 0x0080, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0080, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )

	PORT_START	/* Region */
	PORT_DIPNAME( 0x000f, 0x0005, "Region" )
	PORT_DIPSETTING(      0x0000, "China" )
	PORT_DIPSETTING(      0x0001, "Taiwan" )
	PORT_DIPSETTING(      0x0002, "Japan (Alta License)" )
	PORT_DIPSETTING(      0x0003, "Korea" )
	PORT_DIPSETTING(      0x0004, "Hong Kong" )
	PORT_DIPSETTING(      0x0005, "World" )
INPUT_PORTS_END


INPUT_PORTS_START( photoy2k )
	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START2                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )

	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START3                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER3 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER3 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER3 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER3 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER3 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER3 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START4                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER4 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER4 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER4 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER4 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER4 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER4 )
	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_COIN4 )
/*  PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON5 ) */ /* test 1p+2p*/
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNKNOWN ) /*  what should i use?*/
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_SERVICE1 ) /* service 1p+2p*/
/*  PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON6 ) */ /* test 3p+4p*/
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* what should i use?*/
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_SERVICE2 ) /* service 3p+4p*/
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER3 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/

	PORT_START	/* DSW */
	PORT_SERVICE( 0x0001, IP_ACTIVE_LOW )
	PORT_DIPNAME( 0x0002, 0x0002, "Music" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0002, DEF_STR( On ) )
	PORT_DIPNAME( 0x0004, 0x0004, "Voice" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0004, DEF_STR( On ) )
	PORT_DIPNAME( 0x0008, 0x0008, "Free" )
	PORT_DIPSETTING(      0x0008, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0010, 0x0010, "Stop" )
	PORT_DIPSETTING(      0x0010, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0020, 0x0020, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0040, 0x0040, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0080, 0x0080, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0080, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )

	PORT_START	/* Region - supplied by protection device */
	PORT_DIPNAME( 0x000f, 0x0003, "Region" )
	PORT_DIPSETTING(      0x0000, "Taiwan" )
	PORT_DIPSETTING(      0x0001, "China" )
	PORT_DIPSETTING(      0x0002, "Japan (Alta License)" )
	PORT_DIPSETTING(      0x0003, "World")
	PORT_DIPSETTING(      0x0004, "Korea" )
	PORT_DIPSETTING(      0x0005, "Hong Kong" )
INPUT_PORTS_END

INPUT_PORTS_START( killbld )
	PORT_START/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START2                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER2 )

	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START3                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER3 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER3 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER3 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER3 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER3 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER3 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START4                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER4 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER4 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER4 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER4 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER4 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3 | IPF_PLAYER4 )

	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_COIN4 )
/*  PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON5 ) */ /* test 1p+2p*/
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNKNOWN ) /*  what should i use?*/
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_SERVICE1 ) /* service 1p+2p*/
/*  PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON6 ) */ /* test 3p+4p*/
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* what should i use?*/
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_SERVICE2 ) /* service 3p+4p*/
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER3 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/

	PORT_START /* DSW */
	PORT_SERVICE( 0x0001, IP_ACTIVE_LOW )
	PORT_DIPNAME( 0x0002, 0x0002, "Music" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0002, DEF_STR( On ) )
	PORT_DIPNAME( 0x0004, 0x0004, "Voice" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0004, DEF_STR( On ) )
	PORT_DIPNAME( 0x0008, 0x0008, "Free" )
	PORT_DIPSETTING(      0x0008, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0010, 0x0010, "Stop" )
	PORT_DIPSETTING(      0x0010, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0020, 0x0020, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0040, 0x0040, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0080, 0x0080, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0080, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )

	PORT_START /* Region - supplied by protection device */
	PORT_DIPNAME( 0x00ff, 0x0021, "Region" )
	PORT_DIPSETTING(      0x0016, "Taiwan" )
	PORT_DIPSETTING(      0x0017, "China" )
	PORT_DIPSETTING(      0x0018, "Hong Kong" )
	PORT_DIPSETTING(      0x0019, "Japan" )
/*  PORT_DIPSETTING(      0x001a, "1a" ) */ /* invalid*/
/*  PORT_DIPSETTING(      0x001b, "1b" ) */ /* invalid*/
/*  PORT_DIPSETTING(      0x001c, "1c" ) */ /* invalid*/
/*  PORT_DIPSETTING(      0x001d, "1d" ) */ /* invalid*/
/*  PORT_DIPSETTING(      0x001e, "1e" ) */ /* invalid*/
/*  PORT_DIPSETTING(      0x001f, "1f" ) */ /* invalid*/
	PORT_DIPSETTING(      0x0020, "Korea" )
	PORT_DIPSETTING(      0x0021, "World" )
INPUT_PORTS_END

INPUT_PORTS_START( olds )
	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START2                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER2 )

	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START3                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER3 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER3 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER3 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER3 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER3 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER3 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START4                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER4 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER4 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER4 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER4 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER4 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER4 )

	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_COIN4 )
/*	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON5 ) */ /* test 1p+2p*/
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNKNOWN ) /*  what should i use?*/
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_SERVICE1 ) /* service 1p+2p*/
/*	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON6 ) */ /* test 3p+4p*/
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* what should i use?*/
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_SERVICE2 ) /* service 3p+4p*/
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER3 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/

	PORT_START	/* DSW */
	PORT_SERVICE( 0x0001, IP_ACTIVE_LOW )
	PORT_DIPNAME( 0x0002, 0x0002, "Music" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0002, DEF_STR( On ) )
	PORT_DIPNAME( 0x0004, 0x0004, "Voice" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0004, DEF_STR( On ) )
	PORT_DIPNAME( 0x0008, 0x0008, "Free" )
	PORT_DIPSETTING(      0x0008, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0010, 0x0010, "Stop" )
	PORT_DIPSETTING(      0x0010, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0020, 0x0020, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0040, 0x0040, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0080, 0x0080, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0080, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )

	PORT_START	/* Region - supplied by protection device */
	PORT_DIPNAME( 0x000f, 0x0006, "Region" )
	PORT_DIPSETTING(      0x0001, "Taiwan" )
	PORT_DIPSETTING(      0x0002, "China" )
	PORT_DIPSETTING(      0x0003, "Japan" )
	PORT_DIPSETTING(      0x0004, "Korea")
	PORT_DIPSETTING(      0x0005, "Hong Kong" )
	PORT_DIPSETTING(      0x0006, "World" )
INPUT_PORTS_END

INPUT_PORTS_START( puzzli2 )
	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START2                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER2 )

	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START3                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER3 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER3 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER3 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER3 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER3 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER3 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START4                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER4 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER4 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER4 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER4 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER4 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER4 )

	PORT_START	/* DSW */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_COIN4 )
/*	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON5 ) */ /* test 1p+2p*/
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNKNOWN ) /*  what should i use?*/
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_SERVICE1 ) /* service 1p+2p*/
/*	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON6 ) */ /* test 3p+4p*/
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* what should i use?*/
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_SERVICE2 ) /* service 3p+4p*/
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1 )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER3 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused?*/

	PORT_START	/* DSW */
	PORT_SERVICE( 0x0001, IP_ACTIVE_LOW )
	PORT_DIPNAME( 0x0002, 0x0002, "Music" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0002, DEF_STR( On ) )
	PORT_DIPNAME( 0x0004, 0x0004, "Voice" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0004, DEF_STR( On ) )
	PORT_DIPNAME( 0x0008, 0x0008, "Free" )
	PORT_DIPSETTING(      0x0008, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0010, 0x0010, "Stop" )
	PORT_DIPSETTING(      0x0010, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0020, 0x0020, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0040, 0x0040, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0080, 0x0080, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0080, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )

	PORT_START	/* Region */
	PORT_DIPNAME( 0x000f, 0x0005, "Region" )
	PORT_DIPSETTING(      0x0000, "Taiwan" )
	PORT_DIPSETTING(      0x0001, "China" )
	PORT_DIPSETTING(      0x0002, "Japan (Alta License)" )
	PORT_DIPSETTING(      0x0003, "Korea" )
	PORT_DIPSETTING(      0x0004, "Hong Kong" )
	PORT_DIPSETTING(      0x0005, "World" )
INPUT_PORTS_END

INPUT_PORTS_START( ddp2 )
	PORT_START	/* P1 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START1                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER1 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER1 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER1 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER1 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER1 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START2                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER2 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER2 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER2 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER2 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER2 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER2 )

	PORT_START	/* P2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_START3                       )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER3 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER3 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER3 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER3 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER3 )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER3 )
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_START4                       )
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_JOYSTICK_UP    | IPF_PLAYER4 )
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN  | IPF_PLAYER4 )
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT  | IPF_PLAYER4 )
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER4 )
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_BUTTON1        | IPF_PLAYER4 )
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_BUTTON2        | IPF_PLAYER4 )
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_BUTTON3        | IPF_PLAYER4 )

	PORT_START	/* Service */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_COIN2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_COIN3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_COIN4 )
/* 	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON5 ) // test 1p+2p */
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNKNOWN ) /*  what should i use? */
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_SERVICE1 ) /* service 1p+2p */
/* 	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_BUTTON6 ) // test 3p+4p */
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* what should i use? */
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_SERVICE2 ) /* service 3p+4p */
	PORT_BIT( 0x0100, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER1)
	PORT_BIT( 0x0200, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER2)
	PORT_BIT( 0x0400, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER3)
	PORT_BIT( 0x0800, IP_ACTIVE_LOW, IPT_BUTTON4 | IPF_PLAYER4)
	PORT_BIT( 0x1000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* unused? */
	PORT_BIT( 0x2000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused? */
	PORT_BIT( 0x4000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused? */
	PORT_BIT( 0x8000, IP_ACTIVE_LOW, IPT_UNKNOWN ) /* uused? */

	PORT_START	/* DSW */
	PORT_SERVICE( 0x0001, IP_ACTIVE_LOW )
	PORT_DIPNAME( 0x0002, 0x0002, "Music" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0002, DEF_STR( On ) )
	PORT_DIPNAME( 0x0004, 0x0004, "Voice" )
	PORT_DIPSETTING(      0x0000, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0004, DEF_STR( On ) )
	PORT_DIPNAME( 0x0008, 0x0008, "Free" )
	PORT_DIPSETTING(      0x0008, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0010, 0x0010, "Stop" )
	PORT_DIPSETTING(      0x0010, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0020, 0x0020, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0020, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0040, 0x0040, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0040, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )
	PORT_DIPNAME( 0x0080, 0x0080, DEF_STR( Unused ) )
	PORT_DIPSETTING(      0x0080, DEF_STR( Off ) )
	PORT_DIPSETTING(      0x0000, DEF_STR( On ) )

	PORT_START	/* Region */
	PORT_DIPNAME( 0x000f, 0x0005, "Region" )
	PORT_DIPSETTING(      0x0000, "China" )
	PORT_DIPSETTING(      0x0001, "Taiwan" )
	PORT_DIPSETTING(      0x0002, "Japan (Cave License)" )
	PORT_DIPSETTING(      0x0003, "Korea" )
	PORT_DIPSETTING(      0x0004, "Hong Kong" )
	PORT_DIPSETTING(      0x0005, "World" )
INPUT_PORTS_END

/*** GFX Decodes *************************************************************/

/* we can't decode the sprite data like this because it isn't tile based.  the
   data decoded by pgm32_charlayout was rearranged at start-up */

static struct GfxLayout pgm8_charlayout =
{
	8,8,
	RGN_FRAC(1,1),
	4,
	{ 0,1,2,3 },
	{ 4, 0, 12, 8, 20,16,  28, 24 },
	{ 0*32, 1*32, 2*32, 3*32, 4*32, 5*32, 6*32, 7*32 },
	8*32
};

static struct GfxLayout pgm32_charlayout =
{
	32,32,
	RGN_FRAC(1,1),
	5,
	{ 3,4,5,6,7 },
	{ 0  , 8 ,16 ,24 ,32 ,40 ,48 ,56 ,
	  64 ,72 ,80 ,88 ,96 ,104,112,120,
	  128,136,144,152,160,168,176,184,
	  192,200,208,216,224,232,240,248 },
	{ 0*256, 1*256, 2*256, 3*256, 4*256, 5*256, 6*256, 7*256,
	  8*256, 9*256,10*256,11*256,12*256,13*256,14*256,15*256,
	 16*256,17*256,18*256,19*256,20*256,21*256,22*256,23*256,
	 24*256,25*256,26*256,27*256,28*256,29*256,30*256,31*256 },
	 32*256
};

static struct GfxDecodeInfo gfxdecodeinfo[] =
{
	{ REGION_GFX1, 0, &pgm8_charlayout,    0x800, 32  }, /* 8x8x4 Tiles */
	{ REGION_GFX2, 0, &pgm32_charlayout,   0x400, 32  }, /* 32x32x5 Tiles */
	{ -1 } /* end of array */
};

/*** Machine Driver **********************************************************/

/* IRQ6 at vblank and IRQ4 every 62 lines, as enabled in the video control register (vidhrdw) */
static INTERRUPT_GEN( pgm_interrupt )
{
	pgm_video_vblank();
}

void pgm_prot_register_state(void);

static MACHINE_INIT( pgm )
{
    cpunum_set_input_line(1, INPUT_LINE_HALT, ASSERT_LINE);
    pgm_video_reset();
}

static void pgm_register_state(void)
{
	state_save_register_UINT8 ("pgm", 0, "CalVal", &CalVal, 1);
	state_save_register_UINT8 ("pgm", 0, "CalMask", &CalMask, 1);
	state_save_register_UINT8 ("pgm", 0, "CalCom", &CalCom, 1);
	state_save_register_UINT8 ("pgm", 0, "CalCnt", &CalCnt, 1);
	state_save_register_UINT16("pgm", 0, "asic_value0", &value0, 1);
	state_save_register_UINT16("pgm", 0, "asic_value1", &value1, 1);
	state_save_register_UINT16("pgm", 0, "asic_valuekey", &valuekey, 1);
	state_save_register_UINT16("pgm", 0, "asic_lastcommand", &ddp3lastcommand, 1);
	state_save_register_UINT32("pgm", 0, "asic_valueresponse", &valueresponse, 1);
	state_save_register_INT32 ("pgm", 0, "asic_internal_slot", &ddp3internal_slot, 1);
	state_save_register_UINT32("pgm", 0, "asic_slots", ddp3slots, 0xff);
	pgm_prot_register_state();
}

static MACHINE_INIT( olds )
{
	machine_init_pgm();
	/*	written by protection device
	there seems to be an auto-dma that writes from $401000-402573?
	*/
	sharedprotram[0x1000/2] = 0x4749; /* 'IGS.28' */
	sharedprotram[0x1002/2] = 0x2E53;
	sharedprotram[0x1004/2] = 0x3832;

	sharedprotram[0x3064/2] = 0xB315; /* crc? */
}

static MACHINE_DRIVER_START( pgm )

	/* basic machine hardware */
	MDRV_CPU_ADD(M68000, 20000000) /* 20 mhz! verified on real board */
	MDRV_CPU_PROGRAM_MAP(pgm_map, 0)
	MDRV_CPU_VBLANK_INT(pgm_interrupt,1)

	MDRV_CPU_ADD(Z80, 8468000)
	MDRV_CPU_PROGRAM_MAP(z80_map, 0)
	MDRV_CPU_IO_MAP(z80_portmap, 0)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU | CPU_16BIT_PORT)

	MDRV_SOUND_ADD(ICS2115, pgm_ics2115_interface)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(DEFAULT_60HZ_VBLANK_DURATION)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER )
	MDRV_SCREEN_SIZE(64*8, 64*8)
	MDRV_VISIBLE_AREA(0*8, 56*8-1, 0*8, 28*8-1)
	MDRV_GFXDECODE(gfxdecodeinfo)
	MDRV_PALETTE_LENGTH(0x1400/2)

	MDRV_VIDEO_START(pgm)
	MDRV_VIDEO_EOF(pgm)
	MDRV_VIDEO_UPDATE(pgm)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( cavepgm )

	/* basic machine hardware */
	MDRV_CPU_ADD(M68000, 20000000) /* 20 mhz! verified on real board */
	MDRV_CPU_PROGRAM_MAP(cavepgm_map, 0)
	MDRV_CPU_VBLANK_INT(pgm_interrupt,1)

	MDRV_CPU_ADD(Z80, 8468000)
	MDRV_CPU_PROGRAM_MAP(z80_map, 0)
	MDRV_CPU_IO_MAP(z80_portmap, 0)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU | CPU_16BIT_PORT)
	
	MDRV_NVRAM_HANDLER(generic_0fill)

	MDRV_SOUND_ADD(ICS2115, pgm_ics2115_interface)

    MDRV_FRAMES_PER_SECOND(59.170000)
	MDRV_VBLANK_DURATION(DEFAULT_60HZ_VBLANK_DURATION)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER )
	MDRV_SCREEN_SIZE(64*8, 64*8)
	MDRV_VISIBLE_AREA(0*8, 56*8-1, 0*8, 28*8-1)
	MDRV_GFXDECODE(gfxdecodeinfo)
	MDRV_PALETTE_LENGTH(0x1400/2)

	MDRV_VIDEO_START(pgm)
	MDRV_VIDEO_EOF(pgm)
	MDRV_VIDEO_UPDATE(pgm)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( killbld )

	/* basic machine hardware */
	MDRV_CPU_ADD(M68000, 20000000) /* 20 mhz! verified on real board */
	MDRV_CPU_PROGRAM_MAP(killbld_map, 0)
	MDRV_CPU_VBLANK_INT(pgm_interrupt,1)

	MDRV_CPU_ADD(Z80, 8468000)
	MDRV_CPU_PROGRAM_MAP(z80_map, 0)
	MDRV_CPU_IO_MAP(z80_portmap, 0)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU | CPU_16BIT_PORT)

	MDRV_SOUND_ADD(ICS2115, pgm_ics2115_interface)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(DEFAULT_60HZ_VBLANK_DURATION)
	MDRV_MACHINE_INIT(killbld)

	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER )
	MDRV_SCREEN_SIZE(64*8, 64*8)
	MDRV_VISIBLE_AREA(0*8, 56*8-1, 0*8, 28*8-1)
	MDRV_GFXDECODE(gfxdecodeinfo)
	MDRV_PALETTE_LENGTH(0x1400/2)

	MDRV_VIDEO_START(pgm)
	MDRV_VIDEO_EOF(pgm)
	MDRV_VIDEO_UPDATE(pgm)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( olds )

	/* basic machine hardware */
	MDRV_CPU_ADD(M68000, 20000000) /* 20 mhz! verified on real board */
	MDRV_CPU_PROGRAM_MAP(olds_map, 0)
	MDRV_CPU_VBLANK_INT(pgm_interrupt,1)

	MDRV_CPU_ADD(Z80, 8468000)
	MDRV_CPU_PROGRAM_MAP(z80_map, 0)
	MDRV_CPU_IO_MAP(z80_portmap, 0)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU | CPU_16BIT_PORT)

	MDRV_SOUND_ADD(ICS2115, pgm_ics2115_interface)

	MDRV_FRAMES_PER_SECOND(60)
	MDRV_VBLANK_DURATION(DEFAULT_60HZ_VBLANK_DURATION)
	MDRV_MACHINE_INIT(olds)
	
	/* video hardware */
	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER )
	MDRV_SCREEN_SIZE(64*8, 64*8)
	MDRV_VISIBLE_AREA(0*8, 56*8-1, 0*8, 28*8-1)
	MDRV_GFXDECODE(gfxdecodeinfo)
	MDRV_PALETTE_LENGTH(0x1400/2)

	MDRV_VIDEO_START(pgm)
	MDRV_VIDEO_EOF(pgm)
	MDRV_VIDEO_UPDATE(pgm)
MACHINE_DRIVER_END

/*** Init Stuff **************************************************************/

/* This function expands the 32x32 5-bit data into a format which is easier to
   decode in MAME */

static void expand_32x32x5bpp(void)
{
	data8_t *src    = memory_region       ( REGION_GFX1 );
	data8_t *dst    = memory_region       ( REGION_GFX2 );
	size_t  srcsize = memory_region_length( REGION_GFX1 );
	int cnt, pix;

	for (cnt = 0; cnt < srcsize/5 ; cnt ++)
	{
		pix =  ((src[0+5*cnt] >> 0)& 0x1f );							  dst[0+8*cnt]=pix;
		pix =  ((src[0+5*cnt] >> 5)& 0x07) | ((src[1+5*cnt] << 3) & 0x18);dst[1+8*cnt]=pix;
		pix =  ((src[1+5*cnt] >> 2)& 0x1f );		 					  dst[2+8*cnt]=pix;
		pix =  ((src[1+5*cnt] >> 7)& 0x01) | ((src[2+5*cnt] << 1) & 0x1e);dst[3+8*cnt]=pix;
		pix =  ((src[2+5*cnt] >> 4)& 0x0f) | ((src[3+5*cnt] << 4) & 0x10);dst[4+8*cnt]=pix;
		pix =  ((src[3+5*cnt] >> 1)& 0x1f );							  dst[5+8*cnt]=pix;
		pix =  ((src[3+5*cnt] >> 6)& 0x03) | ((src[4+5*cnt] << 2) & 0x1c);dst[6+8*cnt]=pix;
		pix =  ((src[4+5*cnt] >> 3)& 0x1f );							  dst[7+8*cnt]=pix;
	}
}

/* This function expands the sprite colour data (in the A Roms) from 3 pixels
   in each word to a byte per pixel making it easier to use */

data8_t *pgm_sprite_a_region;
size_t	pgm_sprite_a_region_allocate;

static void expand_colourdata(void)
{
	data8_t *src    = memory_region       ( REGION_GFX3 );
	size_t  srcsize = memory_region_length( REGION_GFX3 );
	int cnt;
	size_t	needed = srcsize / 2 * 3;

	/* work out how much ram we need to allocate to expand the sprites into
	   and be able to mask the offset */
	pgm_sprite_a_region_allocate = 1;
	while (pgm_sprite_a_region_allocate < needed)
		pgm_sprite_a_region_allocate = pgm_sprite_a_region_allocate <<1;

	pgm_sprite_a_region = auto_malloc (pgm_sprite_a_region_allocate);


	for (cnt = 0 ; cnt < srcsize/2 ; cnt++)
	{
		data16_t colpack;

		colpack = ((src[cnt*2]) | (src[cnt*2+1] << 8));
		pgm_sprite_a_region[cnt*3+0] = (colpack >> 0 ) & 0x1f;
		pgm_sprite_a_region[cnt*3+1] = (colpack >> 5 ) & 0x1f;
		pgm_sprite_a_region[cnt*3+2] = (colpack >> 10) & 0x1f;
	}
}

static void pgm_basic_init(void)
{
	unsigned char *ROM = memory_region(REGION_CPU1);
	memory_set_bankptr(1,&ROM[0x100000]);

	expand_32x32x5bpp();
	expand_colourdata();
	pgm_register_state();
}

/* Oriental Legend INIT */


static DRIVER_INIT( orlegend )
{
	pgm_basic_init();

	memory_install_read16_handler (0, ADDRESS_SPACE_PROGRAM, 0xC0400e, 0xC0400f, 0, 0, pgm_asic3_r);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0xC04000, 0xC04001, 0, 0, pgm_asic3_reg_w);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0xC0400e, 0xC0400f, 0, 0, pgm_asic3_w);
}

static DRIVER_INIT( dragwld2 )
{
	data16_t *mem16 = (data16_t *)memory_region(REGION_CPU1);

	pgm_basic_init();

 	pgm_dw2_decrypt();

/* this seems to be some strange protection, its not right yet ..

<ElSemi> patch the jmp (a0) to jmp(a3) (otherwise they jump to illegal code)
<ElSemi> there are 3 (consecutive functions)
<ElSemi> 303bc
<ElSemi> 30462
<ElSemi> 304f2

*/
	mem16[0x1303bc/2]=0x4e93;
	mem16[0x130462/2]=0x4e93;
	mem16[0x1304F2/2]=0x4e93;

/*

<ElSemi> Here is how to "bypass" the dw2 hang protection, it fixes the mode
select and after failing in the 2nd stage (probably there are other checks
out there).

*/
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0xd80000, 0xd80003, 0, 0, dw2_d80000_r);

}

static DRIVER_INIT( kov )
{
	pgm_basic_init();

	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500003, 0, 0, ASIC28_r16);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500003, 0, 0, ASIC28_w16);

	/* 0x4f0000 - ? is actually ram shared with the protection device,
	  the protection device provides the region code */
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x4f0000, 0x4fffff, 0, 0, sango_protram_r);

 	pgm_kov_decrypt();
}


static DRIVER_INIT( djlzz )
{
	pgm_basic_init();

	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500003, 0, 0, ASIC28_r16);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500003, 0, 0, ASIC28_w16);

	/* 0x4f0000 - ? is actually ram shared with the protection device,
	  the protection device provides the region code */
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x4f0000, 0x4fffff, 0, 0, sango_protram_r);

 	pgm_djlzz_decrypt();
}



static DRIVER_INIT( olds103t )
{
	pgm_basic_init();
}


/* Killing Blade uses some kind of DMA protection device which can copy data from a data rom.  The
   MCU appears to have an internal ROM as if you remove the data ROM then the shared ram is filled
   with a constant value.
   The device can perform various decryption operations on the data it copies.
*/

static int kb_cmd;
static int kb_reg;
static int kb_ptr;
UINT32 kb_regs[0x10];


static WRITE16_HANDLER( killbld_prot_w )
{
	offset &= 0xf;

	if (offset == 0)
		kb_cmd = data;
	else /* offset==2 */
	{
		log_cb(RETRO_LOG_DEBUG, LOGPRE "%06X: ASIC25 W CMD %X  VAL %X\n", activecpu_get_pc(),kb_cmd,data);
		if (kb_cmd == 0)
			kb_reg = data;
		else if (kb_cmd == 2)
		{
			if (data == 1)	/* Execute cmd */
			{
				UINT16 cmd = killbld_sharedprotram[0x200/2];

				if (cmd == 0x6d)	/* Store values to asic ram */
				{
					UINT32 p1 = (killbld_sharedprotram[0x298/2] << 16) | killbld_sharedprotram[0x29a/2];
					UINT32 p2 = (killbld_sharedprotram[0x29c/2] << 16) | killbld_sharedprotram[0x29e/2];

					if ((p2 & 0xffff) == 0x9)	/* Set value */
					{
						int reg = (p2 >> 16) & 0xffff;
						if (reg & 0x200)
							kb_regs[reg & 0xff] = p1;
					}
					if ((p2 & 0xffff) == 0x6)	/* Add value */
					{
						int src1 = (p1 >> 16) & 0xff;
						int src2 = (p1 >> 0) & 0xff;
						int dst = (p2 >> 16) & 0xff;
						kb_regs[dst] = kb_regs[src2] - kb_regs[src1];
					}
					if ((p2 & 0xffff) == 0x1)	/* Add Imm? */
					{
						int reg = (p2 >> 16) & 0xff;
						int imm = (p1 >> 0) & 0xffff;
						kb_regs[reg] += imm;
					}
					if ((p2 & 0xffff) == 0xa)	/* Get value */
					{
						int reg = (p1 >> 16) & 0xFF;
						killbld_sharedprotram[0x29c/2] = (kb_regs[reg] >> 16) & 0xffff;
						killbld_sharedprotram[0x29e/2] = kb_regs[reg] & 0xffff;
					}
				}
				if(cmd == 0x4f)	/* memcpy with encryption / scrambling */
				{
					UINT16 src = killbld_sharedprotram[0x290 / 2] >> 1; /* ? */
					UINT32 dst = killbld_sharedprotram[0x292 / 2];
					UINT16 size = killbld_sharedprotram[0x294 / 2];
					UINT16 mode = killbld_sharedprotram[0x296 / 2];

					UINT16 param;
					
					/*
                    P_SRC =0x300290 (offset from prot rom base)
                    P_DST =0x300292 (words from 0x300000)
                    P_SIZE=0x300294 (words)
                    P_MODE=0x300296
                    Mode 5 direct
                    Mode 6 swap nibbles and bytes
                    1,2,3 table based ops
                    */
	
					param = mode >> 8;
					mode &=0xf;  /* what are the other bits? */

					if (mode == 0)
					{
						logerror("unhandled copy mode %04x!\n", mode);
						/* not used by killing blade */
						/* plain byteswapped copy */
					}
					if ((mode == 1) || (mode == 2) || (mode == 3))
					{
						/* mode3 applies a xor from a 0x100 byte table to the data being
						   transferred
						   the table is stored at the start of the protection rom.
						   the param used with the mode gives a start offset into the table
						   odd offsets seem to change the table slightly (see rawDataOdd)
					   */
						  					
						/*
						unsigned char rawDataOdd[256] = {
							0xB6, 0xA8, 0xB1, 0x5D, 0x2C, 0x5D, 0x4F, 0xC1,
							0xCF, 0x39, 0x3A, 0xB7,	0x65, 0x85, 0xD9, 0xEE,
							0xDB, 0x7B, 0x5F, 0x81, 0x03, 0x6D, 0xEB, 0x07,
							0x0F, 0xB5, 0x61, 0x59, 0xCD, 0x60, 0x06, 0x21,
							0xA0, 0x99, 0xDD, 0x27,	0x42, 0xD7, 0xC5, 0x5B,
							0x3B, 0xC6, 0x4F, 0xA2, 0x20, 0xF6, 0x61, 0x61,
							0x8C, 0x46, 0x8C, 0xCA, 0xE0, 0x0E, 0x2C, 0xE9,
							0xBA, 0x0F, 0x45, 0x6D,	0x36, 0x1C, 0x18, 0x37,
							0xE7, 0x85, 0x89, 0xA4, 0x94, 0x46, 0x30, 0x9B,
							0xB2, 0xF4, 0x41, 0x55, 0xA5, 0x63, 0x1C, 0xEF,
							0xB7, 0x18, 0xB3, 0xB1,	0xD4, 0x72, 0xA0, 0x1C,
							0x0B, 0x97, 0x02, 0xB6, 0xC5, 0x1F, 0x1B, 0x94,
							0xC3, 0x83, 0xAA, 0xAC, 0xD9, 0x44, 0x09, 0xD7,
							0x6C, 0xDB, 0x07, 0xA9,	0xAD, 0x64, 0x83, 0xF1,
							0x92, 0x09, 0xCD, 0x0E, 0x99, 0x2F, 0xBC, 0xF8,
							0x3C, 0x63, 0x8F, 0x0A, 0x33, 0x03, 0x84, 0x91,
							0x6C, 0xAC, 0x3A, 0x15,	0xCB, 0x67, 0xC7, 0x69,
							0xA1, 0x92, 0x99, 0x74, 0xEE, 0x90, 0x0D, 0xBE,
							0x57, 0x30, 0xD1, 0xBA, 0xE5, 0xDE, 0xFA, 0xD6,
							0x83, 0x8C, 0xE4, 0x43,	0x36, 0x5E, 0xCD, 0x84,
							0x1A, 0x18, 0x31, 0xB9, 0x20, 0x48, 0xE3, 0xA8,
							0x89, 0x32, 0xF0, 0x90, 0x21, 0x80, 0x33, 0xAE,
							0x3C, 0xA6, 0xB8, 0x8C,	0x72, 0x17, 0xD1, 0x0C,
							0x1A, 0x29, 0xFA, 0x38, 0x87, 0xC9, 0x6E, 0xC7,
							0x05, 0xDE, 0x85, 0x6E, 0x92, 0x7E, 0xD4, 0xED,
							0x5C, 0xD3, 0x03, 0xD4,	0xFE, 0xCB, 0x6C, 0x19,
							0x7A, 0x83, 0x79, 0x5B, 0xF6, 0x71, 0xBA, 0xF4,
							0x37, 0x53, 0xC9, 0xC1, 0xDE, 0xDB, 0xDE, 0xB1,
							0x64, 0x17, 0x31, 0x0E,	0xD7, 0xA2, 0x13, 0x8E,
							0x52, 0x8D, 0xCB, 0x19, 0x3D, 0x0B, 0x31, 0x58,
							0x4A, 0xDE, 0x0C, 0x01, 0x2B, 0x85, 0x2D, 0xE5,
							0x13, 0x22, 0x48, 0xB6,	0xF3, 0x2D, 0x00, 0x9A
						};
						*/
						int x;
						UINT16 *PROTROM = (UINT16*)memory_region(REGION_USER1);

						for (x = 0; x < size; x++)
						{
				
							UINT16 dat2 = PROTROM[src + x];

							UINT8 extraoffset = param&0xfe; /* the lowest bit changed the table addressing in tests, see 'rawDataOdd' table instead.. it's still related to the main one, not identical */
							UINT8* dectable = (UINT8*)memory_region(REGION_USER1);/* rawDataEven; the basic decryption table is at the start of the mcu data rom! at least in killbld */
							UINT16 extraxor = ((dectable[((x*2)+0+extraoffset)&0xff]) << 8) | (dectable[((x*2)+1+extraoffset)&0xff] << 0);
							
							dat2 = ((dat2 & 0x00ff)<<8) | ((dat2 & 0xff00)>>8);
							
							if (mode==3) dat2 ^= extraxor;						
							if (mode==2) dat2 += extraxor;
							if (mode==1) dat2 -= extraxor;
							
							/*if (dat!=dat2)
								logerror("Mode %04x Param %04x Mismatch %04x %04x\n", mode, param, dat, dat2);
							*/

							killbld_sharedprotram[dst + x] = dat2;
						}
	
						/* hack, patches out some additional security checks... we need to emulate them instead!
						  they occur before it displays the disclaimer, so if you remove the overlay patches it will display
						  the highscore table before coming up with this error... */
						if ((mode==3) && (param==0x54) && (src*2==0x2120) && (dst*2==0x2600)) killbld_sharedprotram[0x2600 / 2] = 0x4e75;
						
					}
					if (mode == 4)
					{
						logerror("unhandled copy mode %04x!\n", mode);
						/* not used by killing blade */
						/* looks almost like a fixed value xor, but isn't */
					}
					else if (mode == 5)
					{
						/* mode 5 seems to be a straight copy */
						int x;
						UINT16 *PROTROM = (UINT16*)memory_region(REGION_USER1);
						for (x = 0; x < size; x++)
						{
							UINT16 dat = PROTROM[src + x];


							killbld_sharedprotram[dst + x] = dat;
						}
					}
					else if (mode == 6)
					{
						/* mode 6 seems to swap bytes and nibbles */
						int x;
						UINT16 *PROTROM = (UINT16*)memory_region(REGION_USER1);
						for (x = 0; x < size; x++)
						{
							UINT16 dat = PROTROM[src + x];

							dat = ((dat & 0xf000) >> 12)|
								  ((dat & 0x0f00) >> 4)|
								  ((dat & 0x00f0) << 4)|
								  ((dat & 0x000f) << 12);

							killbld_sharedprotram[dst + x] = dat;
						}
					}
					else if (mode == 7)
					{
						logerror("unhandled copy mode %04x!\n", mode);
						/* not used by killing blade */
						/* weird mode, the params get left in memory? - maybe it's a NOP? */
					}
					else
					{
						logerror("unhandled copy mode %04x!\n", mode);
						/* not used by killing blade */
						/* invalid? */

					}

				}
				kb_reg++;
			}
		}
		else if (kb_cmd == 4)
			kb_ptr = data;
		else if (kb_cmd == 0x20)
			kb_ptr++;
	}
}

static READ16_HANDLER( killbld_prot_r )
{

	UINT16 res ;

	offset &= 0xf;
	res = 0;

	if (offset == 1)
	{
		if (kb_cmd == 1)
		{
			res = kb_reg & 0x7f;
		}
		else if (kb_cmd == 5)
		{
			UINT32 protvalue = 0x89911400 | readinputport(4);
			res = (protvalue >> (8 * (kb_ptr - 1))) & 0xff;
		}
	}
	log_cb(RETRO_LOG_DEBUG, LOGPRE "%06X: ASIC25 R CMD %X  VAL %X\n", activecpu_get_pc(),kb_cmd,res);
	return res;
}

static MACHINE_INIT( killbld )
{
	int i;

	machine_init_pgm();

	/* fill the protection ram with a5 */
	for (i = 0; i < 0x4000/2; i++)
		killbld_sharedprotram[i] = 0xa5a5;

}


/* ASIC025/ASIC022 don't provide rom patches like the DW2 protection does, the previous dump was bad :-) */
static DRIVER_INIT( killbld )
{

	pgm_basic_init();
	pgm_killbld_decrypt();

	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0xd40000, 0xd40003, 0, 0, killbld_prot_r);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0xd40000, 0xd40003, 0, 0, killbld_prot_w);
	
	kb_cmd = 0;
	kb_reg = 0;
	kb_ptr = 0;
	memset(kb_regs, 0, sizeof(kb_regs));


}

extern READ16_HANDLER( PSTARS_protram_r );
extern READ16_HANDLER( PSTARS_r16 );
extern WRITE16_HANDLER( PSTARS_w16 );

static DRIVER_INIT( pstar )
{
	pgm_basic_init();
 	pgm_pstar_decrypt();

	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x4f0000, 0x4f0025, 0, 0, PSTARS_protram_r);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500003, 0, 0, PSTARS_r16);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500005, 0, 0, PSTARS_w16);

}

/* olds */
int           olds_cmd;
int           olds_reg;
int           olds_ptr;
UINT16        olds_bs;
UINT16        olds_cmd3;
UINT16        olds_prot_hold;
UINT16        olds_prot_hilo;
UINT16        olds_prot_hilo_select;
const UINT8  *olds_prot_hilo_source2;
UINT32 olds_prot_addr( UINT16 addr );
UINT32 olds_read_reg( UINT16 addr );
void olds_write_reg( UINT16 addr, UINT32 val );
void IGS028_do_dma(UINT16 src, UINT16 dst, UINT16 size, UINT16 mode);
void olds_protection_calculate_hilo(void);
void olds_protection_calculate_hold(int y, int z);
READ16_HANDLER( olds_r );
WRITE16_HANDLER( olds_w );
/* tables are xored by table at $1998dc
   tables are the same as drgw3 and drgw2
*/
static const UINT8 olds_source_data[8][0xec] = /* table addresses $2951CA */
{
	{ /* region 0, unused... */
		0,
	},
	{ /* region 1, $1A669A */
		0x67, 0x51, 0xf3, 0x19, 0xa0, 0x11, 0xe1, 0x11, 0x10, 0xee, 0xe3, 0xf6, 0xbe, 0x81, 0x35, 0xe3,
		0xfb, 0xe6, 0xef, 0xdf, 0x61, 0x01, 0xfa, 0x22, 0x5d, 0x43, 0x01, 0xa5, 0x3b, 0x17, 0xd4, 0x74,
		0xf0, 0xf4, 0xf3, 0x43, 0xb5, 0x19, 0x04, 0xd5, 0x84, 0xce, 0x87, 0xfe, 0x35, 0x3e, 0xc4, 0x3c,
		0xc7, 0x85, 0x2a, 0x33, 0x00, 0x86, 0xd0, 0x4d, 0x65, 0x4b, 0xf9, 0xe9, 0xc0, 0xba, 0xaa, 0x77,
		0x9e, 0x66, 0xf6, 0x0f, 0x4f, 0x3a, 0xb6, 0xf1, 0x64, 0x9a, 0xe9, 0x25, 0x1a, 0x5f, 0x22, 0xa3,
		0xa2, 0xbf, 0x4b, 0x77, 0x3f, 0x34, 0xc9, 0x6e, 0xdb, 0x12, 0x5c, 0x33, 0xa5, 0x8b, 0x6c, 0xb1,
		0x74, 0xc8, 0x40, 0x4e, 0x2f, 0xe7, 0x46, 0xae, 0x99, 0xfc, 0xb0, 0x55, 0x54, 0xdf, 0xa7, 0xa1,
		0x0f, 0x5e, 0x49, 0xcf, 0x56, 0x3c, 0x90, 0x2b, 0xac, 0x65, 0x6e, 0xdb, 0x58, 0x3e, 0xc9, 0x00,
		0xae, 0x53, 0x4d, 0x92, 0xfa, 0x40, 0xb2, 0x6b, 0x65, 0x4b, 0x90, 0x8a, 0x0c, 0xe2, 0xa5, 0x9a,
		0xd0, 0x20, 0x29, 0x55, 0xa4, 0x44, 0xac, 0x51, 0x87, 0x54, 0x53, 0x34, 0x24, 0x4b, 0x81, 0x67,
		0x34, 0x4c, 0x5f, 0x31, 0x4e, 0xf2, 0xf1, 0x19, 0x18, 0x1c, 0x34, 0x38, 0xe1, 0x81, 0x17, 0xcf,
		0x24, 0xb9, 0x9a, 0xcb, 0x34, 0x51, 0x50, 0x59, 0x44, 0xb1, 0x0b, 0x50, 0x95, 0x6c, 0x48, 0x7e,
		0x14, 0xa4, 0xc6, 0xd9, 0xd3, 0xa5, 0xd6, 0xd0, 0xc5, 0x97, 0xf0, 0x45, 0xd0, 0x98, 0x51, 0x91,
		0x9f, 0xa3, 0x43, 0x51, 0x05, 0x90, 0xee, 0xca, 0x7e, 0x5f, 0x72, 0x53, 0xb1, 0xd3, 0xaf, 0x36,
		0x08, 0x75, 0xb0, 0x9b, 0xe0, 0x0d, 0x43, 0x88, 0xaa, 0x27, 0x44, 0x11
	},
	{ /* region 2, $19A5F8 */
		0xf9, 0x19, 0xf3, 0x09, 0xa0, 0x11, 0xe0, 0x11, 0x10, 0x22, 0xfd, 0x8e, 0xd3, 0xc8, 0x31, 0x67,
		0xc0, 0x10, 0x3c, 0xc2, 0x03, 0xf2, 0x6a, 0x0a, 0x54, 0x49, 0xca, 0xb5, 0x4b, 0xe0, 0x94, 0xe8,
		0x8d, 0xc8, 0x90, 0xee, 0x6b, 0x6f, 0xfa, 0x09, 0x76, 0x84, 0x6f, 0x55, 0xd1, 0x94, 0xca, 0x9c,
		0xe1, 0x22, 0xc6, 0x02, 0xb5, 0x8c, 0xf9, 0x3a, 0x52, 0x10, 0xf0, 0x22, 0xe4, 0x11, 0x15, 0x73,
		0x5e, 0x9e, 0xde, 0xc4, 0x5a, 0xbd, 0xa3, 0x89, 0xe7, 0x9b, 0x95, 0x5d, 0x75, 0xf6, 0xc3, 0x9f,
		0xe4, 0xcf, 0x65, 0x73, 0x90, 0xd0, 0x75, 0x56, 0xfa, 0xcc, 0xe4, 0x3e, 0x9c, 0x41, 0x81, 0x62,
		0xb1, 0xd3, 0x28, 0xbd, 0x6c, 0xed, 0x60, 0x28, 0x27, 0xee, 0xf2, 0xa1, 0xb4, 0x2c, 0x6c, 0xbb,
		0x42, 0xd7, 0x1d, 0x62, 0xc0, 0x33, 0x7d, 0xf9, 0xe4, 0x5c, 0xe2, 0x41, 0xa4, 0x1c, 0x98, 0xa1,
		0x87, 0x95, 0xad, 0x61, 0x56, 0x96, 0x40, 0x08, 0x6b, 0xe2, 0x4b, 0x95, 0x7b, 0x1b, 0xd8, 0x64,
		0xb3, 0xee, 0x9d, 0x79, 0x69, 0xea, 0x5d, 0xcf, 0x01, 0x91, 0xea, 0x3f, 0x70, 0x29, 0xdc, 0xe0,
		0x08, 0x20, 0xbf, 0x46, 0x90, 0xa8, 0xfc, 0x29, 0x14, 0xd1, 0x0d, 0x20, 0x79, 0xd2, 0x2c, 0xe9,
		0x52, 0xa6, 0x8c, 0xbd, 0xa3, 0x3e, 0x88, 0x2d, 0xb8, 0x4e, 0xf2, 0x74, 0x50, 0xcc, 0x12, 0xde,
		0xd3, 0x5a, 0xa4, 0x7b, 0xa2, 0x8d, 0x91, 0x68, 0x12, 0x0c, 0x9c, 0xb9, 0x6d, 0x26, 0x66, 0x60,
		0xc3, 0x6d, 0xd0, 0x11, 0x33, 0x05, 0x1d, 0xa8, 0xb6, 0x51, 0xe6, 0xe0, 0x58, 0x61, 0x74, 0x37,
		0xcc, 0x3a, 0x4d, 0x6a, 0x0a, 0x09, 0x71, 0xe3, 0x7e, 0xa5, 0x3b, 0xe9
	},
	{ /* region 3, $1F9508 */
		0x73, 0x59, 0xf3, 0x09, 0xa0, 0x11, 0xe1, 0x11, 0x10, 0x55, 0x18, 0x0d, 0xe8, 0x29, 0x2d, 0x04,
		0x85, 0x39, 0x88, 0xbe, 0x8b, 0xcb, 0xd9, 0x0b, 0x32, 0x36, 0x94, 0xac, 0x74, 0xc3, 0x3b, 0x5d,
		0x2a, 0x83, 0x46, 0xb3, 0x3a, 0xac, 0xd8, 0x55, 0x68, 0x21, 0x57, 0xab, 0x6e, 0xd1, 0xd0, 0xfc,
		0xe2, 0xbe, 0x63, 0xd0, 0x6b, 0x79, 0x23, 0x40, 0x58, 0xd4, 0xe7, 0x73, 0x22, 0x67, 0x7f, 0x88,
		0x05, 0xbd, 0xdf, 0x7a, 0x65, 0x41, 0x90, 0x3a, 0x52, 0x83, 0x28, 0xae, 0xe9, 0x8e, 0x65, 0x82,
		0x0e, 0xdf, 0x98, 0x88, 0xe1, 0x86, 0x21, 0x3e, 0x1a, 0x87, 0x6d, 0x62, 0x7a, 0xf6, 0xaf, 0x2c,
		0xd5, 0xc5, 0x10, 0x2d, 0xa9, 0xda, 0x93, 0xa1, 0x9b, 0xc7, 0x35, 0xd4, 0x15, 0x78, 0x18, 0xd5,
		0x75, 0x6a, 0xd7, 0xdb, 0x12, 0x2a, 0x6a, 0xc8, 0x36, 0x53, 0x57, 0xa6, 0xf0, 0x13, 0x67, 0x43,
		0x79, 0xf0, 0x0e, 0x49, 0xb1, 0xec, 0xcd, 0xa4, 0x8a, 0x61, 0x06, 0xb9, 0xea, 0x53, 0xf2, 0x47,
		0x7d, 0xd6, 0xf8, 0x9d, 0x2e, 0xaa, 0x27, 0x35, 0x61, 0xce, 0x9b, 0x63, 0xbc, 0x07, 0x51, 0x5a,
		0xc2, 0x0d, 0x39, 0x42, 0xd2, 0x5e, 0x21, 0x20, 0x10, 0xa0, 0xe5, 0x08, 0xf7, 0x3d, 0x28, 0x04,
		0x99, 0x93, 0x97, 0xaf, 0xf9, 0x12, 0xc0, 0x01, 0x2d, 0xea, 0xf3, 0x98, 0x0b, 0x46, 0xc2, 0x26,
		0x93, 0x10, 0x69, 0x1d, 0x71, 0x8e, 0x33, 0x00, 0x5e, 0x80, 0x2f, 0x47, 0x0a, 0xcc, 0x94, 0x16,
		0xe7, 0x37, 0x45, 0xd0, 0x61, 0x79, 0x32, 0x86, 0x08, 0x2a, 0x5b, 0x55, 0xfe, 0xee, 0x52, 0x38,
		0xaa, 0x18, 0xe9, 0x39, 0x1a, 0x1e, 0xb8, 0x26, 0x6b, 0x3d, 0x4b, 0xa9
	},
	{ /* region 4, $1CA7B8 */
		0x06, 0x01, 0xf3, 0x39, 0xa0, 0x11, 0xf0, 0x11, 0x10, 0x6f, 0x32, 0x8b, 0xfd, 0x89, 0x29, 0xa0,
		0x4a, 0x62, 0xed, 0xa1, 0x2d, 0xa4, 0x49, 0xf2, 0x10, 0x3c, 0x77, 0xa3, 0x84, 0x8d, 0xfa, 0xd1,
		0xc6, 0x57, 0xe2, 0x78, 0xef, 0xe9, 0xb6, 0xa1, 0x5a, 0xbd, 0x3f, 0x02, 0x0b, 0x28, 0xd6, 0x76,
		0xfc, 0x5b, 0x19, 0x9f, 0x21, 0x66, 0x4c, 0x2d, 0x45, 0x99, 0xde, 0xab, 0x46, 0xbd, 0xe9, 0x84,
		0xc4, 0xdc, 0xc7, 0x30, 0x70, 0xdd, 0x64, 0xea, 0xbc, 0x6b, 0xd3, 0xe6, 0x45, 0x3f, 0x07, 0x7e,
		0x50, 0xef, 0xb2, 0x84, 0x33, 0x3c, 0xcc, 0x3f, 0x39, 0x5b, 0xf5, 0x6d, 0x71, 0xc5, 0xdd, 0xf5,
		0xf9, 0xd0, 0xf7, 0x9c, 0xe6, 0xc7, 0xad, 0x1b, 0x29, 0xb9, 0x90, 0x08, 0x75, 0xc4, 0xc3, 0xef,
		0xa8, 0xfc, 0xab, 0x55, 0x7c, 0x21, 0x57, 0x97, 0x87, 0x4a, 0xcb, 0x0c, 0x56, 0x0a, 0x4f, 0xcb,
		0x52, 0x33, 0x87, 0x31, 0xf3, 0x43, 0x5b, 0x41, 0x90, 0xf8, 0xc0, 0xdd, 0x5a, 0xa4, 0x26, 0x2a,
		0x60, 0xa5, 0x6d, 0xda, 0xf2, 0x6a, 0xf0, 0xb3, 0xda, 0x25, 0x33, 0x87, 0x22, 0xe4, 0xac, 0xd3,
		0x96, 0xe0, 0x99, 0x3e, 0xfb, 0x14, 0x45, 0x17, 0x25, 0x56, 0xbe, 0xef, 0x8f, 0x8e, 0x3d, 0x1e,
		0xc7, 0x99, 0xa2, 0xa1, 0x50, 0xfe, 0xdf, 0xd4, 0xa1, 0x87, 0xf4, 0xd5, 0xde, 0xa6, 0x8c, 0x6d,
		0x6c, 0xde, 0x47, 0xbe, 0x59, 0x8f, 0xd4, 0x97, 0xc3, 0xf4, 0xda, 0xbb, 0xa6, 0x73, 0xa9, 0xcb,
		0xf2, 0x01, 0xb9, 0x90, 0x8f, 0xed, 0x60, 0x64, 0x40, 0x1c, 0xb6, 0xc9, 0xa5, 0x7c, 0x17, 0x52,
		0x6f, 0xdc, 0x6d, 0x08, 0x2a, 0x1a, 0xe6, 0x68, 0x3f, 0xd4, 0x42, 0x69
	},
	{ /* region 5, $1A19FA */
		0x7f, 0x41, 0xf3, 0x39, 0xa0, 0x11, 0xf1, 0x11, 0x10, 0xa2, 0x4c, 0x23, 0x13, 0xe9, 0x25, 0x3d,
		0x0f, 0x72, 0x3a, 0x9d, 0xb5, 0x96, 0xd1, 0xda, 0x07, 0x29, 0x41, 0x9a, 0xad, 0x70, 0xba, 0x46,
		0x63, 0x2b, 0x7f, 0x3d, 0xbe, 0x40, 0xad, 0xd4, 0x4c, 0x73, 0x27, 0x58, 0xa7, 0x65, 0xdc, 0xd6,
		0xfd, 0xde, 0xb5, 0x6e, 0xd6, 0x6c, 0x75, 0x1a, 0x32, 0x45, 0xd5, 0xe3, 0x6a, 0x14, 0x6d, 0x80,
		0x84, 0x15, 0xaf, 0xcc, 0x7b, 0x61, 0x51, 0x82, 0x40, 0x53, 0x7f, 0x38, 0xa0, 0xd6, 0x8f, 0x61,
		0x79, 0x19, 0xe5, 0x99, 0x84, 0xd8, 0x78, 0x27, 0x3f, 0x16, 0x97, 0x78, 0x4f, 0x7b, 0x0c, 0xa6,
		0x37, 0xdb, 0xc6, 0x0c, 0x24, 0xb4, 0xc7, 0x94, 0x9d, 0x92, 0xd2, 0x3b, 0xd5, 0x11, 0x6f, 0x0a,
		0xdb, 0x76, 0x66, 0xe7, 0xcd, 0x18, 0x2b, 0x66, 0xd8, 0x41, 0x40, 0x58, 0xa2, 0x01, 0x1e, 0x6d,
		0x44, 0x75, 0xe7, 0x19, 0x4f, 0xb2, 0xe8, 0xc4, 0x96, 0x77, 0x62, 0x02, 0xc9, 0xdc, 0x59, 0xf3,
		0x43, 0x8d, 0xc8, 0xfe, 0x9e, 0x2a, 0xba, 0x32, 0x3b, 0x62, 0xe3, 0x92, 0x6e, 0xc2, 0x08, 0x4d,
		0x51, 0xcd, 0xf9, 0x3a, 0x3e, 0xc9, 0x50, 0x27, 0x21, 0x25, 0x97, 0xd7, 0x0e, 0xf8, 0x39, 0x38,
		0xf5, 0x86, 0x94, 0x93, 0xbf, 0xeb, 0x18, 0xa8, 0xfc, 0x24, 0xf5, 0xf9, 0x99, 0x20, 0x3d, 0xcd,
		0x2c, 0x94, 0x25, 0x79, 0x28, 0x77, 0x8f, 0x2f, 0x10, 0x69, 0x86, 0x30, 0x43, 0x01, 0xd7, 0x9a,
		0x17, 0xe3, 0x47, 0x37, 0xbd, 0x62, 0x75, 0x42, 0x78, 0xf4, 0x2b, 0x57, 0x4c, 0x0a, 0xdb, 0x53,
		0x4d, 0xa1, 0x0a, 0xd6, 0x3a, 0x16, 0x15, 0xaa, 0x2c, 0x6c, 0x39, 0x42
	},
	{ /* region 6, $2937EA */
		0x12, 0x09, 0xf3, 0x29, 0xa0, 0x11, 0xf0, 0x11, 0x10, 0xd5, 0x66, 0xa1, 0x28, 0x4a, 0x21, 0xc0,
		0xd3, 0x9b, 0x86, 0x80, 0x57, 0x6f, 0x41, 0xc2, 0xe4, 0x2f, 0x0b, 0x91, 0xbd, 0x3a, 0x7a, 0xba,
		0x00, 0xe5, 0x35, 0x02, 0x74, 0x7d, 0x8b, 0x21, 0x57, 0x10, 0x0f, 0xae, 0x44, 0xbb, 0xe2, 0x37,
		0x18, 0x7b, 0x52, 0x3d, 0x8c, 0x59, 0x9e, 0x20, 0x1f, 0x0a, 0xcc, 0x1c, 0x8e, 0x6a, 0xd7, 0x95,
		0x2b, 0x34, 0xb0, 0x82, 0x6d, 0xfd, 0x25, 0x33, 0xaa, 0x3b, 0x2b, 0x70, 0x15, 0x87, 0x31, 0x5d,
		0xbb, 0x29, 0x19, 0x95, 0xd5, 0x8e, 0x24, 0x28, 0x5e, 0xd0, 0x20, 0x83, 0x46, 0x4a, 0x21, 0x70,
		0x5b, 0xcd, 0xae, 0x7b, 0x61, 0xa1, 0xfa, 0xf4, 0x2b, 0x84, 0x15, 0x6e, 0x36, 0x5d, 0x1b, 0x24,
		0x0f, 0x09, 0x3a, 0x61, 0x38, 0x0f, 0x18, 0x35, 0x11, 0x38, 0xb4, 0xbd, 0xee, 0xf7, 0xec, 0x0f,
		0x1d, 0xb7, 0x48, 0x01, 0xaa, 0x09, 0x8f, 0x61, 0xb5, 0x0f, 0x1d, 0x26, 0x39, 0x2e, 0x8c, 0xd6,
		0x26, 0x5c, 0x3d, 0x23, 0x63, 0xe9, 0x6b, 0x97, 0xb4, 0x9f, 0x7b, 0xb6, 0xba, 0xa0, 0x7c, 0xc6,
		0x25, 0xa1, 0x73, 0x36, 0x67, 0x7f, 0x74, 0x1e, 0x1d, 0xda, 0x70, 0xbf, 0xa5, 0x63, 0x35, 0x39,
		0x24, 0x8c, 0x9f, 0x85, 0x16, 0xd8, 0x50, 0x95, 0x71, 0xc0, 0xf6, 0x1e, 0x6d, 0x80, 0xed, 0x15,
		0xeb, 0x63, 0xe9, 0x1b, 0xf6, 0x78, 0x31, 0xc6, 0x5c, 0xdd, 0x19, 0xbd, 0xdf, 0xa7, 0xec, 0x50,
		0x22, 0xad, 0xbb, 0xf6, 0xeb, 0xd6, 0xa3, 0x20, 0xc9, 0xe6, 0x9f, 0xcb, 0xf2, 0x97, 0xb9, 0x54,
		0x12, 0x66, 0xa6, 0xbe, 0x4a, 0x12, 0x43, 0xec, 0x00, 0xea, 0x49, 0x02
	},
	{ /* region 7, $255E8C */
		0xa4, 0x49, 0xf3, 0x29, 0xa0, 0x11, 0xf1, 0x11, 0x10, 0xef, 0x80, 0x20, 0x3d, 0xaa, 0x36, 0x5d,
		0x98, 0xc4, 0xd2, 0x63, 0xdf, 0x61, 0xb0, 0xc3, 0xc2, 0x35, 0xd4, 0x88, 0xe6, 0x1d, 0x3a, 0x2f,
		0x9c, 0xb9, 0xd1, 0xc6, 0x43, 0xba, 0x69, 0x6d, 0x49, 0xac, 0xdd, 0x05, 0xe0, 0xf8, 0xe8, 0x97,
		0x19, 0x18, 0x08, 0x0c, 0x42, 0x46, 0xc7, 0x0d, 0x25, 0xce, 0xc3, 0x54, 0xb2, 0xd9, 0x42, 0x91,
		0xea, 0x53, 0x98, 0x38, 0x78, 0x81, 0x12, 0xca, 0x15, 0x23, 0xbd, 0xc1, 0x70, 0x1f, 0xd2, 0x40,
		0xfd, 0x39, 0x33, 0xaa, 0x27, 0x2b, 0xe8, 0x10, 0x7d, 0xa4, 0xa8, 0x8e, 0x3d, 0x00, 0x4f, 0x3a,
		0x7f, 0xd8, 0x96, 0xea, 0x9e, 0x8e, 0x15, 0x6e, 0x9f, 0x76, 0x57, 0xba, 0x7d, 0xc2, 0xdf, 0x57,
		0x42, 0x82, 0xf4, 0xda, 0x89, 0x06, 0x05, 0x04, 0x62, 0x2f, 0x29, 0x23, 0x54, 0xd5, 0xbb, 0x97,
		0xf5, 0xf9, 0xc1, 0xcf, 0xec, 0x5f, 0x1d, 0xfd, 0xbb, 0xa6, 0xd7, 0x4a, 0xa8, 0x66, 0xbf, 0xb9,
		0x09, 0x44, 0xb1, 0x60, 0x28, 0xa9, 0x35, 0x16, 0x15, 0xf5, 0x13, 0xc1, 0x07, 0x7e, 0xd7, 0x40,
		0xdf, 0x8e, 0xd3, 0x32, 0xa9, 0x35, 0x98, 0x15, 0x32, 0xa9, 0x49, 0xc0, 0x24, 0xb4, 0x4a, 0x53,
		0x6b, 0x79, 0xaa, 0x77, 0x6c, 0xc5, 0x88, 0x69, 0xe5, 0x5d, 0xde, 0x42, 0x28, 0xf9, 0xb7, 0x5c,
		0xab, 0x19, 0xc7, 0xbc, 0xc5, 0x60, 0xeb, 0x5e, 0xa8, 0x52, 0xc4, 0x32, 0x7c, 0x35, 0x02, 0x06,
		0x46, 0x77, 0x30, 0xb6, 0x33, 0x4b, 0xb8, 0xfd, 0x02, 0xd8, 0x14, 0x40, 0x99, 0x25, 0x7e, 0x55,
		0xd6, 0x44, 0x43, 0x8d, 0x73, 0x0e, 0x71, 0x48, 0xd3, 0x82, 0x40, 0xda
	}
};

UINT32 olds_prot_addr(UINT16 addr)
{
	switch (addr & 0xff)
	{
		case 0x0:
		case 0x5:
		case 0xa: return 0x402a00 + ((addr >> 8) << 2);
		case 0x2:
		case 0x8: return 0x402e00 + ((addr >> 8) << 2);
		case 0x1: return 0x40307e;
		case 0x3: return 0x403090;
		case 0x4: return 0x40309a;
		case 0x6: return 0x4030a4;
		case 0x7: return 0x403000;
		case 0x9: return 0x40306e;
	}

	return 0;
}

UINT32 olds_read_reg(UINT16 addr)
{
	UINT32 protaddr = (olds_prot_addr(addr) - 0x400000) / 2;
	return sharedprotram[protaddr] << 16 | sharedprotram[protaddr + 1];
}

void olds_write_reg( UINT16 addr, UINT32 val )
{
	sharedprotram[((olds_prot_addr(addr) - 0x400000) / 2) + 0] = val >> 16;
	sharedprotram[((olds_prot_addr(addr) - 0x400000) / 2) + 1] = val & 0xffff;
}

void IGS028_do_dma(UINT16 src, UINT16 dst, UINT16 size, UINT16 mode)
{
	UINT16 param = mode >> 8;
	UINT16 *PROTROM = (UINT16*)memory_region(REGION_USER1);

/*	logerror ("mode: %2.2x, src: %4.4x, dst: %4.4x, size: %4.4x, data: %4.4x\n", (mode &0xf), src, dst, size, mode); */

	mode &= 0x0f;

	switch (mode)
	{
		case 0x00: 
		/* This mode copies code later on in the game! Encrypted somehow?
		 src:2fc8, dst: 045a, size: 025e, mode: 0000
		 jumps from 12beb4 in unprotected set
		 jumps from 1313e0 in protected set
		*/
		case 0x01: /* swap bytes and nibbles */
		case 0x02: /* ^= encryption */
		case 0x05: /* copy */
		case 0x06: /* += encryption (correct?) */
		{
			UINT8 extraoffset = param & 0xff;
			UINT8 *dectable = (UINT8 *)(PROTROM + (0x100 / 2));

			INT32 x = 0;
			for (x = 0; x < size; x++)
			{
				UINT16 dat2 = PROTROM[src + x];

				int taboff = ((x*2)+extraoffset) & 0xff; /* must allow for overflow in instances of odd offsets */
				unsigned short extraxor = ((dectable[taboff + 0]) << 0) | (dectable[taboff + 1] << 8);

				if (mode==0) dat2 = 0x4e75; /* hack */
				if (mode==1) dat2  = ((dat2 & 0xf000) >> 12) | ((dat2 & 0x0f00) >> 4) | ((dat2 & 0x00f0) << 4) | ((dat2 & 0x000f) << 12);
				if (mode==2) dat2 ^= extraxor;
			/*	if (mode==5) dat2  = dat2; */
				if (mode==6) dat2 += extraxor;

				if (mode==2 || mode==6) dat2 = (dat2<<8)|(dat2>>8);

				sharedprotram[dst + x] = (dat2 << 8) | (dat2 >> 8);
			}
		}
		break;

	/*	default: */
	/*		logerror ("DMA mode unknown!!!\nsrc:%4.4x, dst: %4.4x, size: %4.4x, mode: %4.4x\n", src, dst, size, mode); */
	}
}

void olds_protection_calculate_hold(int y, int z) /* calculated in routine $12dbc2 in olds */
{
	unsigned short old = olds_prot_hold;

	olds_prot_hold = ((old << 1) | (old >> 15));

	olds_prot_hold ^= 0x2bad;
	olds_prot_hold ^= BIT(z, y);
	olds_prot_hold ^= BIT( old,  7) <<  0;
	olds_prot_hold ^= BIT(~old, 13) <<  4;
	olds_prot_hold ^= BIT( old,  3) << 11;

	olds_prot_hold ^= (olds_prot_hilo & ~0x0408) << 1; /* $81790c */
}

void olds_protection_calculate_hilo(void) /* calculated in routine $12dbc2 in olds */
{
	UINT8 source;

	olds_prot_hilo_select++;
	if (olds_prot_hilo_select > 0xeb) {
		olds_prot_hilo_select = 0;
	}

	source = olds_source_data[readinputport(4)][olds_prot_hilo_select];

	if (olds_prot_hilo_select & 1)    /* $8178fa */
	{
		olds_prot_hilo = (olds_prot_hilo & 0x00ff) | (source << 8);     /* $8178d8 */
	}
	else
	{
		olds_prot_hilo = (olds_prot_hilo & 0xff00) | (source << 0);     /* $8178d8 */
	}
}

WRITE16_HANDLER(olds_w )
{
	if (offset == 0)
	{
		olds_cmd = data;
	}
	else
	{
		switch (olds_cmd)
		{
			case 0x00:
				olds_reg = data;
			break;

			case 0x02:
				olds_bs = ((data & 0x03) << 6) | ((data & 0x04) << 3) | ((data & 0x08) << 1);
			break;

			case 0x03:
			{
				UINT16 cmd = sharedprotram[0x3026 / 2];

			/*  logerror ("command: %x\n", cmd); */

				switch (cmd)
				{
					case 0x12:
					{
						UINT16 mode = sharedprotram[0x303e / 2];  /* ? */
						UINT16 src  = sharedprotram[0x306a / 2] >> 1; /* ? */
						UINT16 dst  = sharedprotram[0x3084 / 2] & 0x1fff;
						UINT16 size = sharedprotram[0x30a2 / 2] & 0x1fff;

						IGS028_do_dma(src, dst, size, mode);
					}
					break;

					case 0x64: /* incomplete? */
					{
					        UINT16 p1 = sharedprotram[0x3050 / 2];
					        UINT16 p2 = sharedprotram[0x3082 / 2];
					        UINT16 p3 = sharedprotram[0x3054 / 2];
					        UINT16 p4 = sharedprotram[0x3088 / 2];

					        if (p2  == 0x02)
					                olds_write_reg(p1, olds_read_reg(p1) + 0x10000);

					        switch (p4)
					        {
					                case 0xd:
					                        olds_write_reg(p1,olds_read_reg(p3));
					                        break;
					                case 0x0:
					                        olds_write_reg(p3,(olds_read_reg(p2))^(olds_read_reg(p1)));
					                        break;
					                case 0xe:
					                        olds_write_reg(p3,olds_read_reg(p3)+0x10000);
					                        break;
					                case 0x2:
					                        olds_write_reg(p1,(olds_read_reg(p2))+(olds_read_reg(p3)));
					                        break;
					                case 0x6:
					                        olds_write_reg(p3,(olds_read_reg(p2))&(olds_read_reg(p1)));
					                        break;
					                case 0x1:
					                        olds_write_reg(p2,olds_read_reg(p1)+0x10000);
					                        break;
					                case 0x7:
					                        olds_write_reg(p3,olds_read_reg(p1));
					                        break;
					                default:
					                        break;
					        }
					}
					break;

				/*  default: */
				/*      logerror ("unemulated command!\n"); */
				}

				olds_cmd3 = ((data >> 4) + 1) & 0x3;
			}
			break;

			case 0x04:
				olds_ptr = data;
			break;

			case 0x20:
			case 0x21:
			case 0x22:
			case 0x23:
			case 0x24:
			case 0x25:
			case 0x26:
			case 0x27:
				olds_ptr++;
				olds_protection_calculate_hold(olds_cmd & 0x0f, data & 0xff);
			break;

		/*	default: */
		/*		logerror ("unemulated write mode!\n"); */
		}
	}
}

READ16_HANDLER(olds_r )
{
	if (offset)
	{
		switch (olds_cmd)
		{
			case 0x01:
				return olds_reg & 0x7f;

			case 0x02:
				return olds_bs | 0x80;

			case 0x03:
				return olds_cmd3;

			case 0x05:
			{
				switch (olds_ptr)
				{
					case 1: return 0x3f00 | readinputport(4);

					case 2:
						return 0x3f00 | 0x00;

					case 3:
						return 0x3f00 | 0x90;

					case 4:
						return 0x3f00 | 0x00;

					case 5:
					default: /* >= 5 */
						return 0x3f00 | BITSWAP8(olds_prot_hold, 5,2,9,7,10,13,12,15);    /* $817906 */
				}
			}

			case 0x40:
				olds_protection_calculate_hilo();
				return 0; /* unused? */
		}
	}

	return 0;
}


DRIVER_INIT(olds)
{
	pgm_basic_init();

	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0xdcb400, 0xdcb403, 0, 0, olds_r);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0xdcb400, 0xdcb403, 0, 0, olds_w);

	olds_prot_hold = 0;
	olds_prot_hilo = 0;
	olds_prot_hilo_select = 0;

	olds_cmd = 0;
	olds_reg = 0;
	olds_ptr = 0;
	olds_bs = 0;
	olds_cmd3 = 0;

}

int ddp3internal_slot = 0;
UINT32 ddp3slots[0xff];
INT16 thrust;

static WRITE16_HANDLER( ddp3_asic_w )
{

	if (offset == 0)
	{
		value0 = data;
		return;
	}
	else if (offset == 1)
	{
		UINT16 realkey;
		if ((data >> 8) == 0xff)
			valuekey = 0xff00;
		realkey = valuekey >> 8;
		realkey |= valuekey;
		{
			valuekey += 0x0100;
			valuekey &= 0xff00;
			if (valuekey == 0xff00)
				valuekey =  0x0100;
		}
		data ^= realkey;
		value1 = data;
		value0 ^= realkey;

		ddp3lastcommand = value1 & 0xff;

		/* typical frame (ddp3) (all 3 games use only these commands? for the most part of levels espgal just issues 8e)
            vbl
            145f28 command 67
            145f70 command e5
            145f28 command 67
            145f70 command e5
            1460c6 command 40
            145ec0 command 8e
        */

		switch (ddp3lastcommand)
		{
			default:
				valueresponse = 0x880000;
				break;

			case 0x40:
				valueresponse = 0x880000;
				ddp3slots[(value0>>10)&0x1F] = (ddp3slots[(value0>>5)&0x1F]+ddp3slots[(value0>>0)&0x1F])&0xffffff;
				
				break;

			case 0x67:
				valueresponse = 0x880000;
				ddp3internal_slot = (value0 & 0xff00)>>8;
				ddp3slots[ddp3internal_slot] = (value0 & 0x00ff) << 16;
				break;

			case 0xe5:
				valueresponse = 0x880000;
				ddp3slots[ddp3internal_slot] |= (value0 & 0xffff);
				if (value0 > 0xf000) thrust = -value0;
				break;

			case 0x8e:
				valueresponse = ddp3slots[value0 & 0xff];
				break;

			case 0x99: /* reset? */
			valuekey = 0x100;
				valueresponse = 0x880000;
				break;

		}
	}
	else if (offset==2)
	{

	}

}

static READ16_HANDLER( ddp3_asic_r )
{

	if (offset == 0)
	{
		UINT16 d = valueresponse & 0xffff;
		UINT16 realkey = valuekey >> 8;
		realkey |= valuekey;
		d ^= realkey;


		return d;

	}
	else if (offset == 1)
	{
		UINT16 d = valueresponse >> 16;
		UINT16 realkey = valuekey >> 8;
		realkey |= valuekey;
		d ^= realkey;


		return d;

	}
	return 0xffff;
}

static READ16_HANDLER( ddp3_ram_mirror_r )
{
	return 0x0000;
}

void install_asic27a_ddp3(void)
{
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM,  0x500000, 0x500005, 0, 0, ddp3_asic_r);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500005, 0, 0, ddp3_asic_w);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM,  0x880000, 0x89ffff, 0, 0, ddp3_ram_mirror_r);
}

void install_asic27a_ket(void)
{
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM,  0x400000, 0x400005, 0, 0, ddp3_asic_r);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x400000, 0x400005, 0, 0, ddp3_asic_w);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM,  0x880000, 0x89ffff, 0, 0, ddp3_ram_mirror_r);
}

void install_asic27a_espgal(void)
{
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM,  0x400000, 0x400005, 0, 0, ddp3_asic_r);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x400000, 0x400005, 0, 0, ddp3_asic_w);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM,  0x880000, 0x89ffff, 0, 0, ddp3_ram_mirror_r);
}

static void pgm_basic_init_nobank(void)
{
	expand_32x32x5bpp();
	expand_colourdata();
	pgm_register_state();
}

static DRIVER_INIT( ddp3 )
{
	pgm_basic_init_nobank();
	pgm_py2k2_decrypt(); /* yes, it's the same as photo y2k2 */
	install_asic27a_ddp3();
}

static DRIVER_INIT( ddp3blk )
{
	UINT16 *rom = (UINT16 *)memory_region(REGION_CPU1);
	pgm_basic_init_nobank();
	pgm_py2k2_decrypt(); /* yes, it's the same as photo y2k2 */
	install_asic27a_ddp3();
	
	rom[0x13C33A/2] = 0x4e71;
	rom[0x13C33C/2] = 0x4e71;
	rom[0x13C348/2] = 0x4e71;
	rom[0x13C34A/2] = 0x4e71;
}

static DRIVER_INIT( ket )
{
	pgm_basic_init_nobank();
	pgm_ket_decrypt();
	install_asic27a_ket();
}

static DRIVER_INIT( espgal )
{
	pgm_basic_init_nobank();
	pgm_espgal_decrypt();
	install_asic27a_espgal();
}

/* Puzzli 2 / Puzzli 2 Super */
INT32 puzzli_54_trigger;
static int stage;
static int tableoffs;
static int tableoffs2;
static int entries_left;
static int currentcolumn;
static int currentrow;
static int num_entries;
static int full_entry;
static int prev_tablloc;
static int numbercolumns;
static int depth;
UINT16 row_bitmask;
static int hackcount;
static int hackcount2;
static int hack_47_value;
static int hack_31_table_offset;
static int hack_31_table_offset2;
static int p2_31_retcounter;
static int simregion;
static int num_mask_bits;
static int columns;
static int desired_mask;
static int leveldata;
static int rows;
static int realrow;
static int pc;
UINT8 coverage[256];
static int command_31_write_type;
UINT16 level_structure[8][10];
static int puzzli2_take_leveldata_value(UINT8 datvalue);

static int count_bits(UINT16 value)
{
	int count = 0;
	int i = 0;
	for (i=0;i<16;i++)
	{
		int bit = (value >> i) & 1;

		if (bit) count++;
	}

	return count;
}

static int get_position_of_bit(UINT16 value, int bit_wanted)
{
	int count = 0;
	int i=0;
	for (i=0;i<16;i++)
	{
		int bit = (value >> i) & 1;

		if (bit) count++;

		if (count==(bit_wanted+1))
			return i;
	}

	return -1;
}

/* should be correct, note each value only appears once */
UINT8 puzzli2_level_decode[256] = {
	0x32, 0x3e, 0xb2, 0x37, 0x31, 0x22, 0xd6, 0x0d, 0x35, 0x5c, 0x8d, 0x3c, 0x7a, 0x5f, 0xd7, 0xac,
    0x53, 0xff, 0xeb, 0x44, 0xe8, 0x11, 0x69, 0x77, 0xd9, 0x34, 0x36, 0x45, 0xa6, 0xe9, 0x1c, 0xc6,
	0x3b, 0xbd, 0xad, 0x2e, 0x18, 0xdf, 0xa1, 0xab, 0xdd, 0x52, 0x57, 0xc2, 0xe5, 0x0a, 0x00, 0x6d,
	0x67, 0x64, 0x15, 0x70, 0xb6, 0x39, 0x27, 0x78, 0x82, 0xd2, 0x71, 0xb9, 0x13, 0xf5, 0x93, 0x92, 
	0xfa, 0xe7, 0x5e, 0xb0, 0xf6, 0xaf, 0x95, 0x8a, 0x7c, 0x73, 0xf9, 0x63, 0x86, 0xcb, 0x1a, 0x56,
    0xf1, 0x3a, 0xae, 0x61, 0x01, 0x29, 0x97, 0x23, 0x8e, 0x5d, 0x9a, 0x65, 0x74, 0x21, 0x20, 0x40,
    0xd3, 0x05, 0xa2, 0xe1, 0xbc, 0x9e, 0x1e, 0x10, 0x14, 0x0c, 0x88, 0x9c, 0xec, 0x38, 0xb5, 0x9d,
    0x2d, 0xf7, 0x17, 0x0e, 0x84, 0xc7, 0x7d, 0xce, 0x94, 0x16, 0x48, 0xa8, 0x81, 0x6e, 0x7b, 0xd8, 
    0xa7, 0x7f, 0x42, 0xe6, 0xa0, 0x2a, 0xef, 0xee, 0x24, 0xba, 0xb8, 0x7e, 0xc9, 0x2b, 0x90, 0xcc,
    0x5b, 0xd1, 0xf3, 0xe2, 0x6f, 0xed, 0x9f, 0xf0, 0x4b, 0x54, 0x8c, 0x08, 0xf8, 0x51, 0x68, 0xc8,
    0x03, 0x0b, 0xbb, 0xc1, 0xe3, 0x4d, 0x04, 0xc5, 0x8f, 0x09, 0x0f, 0xbf, 0x62, 0x49, 0x76, 0x59, 
    0x1d, 0x80, 0xde, 0x60, 0x07, 0xe0, 0x1b, 0x66, 0xa5, 0xbe, 0xcd, 0x87, 0xdc, 0xc3, 0x6b, 0x4e,
    0xd0, 0xfd, 0xd4, 0x3f, 0x98, 0x96, 0x2f, 0x4c, 0xb3, 0xea, 0x2c, 0x75, 0xe4, 0xc0, 0x6c, 0x6a,
    0x9b, 0xb7, 0x43, 0x8b, 0x41, 0x47, 0x02, 0xdb, 0x99, 0x3d, 0xa3, 0x79, 0x50, 0x4f, 0xb4, 0x55,
    0x5a, 0x25, 0xf4, 0xca, 0x58, 0x30, 0xc4, 0x12, 0xa9, 0x46, 0xda, 0x91, 0xa4, 0xaa, 0xfc, 0x85,
    0xfb, 0x89, 0x06, 0xcf, 0xfe, 0x33, 0xd5, 0x28, 0x1f, 0x19, 0x4a, 0xb1, 0x83, 0xf2, 0x72, 0x26,
};


static int puzzli2_take_leveldata_value(UINT8 datvalue)
{
  int num_mask_bits;
  int desired_mask;
  int realrow;
  
	if (stage==-1)
	{
		tableoffs = 0;
		tableoffs2 = 0;
		entries_left = 0;
		currentcolumn = 0;
		currentrow = 0;
		num_entries = 0;
		full_entry = 0;
		prev_tablloc = 0;
		numbercolumns = 0;
		depth = 0;
		row_bitmask = 0;

		logerror("%02x <- table offset\n", datvalue);
		tableoffs = datvalue;
		tableoffs2 = 0;
		stage = 0;
	}
	else
	{
	
		UINT8 rawvalue = datvalue;
		UINT8 tableloc = (tableoffs+tableoffs2)&0xff;
		rawvalue ^= puzzli2_level_decode[tableloc];

		tableoffs2++;
		tableoffs2&=0xf;

		if (stage==0)
		{
			stage = 1;

			depth = (rawvalue & 0xf0);
			numbercolumns = (rawvalue & 0x0f);
			numbercolumns++;

			logerror("%02x <- Sizes (level depth %01x) (number of columns %01x)", rawvalue, depth>>4, numbercolumns);


			if ((depth != 0x80) && (depth != 0x70) && (depth != 0x50))
				/* fatalerror calls not supported in 78 disable for now */
			
				/*fatalerror("depth isn't 0x5, 0x7 or 0x8"); */

			if ((numbercolumns != 0x6) && (numbercolumns != 0x7) && (numbercolumns != 0x8))
				/*fatalerror("number of columns specified isn't 6,7, or 8"); */

			logerror("\n");

		}
		else if (stage==1)
		{
			logerror("%02x <- Number of Entries for this Column (and upper mask) (column is %d) (xor table location is %02x) ", rawvalue, currentcolumn, tableloc);
			stage = 2;
			entries_left = (rawvalue >> 4);
			row_bitmask = (rawvalue & 0x0f)<<8;
			
			full_entry = rawvalue;
			prev_tablloc = tableloc;

			num_entries = entries_left;

			if (num_entries == 0x00)
			{
				logerror("0 entries for this column?");
			}

			logerror("\n");

					
		}
		else if (stage==2)
		{	
			logerror("%02x <- Mask value equal to number of entries (xor table location is %02x)", rawvalue, tableloc);
			stage = 3;

			row_bitmask |= rawvalue;

			num_mask_bits = count_bits(row_bitmask);

			if (num_mask_bits != num_entries)
				logerror(" error - number of mask bits != number of entries - ");

			
			if (entries_left == 0)
			{
				stage = 1;
				currentcolumn++;
				currentrow = 0;
				row_bitmask = 0;

				coverage[tableloc] = 1;
				if (rawvalue!=0)
				{
					logerror(" invalid mask after 00 length?");

				}
				coverage[prev_tablloc] = 1;
				if (full_entry!=0)
				{
					logerror(" previous value wasn't 0x00");
				}

				if (currentcolumn==numbercolumns)
				{
					return 1;
				}
	
			}
			else
			{
				if (num_entries> 0xa)
				{
					logerror(" more than 10 entries?");
				}
				else
				{

					coverage[tableloc] = 1;

					desired_mask = 0;

					if (num_entries==0x00) desired_mask = 0x00;
					if (num_entries==0x01) desired_mask = 0x01;
					if (num_entries==0x02) desired_mask = 0x03;
					if (num_entries==0x03) desired_mask = 0x07;
					if (num_entries==0x04) desired_mask = 0x0f;
					if (num_entries==0x05) desired_mask = 0x1f;
					if (num_entries==0x06) desired_mask = 0x3f;
					if (num_entries==0x07) desired_mask = 0x7f;
					if (num_entries==0x08) desired_mask = 0xff;
					if (num_entries==0x09) desired_mask = 0xff;
					if (num_entries==0x0a) desired_mask = 0xff;

					if (rawvalue!=desired_mask)
					{
						logerror(" possible wrong mask?");
					}


				}

			}

			logerror("\n");

		}
		else if (stage==3)
		{
			UINT16 object_value;

			if (rawvalue<=0x10) 
			{
				int fishtype = rawvalue;
				logerror("%02x <- fish type %d", rawvalue, fishtype);
				object_value = 0x0100 + fishtype; 
				
			}
			else if (rawvalue<=0x21)
			{
				int fishtype = rawvalue - 0x11;
				logerror("%02x <- fish in bubble %d", rawvalue, fishtype);
				object_value = 0x0120 + fishtype; 
				
			}
			else if (rawvalue<=0x32) 
			{
				int fishtype = rawvalue - 0x22;
				logerror("%02x <- fish in egg %d", rawvalue, fishtype);
				object_value = 0x0140 + fishtype; 
				

			}
			else if (rawvalue<=0x43) 
			{
				int fishtype = rawvalue - 0x33;
				logerror("%02x <- fish on hook %d", rawvalue, fishtype);
				object_value = 0x0180 + fishtype; 

			}
			
			else if (rawvalue==0xd0) {object_value = 0x0200; logerror("%02x <- generic bubbles", rawvalue);}

			else if (rawvalue==0xe0) {object_value = 0x8000; logerror("%02x <- solid middle", rawvalue);}
			else if (rawvalue==0xe1) {object_value = 0x8020; logerror("%02x <- solid top slant down", rawvalue);}
			else if (rawvalue==0xe2) {object_value = 0x8040; logerror("%02x <- solid top slant up", rawvalue);} 
			else if (rawvalue==0xe3) {object_value = 0x8060; logerror("%02x <- solid bottom slant up", rawvalue);}
			else if (rawvalue==0xe4) {object_value = 0x8080; logerror("%02x <- solid bottom slant down", rawvalue);} 


			else                     {object_value = 0xffff; logerror("%02x <- unknown object", rawvalue);}

			logerror("  (xor table location is %02x)\n",tableloc);

			if (object_value==0xffff)
			{
				object_value = 0x110;
				usrintf_showmessage("unknown object type %02x\n", rawvalue); 
			}

			realrow = get_position_of_bit(row_bitmask, currentrow);

			if (realrow != -1)
				level_structure[currentcolumn][realrow] = object_value;

			currentrow++;

			entries_left--;
			if (entries_left == 0)
			{
				stage = 1;
				currentcolumn++;
				currentrow = 0;
				row_bitmask = 0;

				if (currentcolumn==numbercolumns)
				{
					return 1;
				}

			}
		}
				
	}

	return 0;
}


static WRITE16_HANDLER( puzzli2_asic_w )
{
	int columns = 0;
	int rows = 0;
  
	if (offset == 0)
	{
		value0 = data;
		return;
	}
	else if (offset == 1)
	{
		UINT16 realkey;
		if ((data >> 8) == 0xff)
			valuekey = 0xff00;
		realkey = valuekey >> 8;
		realkey |= valuekey;
		{
			valuekey += 0x0100;
			valuekey &= 0xff00;
			if (valuekey == 0xff00)
				valuekey =  0x0100;
		}
		data ^= realkey;
		value1 = data;
		value0 ^= realkey;

		ddp3lastcommand = value1 & 0xff;

	switch (ddp3lastcommand)
	{

		case 0x31:
		{

			if (command_31_write_type==2)
			{
				logerror("%08x: %02x %04x | ",pc, ddp3lastcommand, value0);


				if (hackcount2==0)
				{
					puzzli2_take_leveldata_value(value0&0xff);

					hack_31_table_offset = value0 & 0xff;
					hack_31_table_offset2 = 0;
					hackcount2++;
					valueresponse = 0x00d20000;

				}
				else 
				{
					int end = puzzli2_take_leveldata_value(value0&0xff);

					if (!end)
					{

						valueresponse = 0x00d20000;

						hackcount2++;
						hack_31_table_offset2++;
					}
					else
					{
						hackcount2=0;
	
						valueresponse = 0x00630000 | numbercolumns;
				
					}
				}


			}
			else
			{
				logerror("%08x: %02x %04x (for z80 address?)\n ",pc, ddp3lastcommand, value0);

				valueresponse = 0x00d20000 | p2_31_retcounter;
				p2_31_retcounter++;
			}

		}
		break;
	

		case 0x13:
		{
			/* logerror below causes compile errors so disable for now */
			/*logerror("%08x: %02x %04x (READ LEVEL DATA) | ",pc, ddp3lastcommand, value0); */

			UINT16* leveldata = &level_structure[0][0];
			if (hackcount==0)
			{
				valueresponse = 0x002d0000 | ((depth>>4)+1); 
				logerror("level depth returning %08x\n", valueresponse );
			}
			else if (hackcount<((10*numbercolumns)+1))
			{
				valueresponse = 0x002d0000 | leveldata[hackcount-1];
				logerror("level data returning %08x\n", valueresponse );
			}
			else
			{
				hackcount=0;
				valueresponse = 0x00740054;
				logerror("END returning %08x\n", valueresponse );

			}

			hackcount++;

		}
		break;


		case 0x38: 
			logerror("%08x: %02x %04x (RESET)\n",pc, ddp3lastcommand, value0);
			simregion = readinputport(4);
			valueresponse = 0x780000 | simregion<<8;
			valuekey = 0x100;
			puzzli_54_trigger = 0;
			
		break;

		case 0x47:
			logerror("%08x: %02x %04x (GFX OFF PART 1)\n",pc, ddp3lastcommand, value0);

			hack_47_value = value0;

			if (value0 & 0xf0f0) logerror("unhandled 0x47 bits %04x\n", value0);

			valueresponse = 0x00740047;

		break;

		case 0x52:
			logerror("%08x: %02x %04x (GFX OFF PART 2)\n",pc, ddp3lastcommand, value0);

			if (value0 & 0xfff0) logerror("unhandled 0x52 bits %04x\n", value0);

			if (value0==0x0000)
			{
				int val = ((hack_47_value & 0x0f00)>>8) * 0x19;
				valueresponse = 0x00740000 | (val & 0xffff);
			}
			else
			{

				int val = ((hack_47_value & 0x0f00)>>8) * 0x19;
				val +=((hack_47_value & 0x000f)>>0) * 0x05;
				val += value0 & 0x000f;
				valueresponse = 0x00740000 | (val & 0xffff);

			}


		break;



		case 0x61:
			logerror("%08x: %02x %04x\n",pc, ddp3lastcommand, value0);
			
			command_31_write_type = 1;

			valueresponse = 0x36<<16;
			p2_31_retcounter = 0xc;
		break;

		case 0x41:
			logerror("%08x: %02x %04x (UNK)\n",pc, ddp3lastcommand, value0);

			command_31_write_type = 0;

			valueresponse = 0x740061;
		break;

		case 0x54:
			logerror("%08x: %02x %04x\n",pc, ddp3lastcommand, value0);
			
			command_31_write_type = 2;
			stage = -1;
			puzzli_54_trigger = 1;
			hackcount2 = 0;
			hackcount = 0;
			valueresponse = 0x36<<16;
			
			/*
			int columns;
			int rows;
			*/
			for (columns=0;columns<8;columns++)
				for (rows=0;rows<10;rows++)
					level_structure[columns][rows] = 0x0000;
		break;

		case 0x63:
			logerror("%08x: %02x %04x (Z80 ADDR PART 1)\n",pc, ddp3lastcommand, value0);

			if (!strcmp(Machine->gamedrv->name,"puzzli2"))
			{
				if (value0==0x0000)
				{
					valueresponse = 0x001694a8;
				}
				else if (value0==0x0001)
				{
					valueresponse = 0x0016cfae;
				}
				else if (value0==0x0002)
				{
					valueresponse = 0x0016ebf2;
				}
				else if (value0==0x0003)
				{
					valueresponse = 0x0016faa8;
				}
				else if (value0==0x0004)
				{
					valueresponse = 0x00174416;
				}
				else
				{
					logerror("unk case x63\n");
					valueresponse = 0x00600000;

				}
			}
			else
			{
				if (value0==0x0000)
				{
					valueresponse = 0x19027a;
				}
				else if (value0==0x0001)
				{
					valueresponse = 0x193D80;
				}
				else if (value0==0x0002)
				{
					valueresponse = 0x1959c4;
				}
				else if (value0==0x0003)
				{
					valueresponse = 0x19687a;
				}
				else if (value0==0x0004)
				{
					valueresponse = 0x19b1e8;
				}
				else
				{
					logerror("unk case x63\n");
					valueresponse = 0x00600000;
				}
			}
		break;

		case 0x67:
			logerror("%08x: %02x %04x (Z80 ADDR PART 2)\n",pc, ddp3lastcommand, value0);

			if (!strcmp(Machine->gamedrv->name,"puzzli2"))
			{
				if ( (value0==0x0000) || (value0==0x0001) || (value0==0x0002) || (value0==0x0003) )
				{
					valueresponse = 0x00166178;
				}
				else if ( value0==0x0004 )
				{
					valueresponse = 0x00166e72;
				}
				else
				{
					logerror("unk case x67\n");
					valueresponse = 0x00400000;
				}
			}
			else
			{
				if ((value0==0x0000) || (value0==0x0001) || (value0==0x0002) ||  (value0==0x0003))
				{
					valueresponse = 0x18cf4a;
				}
				else if ( value0==0x0004 )
				{
					valueresponse = 0x0018dc44;
				}
				else
				{
					logerror("unk case x67\n");
					valueresponse = 0x00600000;
				}
			}
		break;

		default:
			logerror("%08x: %02x %04x\n",pc, ddp3lastcommand, value0);

			valueresponse = 0x74<<16;
		break;
	}
 }
	else if (offset==2)
	{

	}
}

static READ16_HANDLER( puzzli2_ram_mirror_r )
{
	if (offset == 4)
		return simregion;

	return 0x0000;
}

void install_asic27a_puzzli2(void)
{
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500005, 0, 0, ddp3_asic_r);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500005, 0, 0, puzzli2_asic_w);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x4f0000, 0x4f003f, 0, 0, puzzli2_ram_mirror_r);
}

DRIVER_INIT(puzzli2)
{
	data16_t *mem16 = (data16_t *)memory_region(REGION_CPU1);
	pgm_basic_init();
	pgm_puzzli2_decrypt();
    install_asic27a_puzzli2();
	
	hackcount = 0;
	hackcount2 = 0;
	hack_47_value = 0;
	hack_31_table_offset = 0;
	hack_31_table_offset = 0;
	
    /* use old IRQ4 disable patch as Puzzli 2 will lock into service mode if enabled */
    mem16[0x100070/2]=0x0012;
	mem16[0x100072/2]=0x5D78;

}

/* photo y2k 2 */

UINT16 py2k2_sprite_pos;
UINT16 py2k2_sprite_base;
UINT16 py2k2_prev_base;
UINT16 extra_ram[0x100];
	
static UINT32 py2k2_sprite_offset(UINT16 base, UINT16 pos)
{
	UINT16 ret = 0;
	UINT16 offset = (base * 16) + (pos & 0xf);

	switch (base & ~0x3f)
	{
		case 0x000: ret = BITSWAP16(offset ^ 0x0030, 15, 14, 13, 12, 11, 10, 0, 2, 3, 9, 5, 4, 8, 7, 6, 1); break;
		case 0x040: ret = BITSWAP16(offset ^ 0x03c0, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 1, 2, 0, 5, 3, 4); break;
		case 0x080: ret = BITSWAP16(offset ^ 0x0000, 15, 14, 13, 12, 11, 10, 0, 3, 4, 6, 8, 7, 5, 9, 2, 1); break;
		case 0x0c0: ret = BITSWAP16(offset ^ 0x0001, 15, 14, 13, 12, 11, 10, 6, 5, 4, 3, 2, 1, 9, 8, 7, 0); break;
		case 0x100: ret = BITSWAP16(offset ^ 0x0030, 15, 14, 13, 12, 11, 10, 0, 2, 3, 9, 5, 4, 8, 7, 6, 1); break;
		case 0x140: ret = BITSWAP16(offset ^ 0x01c0, 15, 14, 13, 12, 11, 10, 2, 8, 7, 6, 4, 3, 5, 9, 0, 1); break;
		case 0x180: ret = BITSWAP16(offset ^ 0x0141, 15, 14, 13, 12, 11, 10, 4, 8, 2, 6, 1, 7, 9, 5, 3, 0); break;
		case 0x1c0: ret = BITSWAP16(offset ^ 0x0090, 15, 14, 13, 12, 11, 10, 5, 3, 7, 2, 1, 4, 0, 9, 8, 6); break;
		case 0x200: ret = BITSWAP16(offset ^ 0x02a1, 15, 14, 13, 12, 11, 10, 9, 1, 7, 8, 5, 6, 2, 4, 3, 0); break;
		case 0x240: ret = BITSWAP16(offset ^ 0x0000, 15, 14, 13, 12, 11, 10, 3, 2, 1, 0, 9, 8, 7, 6, 5, 4); break;
		case 0x280: ret = BITSWAP16(offset ^ 0x02a1, 15, 14, 13, 12, 11, 10, 9, 1, 7, 8, 5, 6, 2, 4, 3, 0); break;
		case 0x2c0: ret = BITSWAP16(offset ^ 0x0000, 15, 14, 13, 12, 11, 10, 0, 3, 4, 6, 8, 7, 5, 9, 2, 1); break;
		case 0x300: ret = BITSWAP16(offset ^ 0x03c0, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 1, 2, 0, 5, 3, 4); break;
		case 0x340: ret = BITSWAP16(offset ^ 0x0030, 15, 14, 13, 12, 11, 10, 0, 2, 3, 9, 5, 4, 8, 7, 6, 1); break;
		case 0x380: ret = BITSWAP16(offset ^ 0x0001, 15, 14, 13, 12, 11, 10, 6, 5, 4, 3, 2, 1, 9, 8, 7, 0); break;
		case 0x3c0: ret = BITSWAP16(offset ^ 0x0090, 15, 14, 13, 12, 11, 10, 5, 3, 7, 2, 1, 4, 0, 9, 8, 6); break;
		case 0x400: ret = BITSWAP16(offset ^ 0x02a1, 15, 14, 13, 12, 11, 10, 9, 1, 7, 8, 5, 6, 2, 4, 3, 0); break;
		case 0x440: ret = BITSWAP16(offset ^ 0x03c0, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 1, 2, 0, 5, 3, 4); break;
		case 0x480: ret = BITSWAP16(offset ^ 0x0141, 15, 14, 13, 12, 11, 10, 4, 8, 2, 6, 1, 7, 9, 5, 3, 0); break;
		case 0x4c0: ret = BITSWAP16(offset ^ 0x01c0, 15, 14, 13, 12, 11, 10, 2, 8, 7, 6, 4, 3, 5, 9, 0, 1); break;
		case 0x500: ret = BITSWAP16(offset ^ 0x0141, 15, 14, 13, 12, 11, 10, 4, 8, 2, 6, 1, 7, 9, 5, 3, 0); break;
		case 0x540: ret = BITSWAP16(offset ^ 0x0030, 15, 14, 13, 12, 11, 10, 0, 2, 3, 9, 5, 4, 8, 7, 6, 1); break;
		case 0x580: ret = BITSWAP16(offset ^ 0x03c0, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 1, 2, 0, 5, 3, 4); break;
		case 0x5c0: ret = BITSWAP16(offset ^ 0x0090, 15, 14, 13, 12, 11, 10, 5, 3, 7, 2, 1, 4, 0, 9, 8, 6); break;
		case 0x600: ret = BITSWAP16(offset ^ 0x0000, 15, 14, 13, 12, 11, 10, 0, 3, 4, 6, 8, 7, 5, 9, 2, 1); break;
		case 0x640: ret = BITSWAP16(offset ^ 0x0000, 15, 14, 13, 12, 11, 10, 6, 7, 8, 9, 0, 1, 2, 3, 4, 5); break;
	}

	if (offset >= 0xce80/2 && offset <= 0xceff/2) ret -= 0x0100;
	if (offset >= 0xcf00/2 && offset <= 0xcf7f/2) ret += 0x0100;

	return ret;
}

static WRITE16_HANDLER( py2k2_asic_w )
{
	if (offset == 0)
	{
		value0 = data;
		return;
	}
	else if (offset == 1)
	{
		UINT16 realkey;
		if ((data >> 8) == 0xff)
			valuekey = 0xff00;
		realkey = valuekey >> 8;
		realkey |= valuekey;
		{
			valuekey += 0x0100;
			valuekey &= 0xff00;
			if (valuekey == 0xff00)
				valuekey =  0x0100;
		}
		data ^= realkey;
		value1 = data;
		value0 ^= realkey;

		ddp3lastcommand = value1 & 0xff;
		
	switch (ddp3lastcommand)
	{
		case 0x30:
			valueresponse = py2k2_sprite_offset(py2k2_sprite_base, py2k2_sprite_pos++);
		break;
		case 0x32:
			py2k2_sprite_base = value0;
			py2k2_sprite_pos = 0;
			valueresponse = py2k2_sprite_offset(py2k2_sprite_base, py2k2_sprite_pos++);
		break;
		case 0xba:
			valueresponse = py2k2_prev_base;
			py2k2_prev_base = value0;
		break;
		case 0x99:
			py2k2_prev_base = value0;
			simregion = readinputport(4);
			valuekey = 0x100;
			valueresponse = 0x00880000 | simregion<<8;
		break;
		case 0xc0:
			printf("%06x command %02x | %04x\n", pc, ddp3lastcommand, value0);
			valueresponse = 0x880000;
			break;
		case 0xc3:
			valueresponse = 0x904000 + ((extra_ram[0xc0] + (value0 * 0x40)) * 4);
		break;
		case 0xd0:
			valueresponse = 0xa01000 + (value0 * 0x20);
		break;
		case 0xdc:
			valueresponse = 0xa00800 + (value0 * 0x40);
		break;
		case 0xe0:
			valueresponse = 0xa00000 + ((value0 & 0x1f) * 0x40);
		break;
		case 0xcb: /* Background layer 'x' select (pgm3in1, same as kov) */
			valueresponse = 0x880000;
		break;
		case 0xcc: /* Background layer offset (pgm3in1, same as kov) */
		{
			int y = value0;
			if (y & 0x400) y = -(0x400 - (y & 0x3ff));
			valueresponse = 0x900000 + ((extra_ram[0xcb] + (y * 0x40)) * 4);
		}
		break;
		case 0x33:
		case 0x34:
		case 0x35:
		case 0x37:
		case 0x38:
		default:
			printf("%06x command %02x | %04x\n", pc, ddp3lastcommand, value0);
			valueresponse = 0x880000;
			break;
	}

  }
	else if (offset==2)
	{

	}
}


void install_asic27a_py2k2(void)
{
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500005, 0, 0, ddp3_asic_r);
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500005, 0, 0, py2k2_asic_w);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x4f0000, 0x4f003f, 0, 0, puzzli2_ram_mirror_r);
}

DRIVER_INIT(py2k2)
{
	pgm_basic_init();
	pgm_py2k2_decrypt();
    install_asic27a_py2k2();
	
    py2k2_sprite_pos = 0;
	py2k2_sprite_base = 0;
	py2k2_prev_base = 0;

}

/*** IGS027A ARM protection, type 2 (55857F): DoDonPachi II **************

  As in current MAME (pgmprot_igs027a_type2.cpp). An ARM7 with a 16KB
  internal ROM (one per region) runs the protection; it decrypts its
  external ROM with a table it uploads at 0x50000000, and talks to the
  68000 through 64KB of shared RAM (0xd00000 for the 68000) and a latch
  (0xd10000): a 68000 write to the latch raises the ARM's FIRQ, the
  ARM's read of the latch clears it. The game region comes from the
  internal ROM.

****************************************************************************/

#define PGM_ARM_CPU		2	/* cpu number of the ARM7 */

static data32_t *pgm_arm7_shareram;	/* 0x48000000 (ARM) / 0xd00000 (68000) */
static data32_t *pgm_arm_ram;		/* 0x18000000 */
static data32_t pgm_arm_xor_table[0x100];
static data32_t pgm_arm_xor_ram[0x100];	/* 0x50000000 */
static data32_t pgm_kov2_latchdata_68k_w;
static data32_t pgm_kov2_latchdata_arm_w;

static READ32_HANDLER( arm7_latch_arm_r )
{
	cpunum_set_input_line(PGM_ARM_CPU, ARM7_FIRQ_LINE, CLEAR_LINE);
	return pgm_kov2_latchdata_68k_w;
}

static WRITE32_HANDLER( arm7_latch_arm_w )
{
	COMBINE_DATA(&pgm_kov2_latchdata_arm_w);
}

static READ32_HANDLER( arm7_shareram_r )
{
	return pgm_arm7_shareram[offset];
}

static WRITE32_HANDLER( arm7_shareram_w )
{
	COMBINE_DATA(&pgm_arm7_shareram[offset]);
}

static READ16_HANDLER( arm7_latch_68k_r )
{
	return pgm_kov2_latchdata_arm_w;
}

static WRITE16_HANDLER( arm7_latch_68k_w )
{
	data32_t latch = pgm_kov2_latchdata_68k_w;
	data16_t lo = latch;
	COMBINE_DATA(&lo);
	pgm_kov2_latchdata_68k_w = ( latch & 0xffff0000 ) | lo;
	cpunum_set_input_line(PGM_ARM_CPU, ARM7_FIRQ_LINE, ASSERT_LINE);
}

/* the shared RAM seen as 16-bit words: word n is half n & 1 of dword n >> 1 */
static READ16_HANDLER( arm7_ram_r )
{
	return pgm_arm7_shareram[offset >> 1] >> ( ( offset & 1 ) * 16 );
}

static WRITE16_HANDLER( arm7_ram_w )
{
	int shift = ( offset & 1 ) * 16;
	data16_t word = pgm_arm7_shareram[offset >> 1] >> shift;
	COMBINE_DATA(&word);
	pgm_arm7_shareram[offset >> 1] = ( pgm_arm7_shareram[offset >> 1] & ~( 0xffff << shift ) ) | ( (data32_t)word << shift );
}

static READ32_HANDLER( pgm_arm_external_rom_r )
{
	return ( (data32_t *)memory_region(REGION_USER1) )[offset] ^ pgm_arm_xor_table[offset & 0xff];
}

static READ32_HANDLER( pgm_arm_xor_r )
{
	return pgm_arm_xor_ram[offset];
}

/* byte writes to the low byte of each dword (umask 0x000000ff in current MAME) */
static WRITE32_HANDLER( pgm_arm_xor_w )
{
	COMBINE_DATA(&pgm_arm_xor_ram[offset]);
	if( !( mem_mask & 0x000000ff ) )
	{
		data32_t b = data & 0xff;
		pgm_arm_xor_table[offset] = ( b << 24 ) | ( b << 8 );
	}
}

static ADDRESS_MAP_START( pgm_arm_type2_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x00003fff) AM_READWRITE(MRA32_ROM, MWA32_ROM)	/* internal ROM */
	AM_RANGE(0x08000000, 0x083fffff) AM_READ(pgm_arm_external_rom_r)	/* external ROM (encrypted) */
	AM_RANGE(0x10000000, 0x100003ff) AM_READWRITE(MRA32_RAM, MWA32_RAM)
	AM_RANGE(0x18000000, 0x1800ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm_arm_ram)
	AM_RANGE(0x38000000, 0x38000003) AM_READWRITE(arm7_latch_arm_r, arm7_latch_arm_w)	/* 68000 latch */
	AM_RANGE(0x48000000, 0x4800ffff) AM_READWRITE(arm7_shareram_r, arm7_shareram_w)	/* shared with the 68000 */
	AM_RANGE(0x50000000, 0x500003ff) AM_READWRITE(pgm_arm_xor_r, pgm_arm_xor_w)	/* decryption table for the external ROM */
ADDRESS_MAP_END

static MACHINE_INIT( pgm_arm_type2 )
{
	machine_init_pgm();
	pgm_kov2_latchdata_68k_w = 0;
	pgm_kov2_latchdata_arm_w = 0;
	memset(pgm_arm_xor_table, 0, sizeof(pgm_arm_xor_table));
	memset(pgm_arm_xor_ram, 0, sizeof(pgm_arm_xor_ram));
}

static void pgm_arm_type2_init(void)
{
	pgm_arm7_shareram = auto_malloc(0x10000);
	memset(pgm_arm7_shareram, 0, 0x10000);

	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0xd00000, 0xd0ffff, 0, 0, arm7_ram_r);		/* ARM7 shared RAM */
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0xd00000, 0xd0ffff, 0, 0, arm7_ram_w);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0xd10000, 0xd10001, 0, 0, arm7_latch_68k_r);	/* ARM7 latch */
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0xd10000, 0xd10001, 0, 0, arm7_latch_68k_w);

	state_save_register_UINT32("pgm_arm", 0, "shareram", pgm_arm7_shareram, 0x10000 / 4);
	state_save_register_UINT32("pgm_arm", 0, "xor_table", pgm_arm_xor_table, 0x100);
	state_save_register_UINT32("pgm_arm", 0, "xor_ram", pgm_arm_xor_ram, 0x100);
	state_save_register_UINT32("pgm_arm", 0, "latch_68k_w", &pgm_kov2_latchdata_68k_w, 1);
	state_save_register_UINT32("pgm_arm", 0, "latch_arm_w", &pgm_kov2_latchdata_arm_w, 1);
}

/* the ARM waits for an interrupt here: nothing else can get it out of the loop */
static READ32_HANDLER( ddp2_speedup_r )
{
	data32_t data = pgm_arm_ram[0x300c/4];

	if( activecpu_get_pc() == 0x080109b4 )
	{
		UINT32 r4 = activecpu_get_reg(1 + 4) + 0xe;	/* ARM7 R4 */
		if( r4 == 0x18002f9e )
		{
			data32_t data2 = pgm_arm_ram[0x2f9c/4] & 0xffff0000;
			if( data == 0 && data2 == 0 )
				cpu_spinuntil_int();
		}
	}
	return data;
}

static READ16_HANDLER( ddp2_main_speedup_r )
{
	data16_t data = pgm_mainram[0x0ee54/2];
	int n_pc = activecpu_get_pc();

	if( n_pc == 0x149dce || n_pc == 0x149cfe )
		cpu_spinuntil_int();
	return data;
}

static DRIVER_INIT( ddp2 )
{
	pgm_basic_init();
	pgm_ddp2_decrypt();
	pgm_arm_type2_init();

	memory_install_read32_handler(PGM_ARM_CPU, ADDRESS_SPACE_PROGRAM, 0x1800300c, 0x1800300f, 0, 0, ddp2_speedup_r);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x80ee54, 0x80ee55, 0, 0, ddp2_main_speedup_r);
}

static MACHINE_DRIVER_START( pgm_arm_type2 )
	MDRV_IMPORT_FROM(pgm)

	/* protection CPU: IGS027A (55857F), an ARM7 with internal ROM */
	MDRV_CPU_ADD_TAG("arm7", ARM7, 20000000)
	MDRV_CPU_PROGRAM_MAP(pgm_arm_type2_map, 0)

	MDRV_INTERLEAVE(100)
	MDRV_MACHINE_INIT(pgm_arm_type2)
MACHINE_DRIVER_END

/* the ARM with a 22 MHz crystal (Martial Masters, Dragon World 2001 / Pretty Chance) */
static MACHINE_DRIVER_START( pgm_arm_type2_22m )
	MDRV_IMPORT_FROM(pgm_arm_type2)
	MDRV_CPU_REPLACE("arm7", ARM7, 22000000)
MACHINE_DRIVER_END

/* the other games on the same hardware (current MAME: init_kov2 ... init_dwpc101j) */
static DRIVER_INIT( kov2 )
{
	pgm_basic_init();
	pgm_kov2_decrypt();
	pgm_arm_type2_init();
}

static DRIVER_INIT( kov2p )
{
	pgm_basic_init();
	pgm_kov2p_decrypt();
	pgm_arm_type2_init();
}

static DRIVER_INIT( martmast )
{
	pgm_basic_init();
	pgm_mm_decrypt();
	pgm_arm_type2_init();
}

static DRIVER_INIT( dw2001 )
{
	pgm_basic_init();
	pgm_mm_decrypt();	/* the same encryption as Martial Masters */
	pgm_arm_type2_init();
}

static DRIVER_INIT( dwpc )
{
	pgm_basic_init();
	pgm_dwpc_decrypt();
	pgm_arm_type2_init();
	/* only the Japanese internal ROM is dumped: patched to boot the Chinese version (as current MAME) */
	memory_region(REGION_CPU3)[0x3c8] = 0x01;
}

static DRIVER_INIT( dwpc101j )
{
	pgm_basic_init();
	pgm_mm_decrypt();
	pgm_arm_type2_init();
}

/***************************************************************************

  IGS027A (55857G) ARM7 protection, "type 3": Demon Front, The Gladiator,
  S.V.G., The Killing Blade Plus, Happy 6-in-1

  As in current MAME (pgmprot_igs027a_type3.cpp). The games run mostly on
  the ARM; the 68000 parses the display lists and feeds the inputs. The
  external ROM is decrypted once at init. Two banks of shared RAM: the
  ARM selects the bank it sees (0x40000018), the 68000 sees the other one
  (0x500000). A 68000 write to 0x5c0000 pulses the ARM's FIRQ; the latch
  is at 0x5c0300 (68000) / 0x48000000 (ARM).

  The execute-only area of the internal ROMs is not dumped: Demon Front
  bypasses the internal ROM entirely, The Gladiator / S.V.G. / Happy 6
  get replacement code with the same function (current MAME's), The
  Killing Blade Plus has a complete dump.

****************************************************************************/

#define PGM_SVG_BANK_SIZE	0x10000		/* bytes seen through each window */

static data32_t *pgm_svg_shareram[2];
static data32_t pgm_svg_ram_sel;
static data32_t pgm_svg_latchdata_68k_w;
static data32_t pgm_svg_latchdata_arm_w;
static data32_t *pgm_arm_ram2;			/* 0x10000000 */
static UINT32 pgm_arm_user1_mask;

/* the internal / external ROMs are stored little endian: patch them a word at a time */
static void pgm_prot_patch16(int region, int address, data16_t data)
{
	UINT8 *rom = memory_region(region);
	rom[address] = data & 0xff;
	rom[address + 1] = data >> 8;
}

static WRITE32_HANDLER( svg_arm7_ram_sel_w )
{
	pgm_svg_ram_sel = data & 1;
}

static READ32_HANDLER( svg_arm7_shareram_r )
{
	return pgm_svg_shareram[pgm_svg_ram_sel & 1][offset];
}

static WRITE32_HANDLER( svg_arm7_shareram_w )
{
	COMBINE_DATA(&pgm_svg_shareram[pgm_svg_ram_sel & 1][offset]);
}

/* the 68000 sees the bank the ARM doesn't: word n is half n & 1 of dword n >> 1 */
static READ16_HANDLER( svg_m68k_ram_r )
{
	data32_t *ram = pgm_svg_shareram[( pgm_svg_ram_sel & 1 ) ^ 1];
	return ram[offset >> 1] >> ( ( offset & 1 ) * 16 );
}

static WRITE16_HANDLER( svg_m68k_ram_w )
{
	data32_t *ram = pgm_svg_shareram[( pgm_svg_ram_sel & 1 ) ^ 1];
	int shift = ( offset & 1 ) * 16;
	data16_t word = ram[offset >> 1] >> shift;
	COMBINE_DATA(&word);
	ram[offset >> 1] = ( ram[offset >> 1] & ~( 0xffff << shift ) ) | ( (data32_t)word << shift );
}

static READ16_HANDLER( svg_68k_nmi_r )
{
	return 0;
}

/* current MAME pulses the line for a minimum quantum: held until the ARM takes the FIRQ */
static WRITE16_HANDLER( svg_68k_nmi_w )
{
	cpunum_set_input_line(PGM_ARM_CPU, ARM7_FIRQ_LINE, HOLD_LINE);
}

static READ16_HANDLER( svg_latch_68k_r )
{
	return pgm_svg_latchdata_arm_w;
}

static WRITE16_HANDLER( svg_latch_68k_w )
{
	data32_t latch = pgm_svg_latchdata_68k_w;
	data16_t lo = latch;
	COMBINE_DATA(&lo);
	pgm_svg_latchdata_68k_w = ( latch & 0xffff0000 ) | lo;
}

static READ32_HANDLER( svg_latch_arm_r )
{
	return pgm_svg_latchdata_68k_w;
}

static WRITE32_HANDLER( svg_latch_arm_w )
{
	COMBINE_DATA(&pgm_svg_latchdata_arm_w);
}

static READ32_HANDLER( pgm_arm_type3_external_rom_r )
{
	return ( (data32_t *)memory_region(REGION_USER1) )[offset & pgm_arm_user1_mask];
}

static ADDRESS_MAP_START( pgm_arm_type3_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x00003fff) AM_READWRITE(MRA32_ROM, MWA32_ROM)	/* internal ROM */
	AM_RANGE(0x08000000, 0x087fffff) AM_READ(pgm_arm_type3_external_rom_r)	/* external ROM (decrypted at init) */
	AM_RANGE(0x10000000, 0x100003ff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm_arm_ram2)
	AM_RANGE(0x18000000, 0x1803ffff) AM_READWRITE(MRA32_RAM, MWA32_RAM) AM_BASE(&pgm_arm_ram)
	AM_RANGE(0x38000000, 0x3800ffff) AM_READWRITE(svg_arm7_shareram_r, svg_arm7_shareram_w)	/* shared with the 68000, banked */
	AM_RANGE(0x40000018, 0x4000001b) AM_WRITE(svg_arm7_ram_sel_w)			/* shared RAM bank */
	AM_RANGE(0x48000000, 0x48000003) AM_READWRITE(svg_latch_arm_r, svg_latch_arm_w)	/* 68000 latch */
	AM_RANGE(0x50000000, 0x500003ff) AM_READWRITE(MRA32_RAM, MWA32_RAM)
ADDRESS_MAP_END

/* the region normally comes from the undumped part of the internal ROM;
   the sets whose current MAME default isn't "Don't Change" get it patched in */
static const struct
{
	const char *name;
	int address;
	data16_t region;
} pgm_type3_region_hacks[] =
{
	{ "happy6",      0x3586, 0x0000 },	/* China */
	{ "happy6101",   0x3586, 0x0000 },	/* China */
	{ "happy6100hk", 0x3586, 0x0002 },	/* Hong Kong */
	{ "svgtw",       0x3a8e, 0x0001 },	/* Taiwan */
	{ "svghk",       0x3a8e, 0x0004 },	/* Hong Kong */
	{ 0 }
};

static MACHINE_INIT( pgm_arm_type3 )
{
	int i;

	for( i = 0; pgm_type3_region_hacks[i].name; i++ )
		if( !strcmp(Machine->gamedrv->name, pgm_type3_region_hacks[i].name) )
			pgm_prot_patch16(REGION_CPU3, pgm_type3_region_hacks[i].address, pgm_type3_region_hacks[i].region);

	machine_init_pgm();
}

static void pgm_arm_type3_init(void)
{
	pgm_svg_shareram[0] = auto_malloc(PGM_SVG_BANK_SIZE);
	pgm_svg_shareram[1] = auto_malloc(PGM_SVG_BANK_SIZE);
	memset(pgm_svg_shareram[0], 0, PGM_SVG_BANK_SIZE);
	memset(pgm_svg_shareram[1], 0, PGM_SVG_BANK_SIZE);
	pgm_svg_ram_sel = 0;
	pgm_svg_latchdata_68k_w = 0;
	pgm_svg_latchdata_arm_w = 0;
	pgm_arm_user1_mask = memory_region_length(REGION_USER1) / 4 - 1;

	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x50ffff, 0, 0, svg_m68k_ram_r);	/* ARM7 shared RAM */
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x50ffff, 0, 0, svg_m68k_ram_w);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x5c0000, 0x5c0001, 0, 0, svg_68k_nmi_r);	/* ARM7 FIRQ */
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x5c0000, 0x5c0001, 0, 0, svg_68k_nmi_w);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x5c0300, 0x5c0301, 0, 0, svg_latch_68k_r);	/* ARM7 latch */
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x5c0300, 0x5c0301, 0, 0, svg_latch_68k_w);

	state_save_register_UINT32("pgm_arm", 0, "svg_shareram0", pgm_svg_shareram[0], PGM_SVG_BANK_SIZE / 4);
	state_save_register_UINT32("pgm_arm", 0, "svg_shareram1", pgm_svg_shareram[1], PGM_SVG_BANK_SIZE / 4);
	state_save_register_UINT32("pgm_arm", 0, "svg_ram_sel", &pgm_svg_ram_sel, 1);
	state_save_register_UINT32("pgm_arm", 0, "latch_68k_w", &pgm_svg_latchdata_68k_w, 1);
	state_save_register_UINT32("pgm_arm", 0, "latch_arm_w", &pgm_svg_latchdata_arm_w, 1);
}

/* Demon Front: no internal ROM at all, jump straight to the external one */
static void pgm_create_dummy_internal_arm_region(int size)
{
	int i;

	for( i = 0; i < size; i += 4 )	/* bx r14 */
	{
		pgm_prot_patch16(REGION_CPU3, i, 0xff1e);
		pgm_prot_patch16(REGION_CPU3, i + 2, 0xe12f);
	}

	pgm_prot_patch16(REGION_CPU3, 0x0000, 0xd088);
	pgm_prot_patch16(REGION_CPU3, 0x0002, 0xe59f);
	pgm_prot_patch16(REGION_CPU3, 0x0004, 0x0680);
	pgm_prot_patch16(REGION_CPU3, 0x0006, 0xe3a0);
	pgm_prot_patch16(REGION_CPU3, 0x0008, 0xff10);
	pgm_prot_patch16(REGION_CPU3, 0x000a, 0xe12f);
	pgm_prot_patch16(REGION_CPU3, 0x0090, 0x0400);
	pgm_prot_patch16(REGION_CPU3, 0x0092, 0x1000);
}

/* replacement for the execute-only area (0x000-0x187) of The Gladiator /
   S.V.G. / Happy 6 internal ROMs: current MAME's code, see the comments there */
static const data16_t theglad_eo_startup[] =	/* at 0x30 */
{
	0x00D2,0xE3A0,0xF000,0xE121, 0x4001,0xE3A0,0x4B06,0xE284, 0x0CFA,0xE3A0,0xD804,0xE080,
	0x00D1,0xE3A0,0xF000,0xE121, 0x0CF6,0xE3A0,0xD804,0xE080, 0x00D7,0xE3A0,0xF000,0xE121,
	0x0CFF,0xE3A0,0xD804,0xE080, 0x00DB,0xE3A0,0xF000,0xE121, 0x4140,0xE1C4,0x0CFE,0xE3A0,
	0xD804,0xE080,0x00D3,0xE3A0, 0xF000,0xE121,0x4A01,0xE3A0, 0x0B01,0xE3A0,0xD804,0xE080,
	0x5A0F,0xE3A0,0x0008,0xE3A0, 0x8805,0xE080,0x0010,0xE3A0, 0x0000,0xE5C8,0x7805,0xE1A0,
	0x6A01,0xE3A0,0x0012,0xE3A0, 0x0A02,0xE280,0x6806,0xE080, 0x6000,0xE587,
	/* set the SR13 to something sensible */
	0x00D3,0xE3A0,0xF000,0xE121, 0x4001,0xE3A0,0x4B06,0xE284, 0x0CF2,0xE3A0,0xD804,0xE080,
	0x0013,0xE3A0,0xF000,0xE121,
	0x0028,0xEA00	/* jump to 0x184 */
};

static const data16_t theglad_eo_e8[] =		/* at 0xe8: based on killbldp */
{
	0xE004,0xE52D,0x00D3,0xE3A0, 0xF000,0xE121,0xE004,0xE49D, 0xFF1E,0xE12F,
	/* 0xfc */
	0xE004,0xE52D,0x0013,0xE3A0, 0xF000,0xE121,0xE004,0xE49D, 0xFF1E,0xE12F,
	/* 0x110: set up the stack again, soft reset with a RAM variable set to 0 */
	0x00D1,0xE3A0,0xF000,0xE121, 0xD0b8,0xE59F,0x00D3,0xE3A0, 0xF000,0xE121,0xD0b0,0xE59F,
	0x10b8,0xE59F,0x0000,0xE3A0, 0x0000,0xE581
};

static void pgm_create_dummy_internal_arm_region_theglad(int is_svg)
{
	int i, base;

	for( i = 0; i < 0x188; i += 4 )	/* b . */
	{
		pgm_prot_patch16(REGION_CPU3, i, 0xfffe);
		pgm_prot_patch16(REGION_CPU3, i + 2, 0xeaff);
	}

	/* FIQ vector: jump to the interrupt code in the external ROM */
	pgm_prot_patch16(REGION_CPU3, 0x1c, 0xf000);
	pgm_prot_patch16(REGION_CPU3, 0x1e, 0xe59f);
	pgm_prot_patch16(REGION_CPU3, 0x20, is_svg ? 0x0038 : 0x0010);
	pgm_prot_patch16(REGION_CPU3, 0x22, 0x0800);
	pgm_prot_patch16(REGION_CPU3, 0x24, is_svg ? 0x0038 : 0x0010);
	pgm_prot_patch16(REGION_CPU3, 0x26, 0x0800);

	base = 0x30;
	for( i = 0; i < sizeof(theglad_eo_startup) / sizeof(theglad_eo_startup[0]); i++, base += 2 )
		pgm_prot_patch16(REGION_CPU3, base, theglad_eo_startup[i]);

	/* reset vector: jump to the startup code */
	pgm_prot_patch16(REGION_CPU3, 0x00, 0x000a);
	pgm_prot_patch16(REGION_CPU3, 0x02, 0xea00);

	base = 0xe8;
	for( i = 0; i < sizeof(theglad_eo_e8) / sizeof(theglad_eo_e8[0]); i++, base += 2 )
		pgm_prot_patch16(REGION_CPU3, base, theglad_eo_e8[i]);

	if( !is_svg )	/* jump to the start of the external ROM */
	{
		pgm_prot_patch16(REGION_CPU3, base, 0xf302);
		pgm_prot_patch16(REGION_CPU3, base + 2, 0xe3a0);
	}
	else
	{
		pgm_prot_patch16(REGION_CPU3, base, 0xf0b0);
		pgm_prot_patch16(REGION_CPU3, base + 2, 0xe59f);
	}

	pgm_prot_patch16(REGION_CPU3, 0x150, 0xff1e);
	pgm_prot_patch16(REGION_CPU3, 0x152, 0xe12f);

	/* the non-EO area starts in the middle of a function: sets 0x10000038 to 1 */
	pgm_prot_patch16(REGION_CPU3, 0x184, 0x105c);
	pgm_prot_patch16(REGION_CPU3, 0x186, 0xe59f);
}

/* speedups: the ARM idles in these loops waiting for the 68000 */
static void pgm_arm_eat_cycles_at(UINT32 pc)
{
	if( activecpu_get_pc() == pc )
		activecpu_adjust_icount(-500);
}

static READ32_HANDLER( theglad_speedup_r )
{
	pgm_arm_eat_cycles_at(0x7c4);
	return pgm_arm_ram2[0x00c/4];
}

static READ32_HANDLER( happy6_speedup_r )
{
	pgm_arm_eat_cycles_at(0xa08);
	return pgm_arm_ram2[0x00c/4];
}

static READ32_HANDLER( killbldp_speedup_r )
{
	pgm_arm_eat_cycles_at(0x7d8);
	return pgm_arm_ram2[0x00c/4];
}

/* installed over the internal ROM */
static READ32_HANDLER( svg_speedup_r )
{
	pgm_arm_eat_cycles_at(0xb90);
	return ( (data32_t *)memory_region(REGION_CPU3) )[0xb90/4];
}

static READ32_HANDLER( svgpcb_speedup_r )
{
	pgm_arm_eat_cycles_at(0x9e0);
	return ( (data32_t *)memory_region(REGION_CPU3) )[0x9e0/4];
}

static READ32_HANDLER( dmnfrnt_speedup_r )
{
	pgm_arm_eat_cycles_at(0x8000fea);
	return pgm_arm_ram[0x444/4];
}

static READ16_HANDLER( dmnfrnt_main_speedup_r )
{
	data16_t data = pgm_mainram[0xa03c/2];
	int n_pc = activecpu_get_pc();

	if( n_pc == 0x10193a || n_pc == 0x1019a4 )
		cpu_spinuntil_int();
	return data;
}

static DRIVER_INIT( theglad )
{
	pgm_basic_init();
	pgm_theglad_decrypt();
	pgm_arm_type3_init();
	pgm_create_dummy_internal_arm_region_theglad(0);

	memory_install_read32_handler(PGM_ARM_CPU, ADDRESS_SPACE_PROGRAM, 0x1000000c, 0x1000000f, 0, 0, theglad_speedup_r);
}

/* we don't have the internal ROM of this version: patch the jump table of the external one instead */
static DRIVER_INIT( theglada )
{
	static const data16_t subroutine_addresses[] =
	{
		0x00FC, 0x00E8, 0x0110, 0x0150, 0x0194, 0x06C8, 0x071C, 0x0728,
		0x0734, 0x0740, 0x0784, 0x0794, 0x07FC, 0x0840, 0x086C, 0x0988,
		0x0A54, 0x0AA8, 0x0AD4, 0x0EB8, 0x0EF8, 0x0F2C, 0x0F3C, 0x0F78,
		0x0FA8, 0x0FD8, 0x1028, 0x1038, 0x1048, 0x1058, 0x1068, 0x1070,
		0x1090, 0x10B0, 0x10D4, 0x1100, 0x113C, 0x1198, 0x1234, 0x1258,
		0x127C, 0x12A8, 0x12E4, 0x1368, 0x142C, 0x0B10, 0x0B54, 0x0B74,
		0x0C08, 0x0C90, 0x0D18, 0x0D90, 0x1570, 0x1600, 0x1640, 0x1694,
		0x1730, 0x176C, 0x17AC, 0x17D8, 0x18C4, 0x18E0, 0x1904, 0x1930,
		0x19D8, 0x1A38, 0x1950, 0x1970, 0x1990, 0x19B8, 0x19C8, 0x1A9C,
		0x1AC4, 0x1AE8, 0x1B20, 0x1B48, 0x1B70, 0x1B8C, 0x1BB4, 0x1BD8,
		0x1BFC, 0x1C10, 0x1C24, 0x1CA0, 0x1D5C, 0x1D7C, 0x1D8C, 0x1DAC,
		0x1DCC, 0x1DE0, 0x1DF4, 0x1E1C, 0x1E2C, 0x1E60, 0x1E94, 0x1EA4,
		0x1ECC, 0x1ED8, 0x1EE4, 0x1F14, 0x1F44, 0x1FB4, 0x1FC4, 0x2040,
		0x20BC, 0x2140, 0x21C4, 0x2240, 0x22BC, 0x2340, 0x23C4, 0x23D0,
		0x2400, 0x2430, 0x244C, 0x245C, 0x246C, 0x2FCC, 0x3000, 0x3028,
		0x3050, 0x30A4, 0x30F8, 0x3120, 0x249C, 0x24C0, 0x27BC, 0x2B40,
		0x2BF4, 0x2CD8, 0x2E2C
	};
	int i;

	init_theglad();

	for( i = 0; i < sizeof(subroutine_addresses) / sizeof(subroutine_addresses[0]); i++ )
		pgm_prot_patch16(REGION_USER1, 0x82078 + i * 4, subroutine_addresses[i]);
}

static DRIVER_INIT( svg )
{
	pgm_basic_init();
	pgm_svg_decrypt();
	pgm_arm_type3_init();
	pgm_create_dummy_internal_arm_region_theglad(1);

	memory_install_read32_handler(PGM_ARM_CPU, ADDRESS_SPACE_PROGRAM, 0xb90, 0xb93, 0, 0, svg_speedup_r);
}

static DRIVER_INIT( svgpcb )
{
	pgm_basic_init();
	pgm_svgpcb_decrypt();
	pgm_arm_type3_init();
	pgm_create_dummy_internal_arm_region_theglad(0);

	memory_install_read32_handler(PGM_ARM_CPU, ADDRESS_SPACE_PROGRAM, 0x9e0, 0x9e3, 0, 0, svgpcb_speedup_r);
}

static DRIVER_INIT( killbldp )
{
	pgm_basic_init();
	pgm_killbldp_decrypt();
	pgm_arm_type3_init();

	memory_install_read32_handler(PGM_ARM_CPU, ADDRESS_SPACE_PROGRAM, 0x1000000c, 0x1000000f, 0, 0, killbldp_speedup_r);
}

static DRIVER_INIT( dmnfrnt )
{
	pgm_basic_init();
	pgm_dfront_decrypt();
	pgm_arm_type3_init();

	/* put some fake code for the ARM here ... */
	pgm_create_dummy_internal_arm_region(0x4000);

	memory_install_read32_handler(PGM_ARM_CPU, ADDRESS_SPACE_PROGRAM, 0x18000444, 0x18000447, 0, 0, dmnfrnt_speedup_r);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x80a03c, 0x80a03d, 0, 0, dmnfrnt_main_speedup_r);

	pgm_svg_ram_sel = 1;

	/* the internal ROM probably also supplies the region here: copied to both
	   banks, it's read from a different one before the attract story */
	pgm_svg_shareram[0][0x158/4] = ( pgm_svg_shareram[0][0x158/4] & 0xffff0000 ) | 0x0005;
	pgm_svg_shareram[1][0x158/4] = ( pgm_svg_shareram[1][0x158/4] & 0xffff0000 ) | 0x0005;
}

/* the graphics and samples are stored scrambled */
static void pgm_descramble_happy6(UINT8 *src)
{
	UINT8 *buffer = malloc(0x800000);
	int writeaddress = 0;
	int i, j;

	for( j = 0; j < 0x800; j += 0x200 )
		for( i = j; i < 0x800000; i += 0x800 )
		{
			memcpy(&buffer[writeaddress], src + i, 0x200);
			writeaddress += 0x200;
		}
	memcpy(src, buffer, 0x800000);
	free(buffer);
}

static void pgm_descramble_happy6_2(UINT8 *src)
{
	UINT8 *buffer = malloc(0x800000);
	int writeaddress = 0;
	int i, j, k;

	for( k = 0; k < 0x800000; k += 0x100000 )
		for( j = 0; j < 0x40000; j += 0x10000 )
			for( i = j; i < 0x100000; i += 0x40000 )
			{
				memcpy(&buffer[writeaddress], src + i + k, 0x10000);
				writeaddress += 0x10000;
			}
	memcpy(src, buffer, 0x800000);
	free(buffer);
}

static void pgm_descramble_happy6_both(UINT8 *src)
{
	pgm_descramble_happy6(src);
	pgm_descramble_happy6_2(src);
}

static DRIVER_INIT( happy6 )
{
	/* before pgm_basic_init(), which expands the graphics */
	pgm_descramble_happy6_both(memory_region(REGION_GFX1) + 0x400000);
	pgm_descramble_happy6_both(memory_region(REGION_GFX3) + 0x000000);
	pgm_descramble_happy6_both(memory_region(REGION_GFX3) + 0x800000);
	pgm_descramble_happy6_both(memory_region(REGION_GFX4));
	pgm_descramble_happy6_both(memory_region(REGION_SOUND1) + 0x400000);

	pgm_basic_init();
	pgm_happy6_decrypt();
	pgm_arm_type3_init();
	pgm_create_dummy_internal_arm_region_theglad(0);

	memory_install_read32_handler(PGM_ARM_CPU, ADDRESS_SPACE_PROGRAM, 0x1000000c, 0x1000000f, 0, 0, happy6_speedup_r);
}

static MACHINE_DRIVER_START( pgm_arm_type3 )
	MDRV_IMPORT_FROM(pgm)

	/* protection CPU: IGS027A (55857G), an ARM7 with internal ROM */
	MDRV_CPU_ADD_TAG("arm7", ARM7, 20000000)
	MDRV_CPU_PROGRAM_MAP(pgm_arm_type3_map, 0)

	MDRV_INTERLEAVE(100)
	MDRV_MACHINE_INIT(pgm_arm_type3)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( pgm_arm_type3_22m )	/* Demon Front, The Gladiator */
	MDRV_IMPORT_FROM(pgm_arm_type3)
	MDRV_CPU_REPLACE("arm7", ARM7, 22000000)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( pgm_arm_type3_24m )	/* Demon Front PCB, Happy 6 */
	MDRV_IMPORT_FROM(pgm_arm_type3)
	MDRV_CPU_REPLACE("arm7", ARM7, 24000000)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( pgm_arm_type3_33m )	/* The Gladiator PCB, S.V.G. */
	MDRV_IMPORT_FROM(pgm_arm_type3)
	MDRV_CPU_REPLACE("arm7", ARM7, 33000000)
MACHINE_DRIVER_END

static MACHINE_DRIVER_START( pgm_arm_type3_33_8688m )	/* The Killing Blade Plus */
	MDRV_IMPORT_FROM(pgm_arm_type3)
	MDRV_CPU_REPLACE("arm7", ARM7, 33868800)
MACHINE_DRIVER_END

/***************************************************************************

  IGS027A (55857E) ARM7 protection, "type 1": Knights of Valour Super
  Heroes, Photo Y2K

  As in current MAME (pgmprot_igs027a_type1.cpp). No execute-only area:
  the internal ROMs (China) are fully dumped and the ARM is emulated. It
  has no external ROM; it talks to the 68000 through a latch (0x500000
  for the 68000, 0x40000000 for the ARM, polled) and 64 bytes of shared
  RAM (0x4f0000 / 0x50800000), where it also leaves the region code.

****************************************************************************/

static data32_t *pgm_arm_type1_shareram;	/* 0x50800000 (ARM) / 0x4f0000 (68000) */
static data32_t pgm_arm_type1_latch_arm_w;
static data32_t pgm_arm_type1_latch_68k_w;
static data32_t pgm_arm_type1_counter;

static READ32_HANDLER( arm7_type1_protlatch_r )
{
	return pgm_arm_type1_latch_68k_w;
}

/* the ARM's write also clears what it acknowledges of the 68000's latch */
static WRITE32_HANDLER( arm7_type1_protlatch_w )
{
	COMBINE_DATA(&pgm_arm_type1_latch_arm_w);
	pgm_arm_type1_latch_68k_w &= mem_mask;
}

static READ16_HANDLER( arm7_type1_68k_protlatch_r )
{
	return offset ? pgm_arm_type1_latch_arm_w >> 16 : pgm_arm_type1_latch_arm_w;
}

static WRITE16_HANDLER( arm7_type1_68k_protlatch_w )
{
	if( offset )
		pgm_arm_type1_latch_68k_w = ( pgm_arm_type1_latch_68k_w & 0x0000ffff ) | ( data << 16 );
	else
		pgm_arm_type1_latch_68k_w = ( pgm_arm_type1_latch_68k_w & 0xffff0000 ) | data;
}

/* 68000 word n is the low half of ARM dword n */
static READ16_HANDLER( arm7_type1_ram_r )
{
	return pgm_arm_type1_shareram[offset];
}

static WRITE16_HANDLER( arm7_type1_ram_w )
{
	data16_t word = pgm_arm_type1_shareram[offset];
	COMBINE_DATA(&word);
	pgm_arm_type1_shareram[offset] = ( pgm_arm_type1_shareram[offset] & 0xffff0000 ) | word;
}

static READ32_HANDLER( arm7_type1_unk_r )
{
	return pgm_arm_type1_counter++;
}

/* unpopulated, returns 0 to keep the checksum happy */
static READ32_HANDLER( arm7_type1_exrom_r )
{
	return 0;
}

static READ32_HANDLER( arm7_type1_shareram_r )
{
	return pgm_arm_type1_shareram[offset];
}

static WRITE32_HANDLER( arm7_type1_shareram_w )
{
	COMBINE_DATA(&pgm_arm_type1_shareram[offset]);
}

static ADDRESS_MAP_START( pgm_arm_type1_map, ADDRESS_SPACE_PROGRAM, 32 )
	AM_RANGE(0x00000000, 0x00003fff) AM_READWRITE(MRA32_ROM, MWA32_ROM)	/* internal ROM */
	AM_RANGE(0x08100000, 0x083fffff) AM_READ(arm7_type1_exrom_r)
	AM_RANGE(0x10000000, 0x100003ff) AM_READWRITE(MRA32_RAM, MWA32_RAM)	/* internal RAM */
	AM_RANGE(0x40000000, 0x40000003) AM_READWRITE(arm7_type1_protlatch_r, arm7_type1_protlatch_w)
	AM_RANGE(0x40000008, 0x4000000b) AM_WRITE(MWA32_NOP)
	AM_RANGE(0x4000000c, 0x4000000f) AM_READ(arm7_type1_unk_r)
	AM_RANGE(0x50000000, 0x500003ff) AM_READWRITE(MRA32_RAM, MWA32_RAM)	/* xor table for the 68000 ROM */
	AM_RANGE(0x50800000, 0x5080003f) AM_READWRITE(arm7_type1_shareram_r, arm7_type1_shareram_w)
ADDRESS_MAP_END

/* the region normally comes from the internal ROM (China): the Japanese board set
   gets Japan, as the default of current MAME's region option */
static READ16_HANDLER( kovsh_fake_region_r )
{
	if( !strcmp(Machine->gamedrv->name, "photoy2k103j") )
		return 0x0002;
	return pgm_arm_type1_shareram[4];
}

static MACHINE_INIT( pgm_arm_type1 )
{
	machine_init_pgm();
	pgm_arm_type1_latch_arm_w = 0;
	pgm_arm_type1_latch_68k_w = 0;
	pgm_arm_type1_counter = 1;
}

static void pgm_arm_type1_init(void)
{
	/* 0x20 dwords: the 68000 window is twice the ARM's */
	pgm_arm_type1_shareram = auto_malloc(0x20 * 4);
	memset(pgm_arm_type1_shareram, 0, 0x20 * 4);

	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x4f0000, 0x4f003f, 0, 0, arm7_type1_ram_r);	/* ARM7 shared RAM */
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x4f0000, 0x4f003f, 0, 0, arm7_type1_ram_w);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x4f0008, 0x4f0009, 0, 0, kovsh_fake_region_r);
	memory_install_read16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500003, 0, 0, arm7_type1_68k_protlatch_r);	/* ARM7 latch */
	memory_install_write16_handler(0, ADDRESS_SPACE_PROGRAM, 0x500000, 0x500003, 0, 0, arm7_type1_68k_protlatch_w);

	state_save_register_UINT32("pgm_arm", 0, "type1_shareram", pgm_arm_type1_shareram, 0x20);
	state_save_register_UINT32("pgm_arm", 0, "latch_arm_w", &pgm_arm_type1_latch_arm_w, 1);
	state_save_register_UINT32("pgm_arm", 0, "latch_68k_w", &pgm_arm_type1_latch_68k_w, 1);
	state_save_register_UINT32("pgm_arm", 0, "counter", &pgm_arm_type1_counter, 1);
}

static DRIVER_INIT( kovsh )
{
	pgm_basic_init();
	pgm_kovsh_decrypt();
	pgm_arm_type1_init();
}

static DRIVER_INIT( photoy2k )
{
	pgm_basic_init();
	pgm_photoy2k_decrypt();
	pgm_arm_type1_init();
}

static MACHINE_DRIVER_START( pgm_arm_type1 )
	MDRV_IMPORT_FROM(pgm)

	/* protection CPU: IGS027A (55857E), an ARM7 with internal ROM */
	MDRV_CPU_ADD_TAG("arm7", ARM7, 20000000)
	MDRV_CPU_PROGRAM_MAP(pgm_arm_type1_map, 0)

	MDRV_INTERLEAVE(100)
	MDRV_MACHINE_INIT(pgm_arm_type1)
MACHINE_DRIVER_END

/*** Rom Loading *************************************************************/

/* take note of REGION_GFX2 needed for expanding the 32x32x5bpp data and
   REGION_GFX4 needed for expanding the Sprite Colour Data */

/* The Bios - NOT A GAME */
ROM_START( pgm )
	ROM_REGION( 0x520000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x00000, 0x20000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x200000, REGION_GFX1, 0 ) /* 8x8 Text Layer Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) )

	ROM_REGION( 0x200000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) )
ROM_END

ROM_START( orlegend )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code  */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )/* (BIOS)*/
	ROM_LOAD16_WORD_SWAP( "p0103.rom",    0x100000, 0x200000, CRC(d5e93543) SHA1(f081edc26514ca8354c13c7f6f89aba8e4d3e7d2) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x800000, REGION_GFX1,  ROMREGION_DISPOSE ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "t0100.rom",    0x400000, 0x400000, CRC(61425e1e) SHA1(20753b86fc12003cfd763d903f034dbba8010b32) )

	ROM_REGION( 0x800000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1800000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a0100.rom",    0x0000000, 0x400000, CRC(8b3bd88a) SHA1(42db3a60c6ba9d83ebe2008c8047d094027f65a7) )
	ROM_LOAD( "a0101.rom",    0x0400000, 0x400000, CRC(3b9e9644) SHA1(5b95ec1d25c3bc3504c93547f5adb5ce24376405) )
	ROM_LOAD( "a0102.rom",    0x0800000, 0x400000, CRC(069e2c38) SHA1(9bddca8c2f5bd80f4abe4e1f062751736dc151dd) )
	ROM_LOAD( "a0103.rom",    0x0c00000, 0x400000, CRC(4460a3fd) SHA1(cbebdb65c17605853f7d0b298018dd8801a25a58) )
	ROM_LOAD( "a0104.rom",    0x1000000, 0x400000, CRC(5f8abb56) SHA1(6c1ddc0309862a141aa0c0f63b641aec9257aaee) )
	ROM_LOAD( "a0105.rom",    0x1400000, 0x400000, CRC(a17a7147) SHA1(44eeb43c6b0ebb829559a20ae357383fbdeecd82) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0100.rom",    0x0000000, 0x400000, CRC(69d2e48c) SHA1(5b5f759007264c07b3b39be8e03a713698e1fc2a) )
	ROM_LOAD( "b0101.rom",    0x0400000, 0x400000, CRC(0d587bf3) SHA1(5347828b0a6e4ddd7a263663d2c2604407e4d49c) )
	ROM_LOAD( "b0102.rom",    0x0800000, 0x400000, CRC(43823c1e) SHA1(e10a1a9a81b51b11044934ff702e35d8d7ab1b08) )

	ROM_REGION( 0x600000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
	ROM_LOAD( "m0100.rom",    0x400000, 0x200000, CRC(e5c36c83) SHA1(50c6f66770e8faa3df349f7d68c407a7ad021716) )
ROM_END

ROM_START( orlegnde )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code  */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )/* (BIOS)*/
	ROM_LOAD16_WORD_SWAP( "p0102.rom",    0x100000, 0x200000, CRC(4d0f6cc5) SHA1(8d41f0a712fb11a1da865f5159e5e27447b4388a) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x800000, REGION_GFX1,  ROMREGION_DISPOSE ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "t0100.rom",    0x400000, 0x400000, CRC(61425e1e) SHA1(20753b86fc12003cfd763d903f034dbba8010b32) )

	ROM_REGION( 0x800000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1800000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a0100.rom",    0x0000000, 0x400000, CRC(8b3bd88a) SHA1(42db3a60c6ba9d83ebe2008c8047d094027f65a7) )
	ROM_LOAD( "a0101.rom",    0x0400000, 0x400000, CRC(3b9e9644) SHA1(5b95ec1d25c3bc3504c93547f5adb5ce24376405) )
	ROM_LOAD( "a0102.rom",    0x0800000, 0x400000, CRC(069e2c38) SHA1(9bddca8c2f5bd80f4abe4e1f062751736dc151dd) )
	ROM_LOAD( "a0103.rom",    0x0c00000, 0x400000, CRC(4460a3fd) SHA1(cbebdb65c17605853f7d0b298018dd8801a25a58) )
	ROM_LOAD( "a0104.rom",    0x1000000, 0x400000, CRC(5f8abb56) SHA1(6c1ddc0309862a141aa0c0f63b641aec9257aaee) )
	ROM_LOAD( "a0105.rom",    0x1400000, 0x400000, CRC(a17a7147) SHA1(44eeb43c6b0ebb829559a20ae357383fbdeecd82) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0100.rom",    0x0000000, 0x400000, CRC(69d2e48c) SHA1(5b5f759007264c07b3b39be8e03a713698e1fc2a) )
	ROM_LOAD( "b0101.rom",    0x0400000, 0x400000, CRC(0d587bf3) SHA1(5347828b0a6e4ddd7a263663d2c2604407e4d49c) )
	ROM_LOAD( "b0102.rom",    0x0800000, 0x400000, CRC(43823c1e) SHA1(e10a1a9a81b51b11044934ff702e35d8d7ab1b08) )

	ROM_REGION( 0x600000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
	ROM_LOAD( "m0100.rom",    0x400000, 0x200000, CRC(e5c36c83) SHA1(50c6f66770e8faa3df349f7d68c407a7ad021716) )
ROM_END

ROM_START( orlegndc )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code  */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )/* (BIOS)*/
	ROM_LOAD16_WORD_SWAP( "p0101.160",    0x100000, 0x200000, CRC(b24f0c1e) SHA1(a2cf75d739681f091c24ef78ed6fc13aa8cfe0c6) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x800000, REGION_GFX1,  ROMREGION_DISPOSE ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "t0100.rom",    0x400000, 0x400000, CRC(61425e1e) SHA1(20753b86fc12003cfd763d903f034dbba8010b32) )

	ROM_REGION( 0x800000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1800000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a0100.rom",    0x0000000, 0x400000, CRC(8b3bd88a) SHA1(42db3a60c6ba9d83ebe2008c8047d094027f65a7) )
	ROM_LOAD( "a0101.rom",    0x0400000, 0x400000, CRC(3b9e9644) SHA1(5b95ec1d25c3bc3504c93547f5adb5ce24376405) )
	ROM_LOAD( "a0102.rom",    0x0800000, 0x400000, CRC(069e2c38) SHA1(9bddca8c2f5bd80f4abe4e1f062751736dc151dd) )
	ROM_LOAD( "a0103.rom",    0x0c00000, 0x400000, CRC(4460a3fd) SHA1(cbebdb65c17605853f7d0b298018dd8801a25a58) )
	ROM_LOAD( "a0104.rom",    0x1000000, 0x400000, CRC(5f8abb56) SHA1(6c1ddc0309862a141aa0c0f63b641aec9257aaee) )
	ROM_LOAD( "a0105.rom",    0x1400000, 0x400000, CRC(a17a7147) SHA1(44eeb43c6b0ebb829559a20ae357383fbdeecd82) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0100.rom",    0x0000000, 0x400000, CRC(69d2e48c) SHA1(5b5f759007264c07b3b39be8e03a713698e1fc2a) )
	ROM_LOAD( "b0101.rom",    0x0400000, 0x400000, CRC(0d587bf3) SHA1(5347828b0a6e4ddd7a263663d2c2604407e4d49c) )
	ROM_LOAD( "b0102.rom",    0x0800000, 0x400000, CRC(43823c1e) SHA1(e10a1a9a81b51b11044934ff702e35d8d7ab1b08) )

	ROM_REGION( 0x600000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
	ROM_LOAD( "m0100.rom",    0x400000, 0x200000, CRC(e5c36c83) SHA1(50c6f66770e8faa3df349f7d68c407a7ad021716) )
ROM_END

/*

Oriental Legend Super
IGS, 1998

This is a cart for the IGS PGM system.

PCB Layout
----------
IGS PCB NO-0191-1
|-----------------------------------------------|
|6264                 8MHz|--------|            |
|6264                     |        |   T0500.U18|
|                         | IGS025 |            |
|                 |-----| |        |   T0501.U19|
|                 | IGS | |--------|            |
|                 | 028 |                       |
|        *1       |-----|           V101.U1     |
|              V101.U2   V101.U4  PAL      PAL  |
|  V101.U6          V101.U3   V101.U5           |
|-|                                           |-|
  |--------------------||---------------------|
Notes:
      IGS028       - Custom IGS IC (QFP100)
      IGS025       - Custom IGS IC (PLCC68, labelled "KOREA")
      T0500.U18    - 32MBit MaskROM (SOP44)
      T0501.U19    - 16MBit MaskROM (SOP44)
      V101.U1      - MX27C4096 4MBit EPROM (DIP40)
      V101.U2/3/4/5- MX27C4000 4MBit EPROM (DIP32)
      PALs         - x2, labelled "CW-2 U8", "CW-2 U7"
      6264         - 8K x8 SRAM
      *1           - Unpopulated position for SOP44 MASKROM labelled "P0500"


IGS PCB NO-0135
|-----------------------------------------------|
|A0504.U11        A0506.U13     B0502.U15       |
|         A0505.U12         U14        B0503.U16|
|                                               |
|A0500.U5                       B0500.U9        |
|         A0501.U6       A0503.U8      B0501.U10|
|                 A0502.U7                      |
|                                               |
|74LS138          M0500.U1               74LS139|
|                           U2                  |
|-|                                           |-|
  |--------------------||---------------------|

Notes:
      This PCB contains only SOP44 MaskROMS and 2 logic IC's
      U2 and U14 are not populated.
      All are 32MBit except M0500 which is 16MBit.

*/

ROM_START( olds )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code  */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )/* (BIOS)*/
	ROM_LOAD16_BYTE( "sp_v101.u2",      0x100001, 0x080000,   CRC(08eb9661) SHA1(105946e72e562adb1a9fd794ca0fd2c91967eb56) )
	ROM_LOAD16_BYTE( "sp_v101.u3",      0x100000, 0x080000,   CRC(0a358c1e) SHA1(95c7c3f069c5d05001e22535750f6b3cd7de105f) )
	ROM_LOAD16_BYTE( "sp_v101.u4",      0x200001, 0x080000,   CRC(766570e0) SHA1(e7c3f5664ec69b662b82c2e1375555db7305390c) )
	ROM_LOAD16_BYTE( "sp_v101.u5",      0x200000, 0x080000,   CRC(58662e12) SHA1(2b39bd847e9c4968a8e77a2f3cec77cf323ceee3) )
	ROM_LOAD16_WORD_SWAP( "sp_v101.u1",0x300000, 0x080000,    CRC(2b2f4f1e) SHA1(67b97cf8cc7f517d67cd45588addd2ad8e24612a) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x010000, REGION_USER1, 0 ) /* ASIC25? Protection Data */
	ROM_LOAD( "sp_v101.u6", 0x000000, 0x010000,  CRC(097046bc) SHA1(6d75db85cf4c79b63e837897785c253014b2126d) )

	ROM_REGION( 0xc00000, REGION_GFX1,  ROMREGION_DISPOSE ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "t0500.rom",    0x400000, 0x400000, CRC(d881726c) SHA1(a82517e665996f7b7017c940f1fcf016fccb65c2) )
	ROM_LOAD( "t0501.rom",    0x800000, 0x200000, CRC(d2106864) SHA1(65d827135b87d82196433aea3279608ee263feca) )

	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1c00000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a0500.rom",    0x0000000, 0x400000, CRC(80a59197) SHA1(7d0108e2f0d0347d43ace2d96c0388202c05fdfb) )
	ROM_LOAD( "a0501.rom",    0x0400000, 0x400000, CRC(98c931b1) SHA1(9b70d1a7beb4c3a0c1436c25fd1fb76e47539538) )
	ROM_LOAD( "a0502.rom",    0x0800000, 0x400000, CRC(c3fcdf1d) SHA1(107585fd103fcd0af0fb7db283be4f7c7058aef7) )
	ROM_LOAD( "a0503.rom",    0x0c00000, 0x400000, CRC(066dffec) SHA1(f023032a7202b7090fb609a39e0f19018e664bf3) )
	ROM_LOAD( "a0504.rom",    0x1000000, 0x400000, CRC(45337583) SHA1(c954d0e5bf7fa99c90b0d154e7119d2b0c461f1c) )
	ROM_LOAD( "a0505.rom",    0x1400000, 0x400000, CRC(5b8cf3a5) SHA1(856d1e47b5d9a66dcfbdc74a51ed646fd7d96a35) )
	ROM_LOAD( "a0506.rom",    0x1800000, 0x400000, CRC(087ac60c) SHA1(3d5bf7dd40c8a3c1224cf82e12410ca904c0c5db) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0500.rom",    0x0000000, 0x400000, CRC(cde07f74) SHA1(1fe90db7c57faa28f3a054b2c07909bef89e3efb) )
	ROM_LOAD( "b0501.rom",    0x0400000, 0x400000, CRC(1546c2e9) SHA1(a7b9c8b44203db54a59d49fe469bb52bba807ba2) )
	ROM_LOAD( "b0502.rom",    0x0800000, 0x400000, CRC(e97b31c3) SHA1(1a7ca4f6c8644e84a33ae41cd4637f21046b14c5) )
	ROM_LOAD( "b0503.u16",    0x0c00000, 0x400000, CRC(e41d98e4) SHA1(f80b27fcee81762993e09bf1b3cad6e85274760c) )


	ROM_REGION( 0x600000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
	ROM_LOAD( "m0500.rom",    0x400000, 0x200000, CRC(37928cdd) SHA1(e80498cabc2a6a54d4f3ebcb097d4b3fad96fe55) )
ROM_END

ROM_START( olds103t )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code  */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )/* (BIOS)*/
	ROM_LOAD16_WORD_SWAP( "p0500.v103",0x100000, 0x400000, CRC(17e32e14) SHA1(b8f731087af2c59fe5b1da31f1cb055d35c8b440) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	
	ROM_REGION( 0xc00000, REGION_GFX1,  ROMREGION_DISPOSE ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "t0500.rom",    0x400000, 0x400000, CRC(d881726c) SHA1(a82517e665996f7b7017c940f1fcf016fccb65c2) )
	ROM_LOAD( "t0501.rom",    0x800000, 0x200000, CRC(d2106864) SHA1(65d827135b87d82196433aea3279608ee263feca) )
	
	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1c00000, REGION_GFX3, ROMREGION_DISPOSE )/* Sprite Colour Data */
	ROM_LOAD( "a0500.rom",    0x0000000, 0x400000, CRC(80a59197) SHA1(7d0108e2f0d0347d43ace2d96c0388202c05fdfb) )
	ROM_LOAD( "a0501.rom",    0x0400000, 0x400000, CRC(98c931b1) SHA1(9b70d1a7beb4c3a0c1436c25fd1fb76e47539538) )
	ROM_LOAD( "a0502.rom",    0x0800000, 0x400000, CRC(c3fcdf1d) SHA1(107585fd103fcd0af0fb7db283be4f7c7058aef7) )
	ROM_LOAD( "a0503.rom",    0x0c00000, 0x400000, CRC(066dffec) SHA1(f023032a7202b7090fb609a39e0f19018e664bf3) )
	ROM_LOAD( "a0504.rom",    0x1000000, 0x400000, CRC(45337583) SHA1(c954d0e5bf7fa99c90b0d154e7119d2b0c461f1c) )
	ROM_LOAD( "a0505.rom",    0x1400000, 0x400000, CRC(5b8cf3a5) SHA1(856d1e47b5d9a66dcfbdc74a51ed646fd7d96a35) )
	ROM_LOAD( "a0506.rom",    0x1800000, 0x400000, CRC(087ac60c) SHA1(3d5bf7dd40c8a3c1224cf82e12410ca904c0c5db) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0500.rom",    0x0000000, 0x400000, CRC(cde07f74) SHA1(1fe90db7c57faa28f3a054b2c07909bef89e3efb) )
	ROM_LOAD( "b0501.rom",    0x0400000, 0x400000, CRC(1546c2e9) SHA1(a7b9c8b44203db54a59d49fe469bb52bba807ba2) )
	ROM_LOAD( "b0502.rom",    0x0800000, 0x400000, CRC(e97b31c3) SHA1(1a7ca4f6c8644e84a33ae41cd4637f21046b14c5) )
	ROM_LOAD( "b0503.u16",    0x0c00000, 0x400000, CRC(e41d98e4) SHA1(f80b27fcee81762993e09bf1b3cad6e85274760c) )

	ROM_REGION( 0x1000000,  REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
	ROM_LOAD( "m0500.rom",    0x400000, 0x200000, CRC(37928cdd) SHA1(e80498cabc2a6a54d4f3ebcb097d4b3fad96fe55) )
ROM_END

ROM_START( dragwld2 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code  */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )/* (BIOS)*/
	ROM_LOAD16_WORD_SWAP( "v-100c.u2",    0x100000, 0x080000, CRC(67467981) SHA1(58af01a3871b6179fe42ff471cc39a2161940043) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x800000, REGION_GFX1,  ROMREGION_DISPOSE ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "pgmt0200.u7",    0x400000, 0x400000, CRC(b0f6534d) SHA1(174cacd81169a0e0d14790ac06d03caed737e05d) )

	ROM_REGION( 0x800000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x400000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "pgma0200.u5",    0x0000000, 0x400000, CRC(13b95069) SHA1(4888b06002afb18eab81c010e9362629045767af) )

	ROM_REGION( 0x400000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "pgmb0200.u9",    0x0000000, 0x400000, CRC(932d0f13) SHA1(4b8e008f9c617cb2b95effeb81abc065b30e5c86) )

	ROM_REGION( 0x400000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
ROM_END

ROM_START( kov )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )  /* (BIOS)*/
	ROM_LOAD16_WORD_SWAP( "p0600.117",    0x100000, 0x400000, CRC(c4d19fe6) SHA1(14ef31539bfbc665e76c9703ee01b12228344052) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "t0600.rom",    0x400000, 0x800000, CRC(4acc1ad6) SHA1(0668dbd5e856c2406910c6b7382548b37c631780) )

	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1c00000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a0600.rom",    0x0000000, 0x0800000, CRC(d8167834) SHA1(fa55a99629d03b2ea253392352f70d2c8639a991) ) /* FIXED BITS (xxxxxxxx1xxxxxxx)*/
	ROM_LOAD( "a0601.rom",    0x0800000, 0x0800000, CRC(ff7a4373) SHA1(7def9fca7513ad5a117da230bebd2e3c78679041) ) /* FIXED BITS (xxxxxxxx1xxxxxxx)*/
	ROM_LOAD( "a0602.rom",    0x1000000, 0x0800000, CRC(e7a32959) SHA1(3d0ed684dc5b269238890836b2ce7ef46aa5265b) ) /* FIXED BITS (xxxxxxxx1xxxxxxx)*/
	ROM_LOAD( "a0603.rom",    0x1800000, 0x0400000, CRC(ec31abda) SHA1(ee526655369bae63b0ef0730e9768b765c9950fc) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0600.rom",    0x0000000, 0x0800000, CRC(7d3cd059) SHA1(00cf994b63337e0e4ebe96453daf45f24192af1c) )
	ROM_LOAD( "b0601.rom",    0x0800000, 0x0400000, CRC(a0bb1c2f) SHA1(0542348c6e27779e0a98de16f04f9c18158f2b28) )

	ROM_REGION( 0x800000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
	ROM_LOAD( "m0600.rom",    0x400000, 0x400000, CRC(3ada4fd6) SHA1(4c87adb25d31cbd41f04fbffe31f7bc37173da76) )
ROM_END

ROM_START( kov115 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code  */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )/* (BIOS)*/
	ROM_LOAD16_WORD_SWAP( "p0600.115",    0x100000, 0x400000, CRC(527a2924) SHA1(7e3b166dddc5245d7b408e78437c16fd2986d1d9) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "t0600.rom",    0x400000, 0x800000, CRC(4acc1ad6) SHA1(0668dbd5e856c2406910c6b7382548b37c631780) )

	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1c00000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a0600.rom",    0x0000000, 0x0800000, CRC(d8167834) SHA1(fa55a99629d03b2ea253392352f70d2c8639a991) ) /* FIXED BITS (xxxxxxxx1xxxxxxx)*/
	ROM_LOAD( "a0601.rom",    0x0800000, 0x0800000, CRC(ff7a4373) SHA1(7def9fca7513ad5a117da230bebd2e3c78679041) ) /* FIXED BITS (xxxxxxxx1xxxxxxx)*/
	ROM_LOAD( "a0602.rom",    0x1000000, 0x0800000, CRC(e7a32959) SHA1(3d0ed684dc5b269238890836b2ce7ef46aa5265b) ) /* FIXED BITS (xxxxxxxx1xxxxxxx)*/
	ROM_LOAD( "a0603.rom",    0x1800000, 0x0400000, CRC(ec31abda) SHA1(ee526655369bae63b0ef0730e9768b765c9950fc) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0600.rom",    0x0000000, 0x0800000, CRC(7d3cd059) SHA1(00cf994b63337e0e4ebe96453daf45f24192af1c) )
	ROM_LOAD( "b0601.rom",    0x0800000, 0x0400000, CRC(a0bb1c2f) SHA1(0542348c6e27779e0a98de16f04f9c18158f2b28) )

	ROM_REGION( 0x800000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
	ROM_LOAD( "m0600.rom",    0x400000, 0x400000, CRC(3ada4fd6) SHA1(4c87adb25d31cbd41f04fbffe31f7bc37173da76) )
ROM_END

ROM_START( kovplus )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS)*/
	ROM_LOAD16_WORD_SWAP( "p0600.119",    0x100000, 0x400000, CRC(e4b0875d) SHA1(e8382e131b0e431406dc2a05cc1ef128302d987c) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "t0600.rom",    0x400000, 0x800000, CRC(4acc1ad6) SHA1(0668dbd5e856c2406910c6b7382548b37c631780) )

	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1c00000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a0600.rom",    0x0000000, 0x0800000, CRC(d8167834) SHA1(fa55a99629d03b2ea253392352f70d2c8639a991) ) /* FIXED BITS (xxxxxxxx1xxxxxxx)*/
	ROM_LOAD( "a0601.rom",    0x0800000, 0x0800000, CRC(ff7a4373) SHA1(7def9fca7513ad5a117da230bebd2e3c78679041) ) /* FIXED BITS (xxxxxxxx1xxxxxxx)*/
	ROM_LOAD( "a0602.rom",    0x1000000, 0x0800000, CRC(e7a32959) SHA1(3d0ed684dc5b269238890836b2ce7ef46aa5265b) ) /* FIXED BITS (xxxxxxxx1xxxxxxx)*/
	ROM_LOAD( "a0603.rom",    0x1800000, 0x0400000, CRC(ec31abda) SHA1(ee526655369bae63b0ef0730e9768b765c9950fc) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0600.rom",    0x0000000, 0x0800000, CRC(7d3cd059) SHA1(00cf994b63337e0e4ebe96453daf45f24192af1c) )
	ROM_LOAD( "b0601.rom",    0x0800000, 0x0400000, CRC(a0bb1c2f) SHA1(0542348c6e27779e0a98de16f04f9c18158f2b28) )

	ROM_REGION( 0x800000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
	ROM_LOAD( "m0600.rom",    0x400000, 0x400000, CRC(3ada4fd6) SHA1(4c87adb25d31cbd41f04fbffe31f7bc37173da76) )
ROM_END



/*
The Killing Blade (English / World Version)
IGS, 1998
This is a cart for the IGS PGM system.

Notes:
      U1           - 32MBit MASKROM (SOP44, labelled "M0300")
      U2           - 32MBit MASKROM (SOP44, labelled "A0307")
      U3           - 16MBit MASKROM (DIP42, labelled "A0302")
      U4           - 16MBit MASKROM (DIP42, labelled "A0304")
      U5           - 16MBit MASKROM (DIP42, labelled "A0305")
      U8           - 16MBit MASKROM (DIP42, labelled "B0301")
      U9           - 32MBit MASKROM (SOP44, labelled "A0300")
      U10          - 32MBit MASKROM (SOP44, labelled "A0301")
      U11          - 32MBit MASKROM (SOP44, labelled "A0303")
      U12          - 32MBit MASKROM (SOP44, labelled "A0306")
      U13          - 32MBit MASKROM (SOP44, labelled "B0300")
      U14          - 32MBit MASKROM (SOP44, labelled "B0302")
      U15          - 32MBit MASKROM (SOP44, labelled "B0303")
	  
the text on the chip are

IGS
PGM P0300 V109
1A0577Y3
J982846

*/

ROM_START( killbld )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )  /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "p0300_v109.u9", 0x100000, 0x200000, CRC(2fcee215) SHA1(855281a9090bfdf3da9f4d50c121765131a13400) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x010000, REGION_USER1, 0 ) /* Protection Data */
	ROM_LOAD16_WORD_SWAP( "kb_u2.rom", 0x000000, 0x010000,  CRC(de3eae63) SHA1(03af767ef764055bda528b5cc6a24b9e1218cca8) )

	ROM_REGION( 0x800000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "t0300.u14",    0x400000, 0x400000, CRC(0922f7d9) SHA1(4302b4b7369e13f315fad14f7d6cad1321101d24) )

	ROM_REGION( 0x800000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x2000000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a0300.u9",   0x0000000, 0x0400000,  CRC(3f9455d3) SHA1(3718ce00ad93975383aafc14e5a74dc297b011a1) )
	ROM_LOAD( "a0301.u10",  0x0400000, 0x0400000,  CRC(92776889) SHA1(6d677837fefff47bfd1c6166322f69f89989a5e2) )
	ROM_LOAD( "a0303.u11",  0x0800000, 0x0400000,  CRC(33f5cc69) SHA1(9cacd5058d4bb25b77f71658bbbbd4b38d0a6b6a) )
	ROM_LOAD( "a0306.u12",  0x0c00000, 0x0400000,  CRC(cc018a8e) SHA1(37752d46f238fb57c0ab5a4f96b1e013f2077347) )
	ROM_LOAD( "a0307.u2",   0x1000000, 0x0400000,  CRC(bc772e39) SHA1(079cc42a190cb916f02b59bca8fa90e524acefe9) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0300.u13",    0x0000000, 0x0400000, CRC(7f876981) SHA1(43555a200929ad5ecc42137fc9aeb42dc4f50d20) )
	ROM_LOAD( "b0302.u14",    0x0400000, 0x0400000, CRC(eea9c502) SHA1(04b3972c7111ea59a3cceab6ad124080c4ce3520) )
	ROM_LOAD( "b0303.u15",    0x0800000, 0x0200000, CRC(77a9652e) SHA1(2342f643d37945fbda224a5034c013796e5134ca) )


	ROM_REGION( 0x800000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
	ROM_LOAD( "m0300.u1",     0x400000, 0x400000, CRC(93159695) SHA1(50c5976c9b681bd3d1ebefa3bfa9fe6e72dcb96f) )
ROM_END

ROM_START( puzlstar )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS)*/
	ROM_LOAD16_BYTE( "v100mg.u1",     0x100001, 0x080000, CRC(5788b77d) SHA1(7770aae6e686da92b2623c977d1bc8f019f48267) )
	ROM_LOAD16_BYTE( "v100mg.u2",     0x100000, 0x080000, CRC(4c79d979) SHA1(3b92052a35994f2b3dd164930154184c45d5e2d0) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x4000, REGION_CPU3, ROMREGION_ERASEFF ) /* ARM protection ASIC - internal rom */
	/* this has no external rom so the internal rom probably can't be dumped */
/*  ROM_LOAD( "puzlstar_igs027a.bin", 0x000000, 0x04000, NO_DUMP )*/

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS)*/
	ROM_LOAD( "t0800.u5",    0x400000, 0x200000, CRC(f9d84e59) SHA1(80ec77025ac5bf355b1a60f2a678dd4c56071f6b) )

	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1c00000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a0800.u1",    0x0000000, 0x0400000, CRC(e1e6ec40) SHA1(390432431f144ef63424a426582b311765a61771) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0800.u3",    0x0000000, 0x0200000, CRC(52e7bef5) SHA1(a678251b7e46a1016d0afc1d8d5c9928008ad5b1) )

	ROM_REGION( 0x800000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS)*/
	ROM_LOAD( "m0800.u2",    0x400000, 0x400000,  CRC(e1a46541) SHA1(6fe9de5700d8638374734d80551dcedb62975140) )
ROM_END

ROM_START( puzzli2 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )  /* (BIOS) */
    ROM_LOAD( "v100.u5",     0x100000, 0x200000, CRC(1abb4595) SHA1(860bb49efc3cb55b6b9846f5ab787d6fd586432d) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x600000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "t0900.u9",    0x400000, 0x200000, CRC(70615611) SHA1(a46d4aa71396947b427f9ba4ba0e636876c09d6b) )

	ROM_REGION( 0x600000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x400000, REGION_GFX3, 0 ) /* Sprite Colour Data */
	ROM_LOAD( "a0900.u3",    0x0000000, 0x0400000, CRC(14911251) SHA1(e0d10ef50c408dbcf0907f81d4f0e49aeb651a6c) ) /* FIXED BITS (xxxxxxxx1xxxxxxx) */

	ROM_REGION( 0x0200000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0900.u4",    0x0000000, 0x0200000,  CRC(6f0638b6) SHA1(14b315fe9e80b3314bb63487e6ea9ce04c9703bd) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "m0900.u2",     0x400000, 0x400000, CRC(9ea7af2e) SHA1(d2593d391a93c5cf5a554750c32886dea6599b3d) )
ROM_END

ROM_START( puzzli2s )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )  /* (BIOS) */
	ROM_LOAD16_BYTE( "2sp_v200.u3",     0x100001, 0x080000, CRC(2a5ba8a6) SHA1(4c87b849fd6f39152e3e2ef699b78ce24b3fb6d0) )
	ROM_LOAD16_BYTE( "2sp_v200.u4",     0x100000, 0x080000, CRC(fa5c86c1) SHA1(11c219722b891b775c0f7f9bc8276cdd8f74d657) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x600000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "t0900.u9",    0x400000, 0x200000, CRC(70615611) SHA1(a46d4aa71396947b427f9ba4ba0e636876c09d6b) )

	ROM_REGION( 0x600000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x400000, REGION_GFX3, 0 ) /* Sprite Colour Data */
	ROM_LOAD( "a0900.u3",    0x0000000, 0x0400000, CRC(14911251) SHA1(e0d10ef50c408dbcf0907f81d4f0e49aeb651a6c) ) /* FIXED BITS (xxxxxxxx1xxxxxxx) */

	ROM_REGION( 0x0200000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b0900.u4",    0x0000000, 0x0200000,  CRC(6f0638b6) SHA1(14b315fe9e80b3314bb63487e6ea9ce04c9703bd) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "m0900.u2",     0x400000, 0x400000, CRC(9ea7af2e) SHA1(d2593d391a93c5cf5a554750c32886dea6599b3d) )
ROM_END

ROM_START( ket )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	/* doesn't use a separate BIOS rom */
	ROM_LOAD16_WORD_SWAP( "ketsui_v100.u38", 0x000000, 0x200000, CRC(dfe62f3b) SHA1(baa58d1ce47a707f84f65779ac0689894793e9d9) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASE00 )
	/* no external protection rom */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom",    0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* same as standard PGM text bios - surface scratched to remove details */
	ROM_LOAD( "t04701w064.u19",  0x400000, 0x800000, CRC(2665b041) SHA1(fb1107778b66f2af0de77ac82e1ee2902f53a959) ) /* text-1 */

	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */
	
	ROM_REGION( 0x1000000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a04701w064.u7",    0x0000000, 0x0800000, CRC(5ef1b94b) SHA1(f10dfa46e0a4d297c3a856aea5b49d648f98935c) ) /* image-1 */
	ROM_LOAD( "a04702w064.u8",    0x0800000, 0x0800000, CRC(26d6da7f) SHA1(f20e07a7994f41b5ed917f8b0119dc5542f3541c) ) /* image-2 */

	ROM_REGION( 0x0800000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b04701w064.u1",    0x0000000, 0x0800000, CRC(1bec008d) SHA1(07d117dc2eebb35727fb18a7c563acbaf25a8d36) ) /* bitmap-1 */

	ROM_REGION( 0x800000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	/* there is a position for the PGM audio bios rom, but it's unpopulated, and the M of PGM has been scratched off the PCB */
	ROM_LOAD( "m04701b032.u17",    0x400000, 0x400000, CRC(b46e22d1) SHA1(670853dc485942fb96380568494bdf3235f446ee) ) /* music-1 */
ROM_END

ROM_START( keta )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	/* doesn't use a separate BIOS rom */
	ROM_LOAD16_WORD_SWAP( "ketsui_prg_revised.bin", 0x000000, 0x200000, CRC(69fcf5eb) SHA1(f726e251b4daa2f8d717e32000d4d7abc71c710d) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASE00 )
	/* no external protection rom */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* same as standard PGM text bios - surface scratched to remove details */
	ROM_LOAD( "t04701w064.u19",   0x400000, 0x800000, CRC(2665b041) SHA1(fb1107778b66f2af0de77ac82e1ee2902f53a959) ) /* text-1 */
	
	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1000000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a04701w064.u7",    0x0000000, 0x0800000, CRC(5ef1b94b) SHA1(f10dfa46e0a4d297c3a856aea5b49d648f98935c) ) /* image-1 */
	ROM_LOAD( "a04702w064.u8",    0x0800000, 0x0800000, CRC(26d6da7f) SHA1(f20e07a7994f41b5ed917f8b0119dc5542f3541c) ) /* image-2 */

	ROM_REGION( 0x0800000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b04701w064.u1",    0x0000000, 0x0800000, CRC(1bec008d) SHA1(07d117dc2eebb35727fb18a7c563acbaf25a8d36) ) /* bitmap-1 */

	ROM_REGION( 0x800000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	/* there is a position for the PGM audio bios rom, but it's unpopulated, and the M of PGM has been scratched off the PCB */
	ROM_LOAD( "music-1.u17",    0x400000, 0x400000, CRC(b46e22d1) SHA1(670853dc485942fb96380568494bdf3235f446ee) )
ROM_END

ROM_START( ketb )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	/* doesn't use a separate BIOS rom */
	ROM_LOAD16_WORD_SWAP( "ketsui_prg_original.bin", 0x000000, 0x200000, CRC(cca5e153) SHA1(b653feaa2004c379312def6b1613c3497f654ddf) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASE00 )
	/* no external protection rom */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* same as standard PGM text bios - surface scratched to remove details */
	ROM_LOAD( "t04701w064.u19",   0x400000, 0x800000, CRC(2665b041) SHA1(fb1107778b66f2af0de77ac82e1ee2902f53a959) ) /* text-1 */
	
	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1000000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a04701w064.u7",    0x0000000, 0x0800000, CRC(5ef1b94b) SHA1(f10dfa46e0a4d297c3a856aea5b49d648f98935c) ) /* image-1 */
	ROM_LOAD( "a04702w064.u8",    0x0800000, 0x0800000, CRC(26d6da7f) SHA1(f20e07a7994f41b5ed917f8b0119dc5542f3541c) ) /* image-2 */

	ROM_REGION( 0x0800000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b04701w064.u1",    0x0000000, 0x0800000, CRC(1bec008d) SHA1(07d117dc2eebb35727fb18a7c563acbaf25a8d36) ) /* bitmap-1 */

	ROM_REGION( 0x800000, REGION_SOUND1, 0 )  /* Samples - (8 bit mono 11025Hz) - */
	/* there is a position for the PGM audio bios rom, but it's unpopulated, and the M of PGM has been scratched off the PCB */
	ROM_LOAD( "music-1.u17",    0x400000, 0x400000, CRC(b46e22d1) SHA1(670853dc485942fb96380568494bdf3235f446ee) )
ROM_END

ROM_START( ketikd )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	/* doesn't use a separate BIOS rom */
	ROM_LOAD16_WORD_SWAP( "ketsui_v100_ikd.u38", 0x000000, 0x200000, CRC(dfa8a180) SHA1(ba899ba93a269c200a478b1507071e24f9848327) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASE00 )
	/* no external protection rom */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom",    0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* same as standard PGM text bios - surface scratched to remove details */
	ROM_LOAD( "t04701w064.u19",  0x400000, 0x800000, CRC(2665b041) SHA1(fb1107778b66f2af0de77ac82e1ee2902f53a959) ) /* text-1 */

	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */
	
	ROM_REGION( 0x1000000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a04701w064.u7",    0x0000000, 0x0800000, CRC(5ef1b94b) SHA1(f10dfa46e0a4d297c3a856aea5b49d648f98935c) ) /* image-1 */
	ROM_LOAD( "a04702w064.u8",    0x0800000, 0x0800000, CRC(26d6da7f) SHA1(f20e07a7994f41b5ed917f8b0119dc5542f3541c) ) /* image-2 */

	ROM_REGION( 0x0800000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b04701w064.u1",    0x0000000, 0x0800000, CRC(1bec008d) SHA1(07d117dc2eebb35727fb18a7c563acbaf25a8d36) ) /* bitmap-1 */

	ROM_REGION( 0x800000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	/* there is a position for the PGM audio bios rom, but it's unpopulated, and the M of PGM has been scratched off the PCB */
	ROM_LOAD( "m04701b032.u17",    0x400000, 0x400000, CRC(b46e22d1) SHA1(670853dc485942fb96380568494bdf3235f446ee) ) /* music-1 */
ROM_END

ROM_START( espgal )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	/* doesn't use a separate BIOS rom */
	ROM_LOAD16_WORD_SWAP( "espgaluda_v100.u38", 0x000000, 0x200000, CRC(08ecec34) SHA1(bce2e7fb9105ed51603d09cbd3a9eeb5b8f47ee2) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASE00 )
	/* no external protection rom */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom",     0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* same as standard PGM text bios - surface scratched to remove details */
	ROM_LOAD( "t04801w064.u19",   0x400000, 0x800000, CRC(6021c79e) SHA1(fbc340dafb18aa3094de29b881318a5a9794e4bc) ) /* text-1 */
	
	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1000000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a04801w064.u7",    0x0000000, 0x0800000, CRC(26dd4932) SHA1(9bbabb5a53cb5ba88397cc2c258980f3b70314ce) ) /* image-1 */
	ROM_LOAD( "a04802w064.u8",    0x0800000, 0x0800000, CRC(0e6bf7a9) SHA1(a7541e2b5a0df2bc62a5b347e54dbc2ed1922db2) ) /* image-2 */

	ROM_REGION( 0x0800000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b04801w064.u1",    0x0000000, 0x0800000, CRC(98dce13a) SHA1(61d48b7117459f7babc022b68231f6928177a71d) ) /* bitmap-1 */

	ROM_REGION( 0x800000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	/* there is a position for the PGM audio bios rom, but it's unpopulated, and the M of PGM has been scratched off the PCB */
	ROM_LOAD( "w04801b032.u17",    0x400000, 0x400000, CRC(60298536) SHA1(6b7333f16cce778c5725dbdf75a5446f0906397a) ) /* music-1 */
ROM_END

ROM_START( ddp3 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "ddp3_bios.u37",    0x00000, 0x080000, CRC(b3cc5c8f) SHA1(02d9511cf71e4a0d6ca8fd9a1ef2c79b0d001824) ) /* uses a standard PGM bios with the startup logos hacked out */
	ROM_LOAD16_WORD_SWAP( "ddp3_v101.u36",  0x100000, 0x200000, CRC(195b5c1e) SHA1(f18d791c034b0a3d85888a92fb5d326ee3deb04f) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASE00 )
	/* no external protection rom */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* same as standard PGM bios */
	ROM_LOAD( "t04401w064.u19",0x400000, 0x800000, CRC(3a95f19c) SHA1(fd3c47cf0b8b1e20c6bec4be68a089fc8bbf4dbe) ) /* text-1 */
	
	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1c00000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a04401w064.u7",  0x0000000, 0x0800000, CRC(ed229794) SHA1(1cf1863495a18c7c7d277a9be43ec116b00960b0) )
	ROM_LOAD( "a04402w064.u8",  0x0800000, 0x0800000, CRC(752167b0) SHA1(c33c3398dd8e479c9d5bd348924958a6aecbf0fc) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b04401w064.u1",  0x0000000, 0x0800000, CRC(8cbff066) SHA1(eef1cd566bc70ebf45f047e56026803d5c1dac43) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* same as standard PGM bios */
	ROM_LOAD( "m04401b032.u17",  0x400000, 0x400000, CRC(5a0dbd76) SHA1(06ab202f6bd5ebfb35b9d8cc7a8fb83ec8840659) )
ROM_END

ROM_START( ddp3a )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "ddp3_bios.u37",    0x00000, 0x080000, CRC(b3cc5c8f) SHA1(02d9511cf71e4a0d6ca8fd9a1ef2c79b0d001824) ) /* uses a standard PGM bios with the startup logos hacked out */
	ROM_LOAD16_WORD_SWAP( "ddp3_d_d_1_0.u36",  0x100000, 0x200000, CRC(5d3f85ba) SHA1(4c24ea206140863d456179750366921442e1d2b8) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASE00 )
	/* no external protection rom */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* same as standard PGM bios */
	ROM_LOAD( "t04401w064.u19",0x400000, 0x800000, CRC(3a95f19c) SHA1(fd3c47cf0b8b1e20c6bec4be68a089fc8bbf4dbe) ) /* text-1 */
	
	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1c00000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a04401w064.u7",  0x0000000, 0x0800000, CRC(ed229794) SHA1(1cf1863495a18c7c7d277a9be43ec116b00960b0) )
	ROM_LOAD( "a04402w064.u8",  0x0800000, 0x0800000, CRC(752167b0) SHA1(c33c3398dd8e479c9d5bd348924958a6aecbf0fc) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b04401w064.u1",  0x0000000, 0x0800000, CRC(8cbff066) SHA1(eef1cd566bc70ebf45f047e56026803d5c1dac43) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* same as standard PGM bios */
	ROM_LOAD( "m04401b032.u17",  0x400000, 0x400000, CRC(5a0dbd76) SHA1(06ab202f6bd5ebfb35b9d8cc7a8fb83ec8840659) )
ROM_END

ROM_START( ddp3b )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "ddp3_bios.u37",    0x00000, 0x080000, CRC(b3cc5c8f) SHA1(02d9511cf71e4a0d6ca8fd9a1ef2c79b0d001824) ) /*  uses a standard PGM bios with the startup logos hacked out */
	ROM_LOAD16_WORD_SWAP( "dd v100.bin",  0x100000, 0x200000, CRC(7da0c1e4) SHA1(aca2fe35ba0ab3628900fa2aba2d22fc4fd7046d) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASE00 )
	/* no external protection rom */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom",  0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* same as standard PGM bios */
	ROM_LOAD( "t04401w064.u19",0x400000, 0x800000, CRC(3a95f19c) SHA1(fd3c47cf0b8b1e20c6bec4be68a089fc8bbf4dbe) ) /* text-1 */
	
	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1c00000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a04401w064.u7",  0x0000000, 0x0800000, CRC(ed229794) SHA1(1cf1863495a18c7c7d277a9be43ec116b00960b0) )
	ROM_LOAD( "a04402w064.u8",  0x0800000, 0x0800000, CRC(752167b0) SHA1(c33c3398dd8e479c9d5bd348924958a6aecbf0fc) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b04401w064.u1",  0x0000000, 0x0800000, CRC(8cbff066) SHA1(eef1cd566bc70ebf45f047e56026803d5c1dac43) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* same as standard PGM bios */
	ROM_LOAD( "m04401b032.u17",  0x400000, 0x400000, CRC(5a0dbd76) SHA1(06ab202f6bd5ebfb35b9d8cc7a8fb83ec8840659) )
ROM_END

/* this expects Magic values in NVRAM to boot */
ROM_START( ddp3blk )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "ddp3_bios.u37",    0x00000, 0x080000, CRC(b3cc5c8f) SHA1(02d9511cf71e4a0d6ca8fd9a1ef2c79b0d001824) ) /* uses a standard PGM bios with the startup logos hacked out */
	ROM_LOAD16_WORD_SWAP( "ddb10.u45",  0x100000, 0x200000, CRC(72b35510) SHA1(9a432e5e1ebe61aafd737b6acc905653e5af0d38) )

	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASE00 )
	/* no external protection rom */

	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom",  0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* same as standard PGM bios */
	ROM_LOAD( "t04401w064.u19",0x400000, 0x800000, CRC(3a95f19c) SHA1(fd3c47cf0b8b1e20c6bec4be68a089fc8bbf4dbe) ) /* text-1 */
	
	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x1c00000, REGION_GFX3, ROMREGION_DISPOSE ) /* Sprite Colour Data */
	ROM_LOAD( "a04401w064.u7",  0x0000000, 0x0800000, CRC(ed229794) SHA1(1cf1863495a18c7c7d277a9be43ec116b00960b0) )
	ROM_LOAD( "a04402w064.u8",  0x0800000, 0x0800000, CRC(752167b0) SHA1(c33c3398dd8e479c9d5bd348924958a6aecbf0fc) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "b04401w064.u1",  0x0000000, 0x0800000, CRC(8cbff066) SHA1(eef1cd566bc70ebf45f047e56026803d5c1dac43) )

	ROM_REGION( 0x1000000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom",    0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* same as standard PGM bios */
	ROM_LOAD( "m04401b032.u17",  0x400000, 0x400000, CRC(5a0dbd76) SHA1(06ab202f6bd5ebfb35b9d8cc7a8fb83ec8840659) )
ROM_END

ROM_START( py2k2 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.rom",  0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) )  /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "y2k2_m-101xx.u1", 0x100000, 0x200000, CRC(c47795f1) SHA1(5be4af4275571932d7740c3ea0857a1f58a3f6d9) ) /* 68k (encrypted) 2nd half empty... */

    ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

	ROM_REGION( 0x480000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	/* no extra tilemap rom */

	ROM_REGION( 0x480000/5*8, REGION_GFX2, ROMREGION_DISPOSE ) /* Region for 32x32 BG Tiles */
	/* 32x32 Tile Data is put here for easier Decoding */

	ROM_REGION( 0x2000000, REGION_GFX3, 0 ) /* Sprite Colour Data */
	ROM_LOAD( "y2k2_a1100.u6",    0x0000000, 0x0800000, CRC(e32ce499) SHA1(f84c7daa55c25a05da467b5654ebf432b7ce1754) )
	ROM_LOAD( "y2k2_a1101.u7",    0x0800000, 0x0800000, CRC(4e7568bc) SHA1(bf9cc453191bd5ec9fbcce62891809f253a44267) )
	ROM_LOAD( "y2k2_a1102.u8",    0x1000000, 0x0800000, CRC(6da7c143) SHA1(9408ba7722bfc8013f851aadea5e2819f5263129) )
	ROM_LOAD( "y2k2_a1103.u9",    0x1800000, 0x0800000, CRC(0ebebfdc) SHA1(4faad7f97c7e734f179ec934a37e75d8d6adccf4) )

	ROM_REGION( 0x1000000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */
	ROM_LOAD( "y2k2_b1100.u4",    0x0000000, 0x0800000,  CRC(fa53d6f6) SHA1(c2da55f4b7e721fa1c63bd7f9528f261643164e8) )
	ROM_LOAD( "y2k2_b1101.u5",    0x0800000, 0x0800000, CRC(001e4c81) SHA1(21119055f8fd7f831529e73ff9c97bca3987a1dc))

	ROM_REGION( 0x880000, REGION_SOUND1, 0 ) /* Samples - (8 bit mono 11025Hz) - */
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "y2k2_m1100.u3", 0x400000, 0x200000, CRC(fb1515f8) SHA1(90e5e5bfdac9a460445bf224952e4a536888dc1b) )
ROM_END

/*

Do Donpachi II
Cave, 2001

This is a PGM cart containing not a lot....
5x SOP44 mask ROMs (4x 64M, 1x 32M)
2x EPROMs (1x 4M, 1x 16M)
2x PALs (labelled FN U14 and FN U15)
1x custom IGS027A (QFP120)
3x RAMs WINBOND W24257AJ-8N
Some logic IC's, resistors, caps etc.

*/

/*
  DoDonPachi II - Bee Storm: current MAME sets. The internal ROMs of the
  IGS027A were dumped for China and Japan (they differ only by the byte
  at 0x2882, the region); the others are taken to be the same.
*/

#define DDP2_ASIC027( name, crc, sha ) \
	ROM_REGION( 0x4000, REGION_CPU3, 0 ) /* ARM protection ASIC - internal ROM */ \
	ROM_LOAD( name, 0x000000, 0x04000, CRC(crc) SHA1(sha) )

#define DDP2_PROGRAM( name, crc, sha ) \
	ROM_REGION( 0x600000, REGION_CPU1, 0 ) /* 68000 Code */ \
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */ \
	ROM_LOAD16_WORD_SWAP( name, 0x100000, 0x200000, CRC(crc) SHA1(sha) ) \
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */

#define DDP2_PROGRAM_102	DDP2_PROGRAM( "v102.u8",     5a9ea040, 51eaec46c368f7cfc5245e64896092f52b1193e0 )	/* 09/10/01 */
#define DDP2_PROGRAM_101	DDP2_PROGRAM( "v101_16m.u8", 5e5786fd, c6fc2956b5dc6a97c0d7d808a8c58aa21fa023b9 )	/* 07/10/01 */
#define DDP2_PROGRAM_100	DDP2_PROGRAM( "v100_u8.u8",  0c8aa8ea, 57e33224622607a1df8daabf26ba063cf8a6d3fc )	/* 05/21/01 */

#define DDP2_ASIC027_CHINA		DDP2_ASIC027( "ddp2_igs027a_china.bin",     8c566319, bb001d8ada56bf446f9ab88e00936501652daf11 )
#define DDP2_ASIC027_TAIWAN		DDP2_ASIC027( "ddp2_igs027a_taiwan.bin",    1dd34bdc, 4f2ee38ee37d5cc63b2a63ef51bd392e4f18d836 )
#define DDP2_ASIC027_JAPAN		DDP2_ASIC027( "ddp2_igs027a_japan.bin",     742d34d2, 4491c08f3cefef2933ad5a741f4bb05cc2f3e1a0 )
#define DDP2_ASIC027_KOREA		DDP2_ASIC027( "ddp2_igs027a_korea.bin",     e5a81c17, cfe4e28a44a1b3a5c1c9e303941b335dbde7dd8d )
#define DDP2_ASIC027_HONG_KONG	DDP2_ASIC027( "ddp2_igs027a_hong_kong.bin", a7d1cace, b9391da52c8234ca0182484f33b5242827c51c76 )
#define DDP2_ASIC027_WORLD		DDP2_ASIC027( "ddp2_igs027a_world.bin",     3654e20b, e00ef1d51efe66354e3eaf4750d9d819c74ddfbf )

#define DDP2_COMMON_ROMS \
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 ) /* Protection Data (encrypted external ARM data) */ \
	ROM_LOAD( "v100_210.u23", 0x000000, 0x20000, CRC(06c3dd29) SHA1(20c9479f158467fc2037dcf162b6c6be18c91d46) ) \
	ROM_REGION( 0xc00000, REGION_GFX1, 0 ) /* 8x8 Text Tiles + 32x32 BG Tiles */ \
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */ \
	ROM_LOAD( "pgm_t1300.u21", 0x400000, 0x800000, CRC(e748f0cb) SHA1(5843bee3a17c33648ce904af2b98c6a90aff7393) ) \
	ROM_REGION( 0xc00000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */ \
	ROM_REGION( 0x1000000, REGION_GFX3, 0 ) /* Sprite Colour Data */ \
	ROM_LOAD( "pgm_a1300.u1", 0x0000000, 0x0800000, CRC(fc87a405) SHA1(115c21ecc56997652e527c92654076870bc9fa51) ) /* FIXED BITS (xxxxxxxx1xxxxxxx) */ \
	ROM_LOAD( "pgm_a1301.u2", 0x0800000, 0x0800000, CRC(0c8520da) SHA1(390317857ae5baa94a4cc042874b00a811f06a63) ) /* FIXED BITS (xxxxxxxx1xxxxxxx) */ \
	ROM_REGION( 0x0800000, REGION_GFX4, 0 ) /* Sprite Masks + Colour Indexes */ \
	ROM_LOAD( "pgm_b1300.u7", 0x0000000, 0x0800000, CRC(ef646604) SHA1(d737ff513792962f18df88c2caa9dd71de449079) ) \
	ROM_REGION( 0x800000, REGION_SOUND1, ROMREGION_ERASE00 ) /* Samples - (8 bit mono 11025Hz) - */ \
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */ \
	ROM_LOAD( "pgm_m1300.u5", 0x400000, 0x400000, CRC(82d4015d) SHA1(d4cdc1aec1c97cf23ff7a20ccaad822962e66ffa) )

#define DDP2_SET( name, program, asic ) \
ROM_START( name ) \
	program \
	asic \
	DDP2_COMMON_ROMS \
ROM_END

DDP2_SET( ddp2,      DDP2_PROGRAM_102, DDP2_ASIC027_WORLD )
DDP2_SET( ddp2101,   DDP2_PROGRAM_101, DDP2_ASIC027_WORLD )
DDP2_SET( ddp2100,   DDP2_PROGRAM_100, DDP2_ASIC027_WORLD )
DDP2_SET( ddp2hk,    DDP2_PROGRAM_102, DDP2_ASIC027_HONG_KONG )
DDP2_SET( ddp2101hk, DDP2_PROGRAM_101, DDP2_ASIC027_HONG_KONG )
DDP2_SET( ddp2100hk, DDP2_PROGRAM_100, DDP2_ASIC027_HONG_KONG )
DDP2_SET( ddp2k,     DDP2_PROGRAM_102, DDP2_ASIC027_KOREA )
DDP2_SET( ddp2101k,  DDP2_PROGRAM_101, DDP2_ASIC027_KOREA )
DDP2_SET( ddp2100k,  DDP2_PROGRAM_100, DDP2_ASIC027_KOREA )
DDP2_SET( ddp2j,     DDP2_PROGRAM_102, DDP2_ASIC027_JAPAN )
DDP2_SET( ddp2101j,  DDP2_PROGRAM_101, DDP2_ASIC027_JAPAN )
DDP2_SET( ddp2100j,  DDP2_PROGRAM_100, DDP2_ASIC027_JAPAN )
DDP2_SET( ddp2t,     DDP2_PROGRAM_102, DDP2_ASIC027_TAIWAN )
DDP2_SET( ddp2101t,  DDP2_PROGRAM_101, DDP2_ASIC027_TAIWAN )
DDP2_SET( ddp2100t,  DDP2_PROGRAM_100, DDP2_ASIC027_TAIWAN )
DDP2_SET( ddp2c,     DDP2_PROGRAM_102, DDP2_ASIC027_CHINA )
DDP2_SET( ddp2101c,  DDP2_PROGRAM_101, DDP2_ASIC027_CHINA )
DDP2_SET( ddp2100c,  DDP2_PROGRAM_100, DDP2_ASIC027_CHINA )

/* Knights of Valour 2 (Plus), Martial Masters, Dragon World 2001 / Pretty Chance: current MAME sets */

ROM_START( kov2 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v107_u18.u18", 0x100000, 0x400000, CRC(661a5b2c) SHA1(125054fabc93d4f4cba869c3e6adf863650d30cf)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2_v100_hongkong.asic", 0x000000, 0x004000, CRC(e0d7679f) SHA1(e1c2d127eba4ddbeb8ad173c55b90ac1467e1ca8)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v102_u19.u19", 0x000000, 0x200000, CRC(462e2980) SHA1(3da7c3d2c65b59f50c78be1c25922b71d40f6080)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u27", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2106 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v106_u18.u18", 0x100000, 0x400000, CRC(40051ad9) SHA1(ba2ddf267fe688d5dfed575aeeccbab10135b37b)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2_v100_hongkong.asic", 0x000000, 0x004000, CRC(e0d7679f) SHA1(e1c2d127eba4ddbeb8ad173c55b90ac1467e1ca8)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v102_u19.u19", 0x000000, 0x200000, CRC(462e2980) SHA1(3da7c3d2c65b59f50c78be1c25922b71d40f6080)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u27", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2104 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v104_u18.u18", 0x100000, 0x400000, CRC(0fdb050b) SHA1(8ac704459e1a17d0956dd3529e81b6bcd8abf361)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2_v100_hongkong.asic", 0x000000, 0x004000, CRC(e0d7679f) SHA1(e1c2d127eba4ddbeb8ad173c55b90ac1467e1ca8)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v102_u19.u19", 0x000000, 0x200000, CRC(462e2980) SHA1(3da7c3d2c65b59f50c78be1c25922b71d40f6080)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u27", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2103 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v103_u18.u18", 0x100000, 0x400000, CRC(98c32f76) SHA1(ec7e35e8071bb7097e415493be4e40be0ca19fd6)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2_v100_hongkong.asic", 0x000000, 0x004000, CRC(e0d7679f) SHA1(e1c2d127eba4ddbeb8ad173c55b90ac1467e1ca8)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v101_u19.u19", 0x000000, 0x200000, CRC(8c35f2fe) SHA1(d4858f97fcfad0f342fccbc9cf1590276cc3c69c)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u27", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov21022 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v102_u18.u18", 0x100000, 0x400000, CRC(a2489c37) SHA1(77ea7cdec211848296dafd45bee1d042133ea2a6)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2_v100_hongkong.asic", 0x000000, 0x004000, CRC(e0d7679f) SHA1(e1c2d127eba4ddbeb8ad173c55b90ac1467e1ca8)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v102_u19.u19", 0x000000, 0x200000, CRC(462e2980) SHA1(3da7c3d2c65b59f50c78be1c25922b71d40f6080)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u27", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2102 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v102_u18.u18", 0x100000, 0x400000, CRC(a2489c37) SHA1(77ea7cdec211848296dafd45bee1d042133ea2a6)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2_v100_hongkong.asic", 0x000000, 0x004000, CRC(e0d7679f) SHA1(e1c2d127eba4ddbeb8ad173c55b90ac1467e1ca8)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v101_u19.u19", 0x000000, 0x200000, CRC(8c35f2fe) SHA1(d4858f97fcfad0f342fccbc9cf1590276cc3c69c)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u27", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2101 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v101_u18.u18", 0x100000, 0x400000, CRC(c9926f35) SHA1(a9c72d0c5d239164107894c7d3fffe4af29ed201)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2_v100_hongkong.asic", 0x000000, 0x004000, CRC(e0d7679f) SHA1(e1c2d127eba4ddbeb8ad173c55b90ac1467e1ca8)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v101_u19.u19", 0x000000, 0x200000, CRC(8c35f2fe) SHA1(d4858f97fcfad0f342fccbc9cf1590276cc3c69c)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u27", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2100 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v100_u18.u18", 0x100000, 0x400000, CRC(86205879) SHA1(f73d5b70b41d39be1cac75e474b025de2cce0b01)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2_v100_hongkong.asic", 0x000000, 0x004000, CRC(e0d7679f) SHA1(e1c2d127eba4ddbeb8ad173c55b90ac1467e1ca8)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v100_u19.u19", 0x000000, 0x200000, CRC(edd59922) SHA1(09b14f20f685944a93292c83e5830849aade42c9)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u27", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2p )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v205_32m.u8", 0x100000, 0x400000, CRC(3a2cc0de) SHA1(d7511478b34bfb03b2fb5b8268b60502d05b9414)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2p_igs027a_china.bin", 0x000000, 0x004000, CRC(19a0bd95) SHA1(83e9f22512832a51d41c588debe8be7adb3b1df7)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v200_16m.u23", 0x000000, 0x200000, CRC(16a0c11f) SHA1(ce449cef76ebd5657d49b57951e2eb0f132e203e)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u21", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2p204 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v204_32m.u8", 0x100000, 0x400000, CRC(583e0650) SHA1(2e5656dd9c6cba9f84af9baa3f5f70cdccf9db47)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2p_igs027a_china.bin", 0x000000, 0x004000, CRC(19a0bd95) SHA1(83e9f22512832a51d41c588debe8be7adb3b1df7)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v200_16m.u23", 0x000000, 0x200000, CRC(16a0c11f) SHA1(ce449cef76ebd5657d49b57951e2eb0f132e203e)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u21", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2p203 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v203_32m.u8", 0x100000, 0x400000, CRC(11416886) SHA1(00088165893ed0b5fb8bbac3def0edeb9ff0c4fd)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2p_igs027a_china.bin", 0x000000, 0x004000, CRC(19a0bd95) SHA1(83e9f22512832a51d41c588debe8be7adb3b1df7)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v200_16m.u23", 0x000000, 0x200000, CRC(16a0c11f) SHA1(ce449cef76ebd5657d49b57951e2eb0f132e203e)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u21", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2p202 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v202_32m.u8", 0x100000, 0x400000, CRC(e9b5aa0c) SHA1(39a776c8501e8557d305cfa56c997f9adeb6bcd2)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2p_igs027a_china.bin", 0x000000, 0x004000, CRC(19a0bd95) SHA1(83e9f22512832a51d41c588debe8be7adb3b1df7)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v200_16m.u23", 0x000000, 0x200000, CRC(16a0c11f) SHA1(ce449cef76ebd5657d49b57951e2eb0f132e203e)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u21", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( kov2p200 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v200_32m.u8", 0x100000, 0x400000, CRC(9a09fd61) SHA1(690a0b323e1f275a08ba84febf93bf8edc2d0802)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kov2p_igs027a_china.bin", 0x000000, 0x004000, CRC(19a0bd95) SHA1(83e9f22512832a51d41c588debe8be7adb3b1df7)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v200_16m.u23", 0x000000, 0x200000, CRC(16a0c11f) SHA1(ce449cef76ebd5657d49b57951e2eb0f132e203e)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1200.u21", 0x400000, 0x800000, CRC(d7e26609) SHA1(bdad810f82fcf1d50a8791bdc495374ec5a309c6)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2200000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1200.u1", 0x000000, 0x800000, CRC(ceeb81d8) SHA1(5476729443fc1bc9593ae10fbf7cbc5d7290b017)  )
	ROM_LOAD( "pgm_a1201.u4", 0x800000, 0x800000, CRC(21063ca7) SHA1(cf561b44902425a920d5cbea5bf65dd9530b2289)  )
	ROM_LOAD( "pgm_a1202.u6", 0x1000000, 0x800000, CRC(4bb92fae) SHA1(f0b6d72ed425de1c69dc8f8d5795ea760a4a59b0)  )
	ROM_LOAD( "pgm_a1203.u8", 0x1800000, 0x800000, CRC(e73cb627) SHA1(4c6e48b845a5d1e8f9899010fbf273d54c2b8899)  )
	ROM_LOAD( "pgm_a1204.u10", 0x2000000, 0x200000, CRC(14b4b5bb) SHA1(d7db5740eec971f2782fb2885ee3af8f2a796550)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1200.u5", 0x000000, 0x800000, CRC(bed7d994) SHA1(019dfba8154256d64cd249eb0fa4c451edce34b8)  )
	ROM_LOAD( "pgm_b1201.u7", 0x800000, 0x800000, CRC(f251eb57) SHA1(56a5fc14ab7822f83379cecb26638e5bb266349a)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1200.u3", 0x800000, 0x800000, CRC(b0d88720) SHA1(44ab137e3f8e15b7cb5697ffbd9b1143d8210c4f)  )
ROM_END

ROM_START( martmast )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v104_32m.u9", 0x100000, 0x400000, CRC(cfd9dff4) SHA1(328eaf6ac49a73265ee4e0f992b1b1312f49877b)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "martial_masters_v102_usa.asic", 0x000000, 0x004000, CRC(a6c0828c) SHA1(0a5bda56dca264c3c7ff7698b8f699563f203c4d)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v102_16m.u10", 0x000000, 0x200000, CRC(18b745e6) SHA1(7bcb58dd3a2d6072f492cf0dd7181cb061c1f49d)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1000.u3", 0x400000, 0x800000, CRC(bbf879b5) SHA1(bd9a6aea34ad4001e89e62ff4b7a2292eb833c00)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2400000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1000.u3", 0x000000, 0x800000, CRC(43577ac8) SHA1(6eea8b455985d5bac74dcc9943cdc3c0902de6cc)  )
	ROM_LOAD( "pgm_a1001.u4", 0x800000, 0x800000, CRC(fe7a476f) SHA1(a8c7f1f0dd3e53141aed6d927eb88a3ceebb81e4)  )
	ROM_LOAD( "pgm_a1002.u6", 0x1000000, 0x800000, CRC(62e33d38) SHA1(96163d583e25073594f8413ce263e56b66bd69a1)  )
	ROM_LOAD( "pgm_a1003.u8", 0x1800000, 0x800000, CRC(b2c4945a) SHA1(7b18287a2db56db3651cfd4deb607af53522fefd)  )
	ROM_LOAD( "pgm_a1004.u10", 0x2000000, 0x400000, CRC(9fd3f5fd) SHA1(057531f91062be51589c6cf8f4170089b9be6380)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1000.u9", 0x000000, 0x800000, CRC(c5961f6f) SHA1(a68060b10edbd084cbde79d2ed1c9084777beb10)  )
	ROM_LOAD( "pgm_b1001.u11", 0x800000, 0x800000, CRC(0b7e1c06) SHA1(545e15e0087f8621d593fecd8b4013f7ca311686)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1000.u5", 0x400000, 0x800000, CRC(ed407ae8) SHA1(a6e9c09b39c13e8fb7fbc89fa9f823cbeb66e901)  )
	ROM_LOAD( "pgm_m1001.u7", 0xc00000, 0x400000, CRC(662d2d48) SHA1(2fcc3099d9c04456cae3b13035fb28eaf709e7d8)  )
ROM_END

ROM_START( martmast104c )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v104_32m.u9", 0x100000, 0x400000, CRC(cfd9dff4) SHA1(328eaf6ac49a73265ee4e0f992b1b1312f49877b)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "martial_masters_v101_cn.asic", 0x000000, 0x004000, CRC(b3e25b7d) SHA1(6147d7ee2e11636521df1bb96ed5da8ad21b2a57)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v102_16m.u10", 0x000000, 0x200000, CRC(18b745e6) SHA1(7bcb58dd3a2d6072f492cf0dd7181cb061c1f49d)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1000.u3", 0x400000, 0x800000, CRC(bbf879b5) SHA1(bd9a6aea34ad4001e89e62ff4b7a2292eb833c00)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2400000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1000.u3", 0x000000, 0x800000, CRC(43577ac8) SHA1(6eea8b455985d5bac74dcc9943cdc3c0902de6cc)  )
	ROM_LOAD( "pgm_a1001.u4", 0x800000, 0x800000, CRC(fe7a476f) SHA1(a8c7f1f0dd3e53141aed6d927eb88a3ceebb81e4)  )
	ROM_LOAD( "pgm_a1002.u6", 0x1000000, 0x800000, CRC(62e33d38) SHA1(96163d583e25073594f8413ce263e56b66bd69a1)  )
	ROM_LOAD( "pgm_a1003.u8", 0x1800000, 0x800000, CRC(b2c4945a) SHA1(7b18287a2db56db3651cfd4deb607af53522fefd)  )
	ROM_LOAD( "pgm_a1004.u10", 0x2000000, 0x400000, CRC(9fd3f5fd) SHA1(057531f91062be51589c6cf8f4170089b9be6380)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1000.u9", 0x000000, 0x800000, CRC(c5961f6f) SHA1(a68060b10edbd084cbde79d2ed1c9084777beb10)  )
	ROM_LOAD( "pgm_b1001.u11", 0x800000, 0x800000, CRC(0b7e1c06) SHA1(545e15e0087f8621d593fecd8b4013f7ca311686)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1000.u5", 0x400000, 0x800000, CRC(ed407ae8) SHA1(a6e9c09b39c13e8fb7fbc89fa9f823cbeb66e901)  )
	ROM_LOAD( "pgm_m1001.u7", 0xc00000, 0x400000, CRC(662d2d48) SHA1(2fcc3099d9c04456cae3b13035fb28eaf709e7d8)  )
ROM_END

ROM_START( martmast103c )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v103_32m.u9", 0x100000, 0x400000, CRC(df5ffbe9) SHA1(cd37900b3741707f81077ca07565997031409131)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "martial_masters_v101_cn.asic", 0x000000, 0x004000, CRC(b3e25b7d) SHA1(6147d7ee2e11636521df1bb96ed5da8ad21b2a57)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v102_16m.u10", 0x000000, 0x200000, CRC(18b745e6) SHA1(7bcb58dd3a2d6072f492cf0dd7181cb061c1f49d)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1000.u3", 0x400000, 0x800000, CRC(bbf879b5) SHA1(bd9a6aea34ad4001e89e62ff4b7a2292eb833c00)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2400000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1000.u3", 0x000000, 0x800000, CRC(43577ac8) SHA1(6eea8b455985d5bac74dcc9943cdc3c0902de6cc)  )
	ROM_LOAD( "pgm_a1001.u4", 0x800000, 0x800000, CRC(fe7a476f) SHA1(a8c7f1f0dd3e53141aed6d927eb88a3ceebb81e4)  )
	ROM_LOAD( "pgm_a1002.u6", 0x1000000, 0x800000, CRC(62e33d38) SHA1(96163d583e25073594f8413ce263e56b66bd69a1)  )
	ROM_LOAD( "pgm_a1003.u8", 0x1800000, 0x800000, CRC(b2c4945a) SHA1(7b18287a2db56db3651cfd4deb607af53522fefd)  )
	ROM_LOAD( "pgm_a1004.u10", 0x2000000, 0x400000, CRC(9fd3f5fd) SHA1(057531f91062be51589c6cf8f4170089b9be6380)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1000.u9", 0x000000, 0x800000, CRC(c5961f6f) SHA1(a68060b10edbd084cbde79d2ed1c9084777beb10)  )
	ROM_LOAD( "pgm_b1001.u11", 0x800000, 0x800000, CRC(0b7e1c06) SHA1(545e15e0087f8621d593fecd8b4013f7ca311686)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1000.u5", 0x400000, 0x800000, CRC(ed407ae8) SHA1(a6e9c09b39c13e8fb7fbc89fa9f823cbeb66e901)  )
	ROM_LOAD( "pgm_m1001.u7", 0xc00000, 0x400000, CRC(662d2d48) SHA1(2fcc3099d9c04456cae3b13035fb28eaf709e7d8)  )
ROM_END

ROM_START( martmast102c )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "mm_v102_u9.u9", 0x100000, 0x400000, CRC(bb24b92a) SHA1(442cb9e3f51727be82f71c078c5c3e49dc1a23f0)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "martial_masters_v101_cn.asic", 0x000000, 0x004000, CRC(b3e25b7d) SHA1(6147d7ee2e11636521df1bb96ed5da8ad21b2a57)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "mm_v101_u10.u10", 0x000000, 0x400000, CRC(41b9497c) SHA1(a941abbb938fb769112eaad374cc513a71aaa556)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t1000.u3", 0x400000, 0x800000, CRC(bbf879b5) SHA1(bd9a6aea34ad4001e89e62ff4b7a2292eb833c00)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x2400000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a1000.u3", 0x000000, 0x800000, CRC(43577ac8) SHA1(6eea8b455985d5bac74dcc9943cdc3c0902de6cc)  )
	ROM_LOAD( "pgm_a1001.u4", 0x800000, 0x800000, CRC(fe7a476f) SHA1(a8c7f1f0dd3e53141aed6d927eb88a3ceebb81e4)  )
	ROM_LOAD( "pgm_a1002.u6", 0x1000000, 0x800000, CRC(62e33d38) SHA1(96163d583e25073594f8413ce263e56b66bd69a1)  )
	ROM_LOAD( "pgm_a1003.u8", 0x1800000, 0x800000, CRC(b2c4945a) SHA1(7b18287a2db56db3651cfd4deb607af53522fefd)  )
	ROM_LOAD( "pgm_a1004.u10", 0x2000000, 0x400000, CRC(9fd3f5fd) SHA1(057531f91062be51589c6cf8f4170089b9be6380)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "pgm_b1000.u9", 0x000000, 0x800000, CRC(c5961f6f) SHA1(a68060b10edbd084cbde79d2ed1c9084777beb10)  )
	ROM_LOAD( "pgm_b1001.u11", 0x800000, 0x800000, CRC(0b7e1c06) SHA1(545e15e0087f8621d593fecd8b4013f7ca311686)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m1000.u5", 0x400000, 0x800000, CRC(ed407ae8) SHA1(a6e9c09b39c13e8fb7fbc89fa9f823cbeb66e901)  )
	ROM_LOAD( "pgm_m1001.u7", 0xc00000, 0x400000, CRC(662d2d48) SHA1(2fcc3099d9c04456cae3b13035fb28eaf709e7d8)  )
ROM_END

ROM_START( dw2001 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "dw2001_u22.u22", 0x100000, 0x080000, CRC(5cabed92) SHA1(d513e353c5c4695b16228e0bda9388c396aa4a81)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, ROMREGION_ERASEFF )
	ROM_LOAD( "dw2001_igs027a_japan.bin", 0x000000, 0x004000, CRC(3a79159b) SHA1(0d693c798ce24c6a749669be8c7b1e4633409e49)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASEFF )
	ROM_LOAD( "dw2001_u12.u12", 0x000000, 0x080000, CRC(973db1ab) SHA1(cc35e1a8534fa5d59d888f530769bae4e08c62ca) ) /* external ARM data ROM (encrypted ) */
	ROM_REGION( 0x780000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "dw2001_u11.u11", 0x400000, 0x200000, CRC(b27cf093) SHA1(7c5736a3d72b89742da1c92b2604d66e48b95e56)  )
	ROM_REGION( 0x780000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x400000, REGION_GFX3, 0 )
	ROM_LOAD( "dw2001_u2.u2", 0x000000, 0x200000, CRC(d11c733c) SHA1(8faad32e8e215631a2263bdd51a9ae434540d028)  )
	ROM_LOAD( "dw2001_u3.u3", 0x200000, 0x200000, CRC(1435aef2) SHA1(582eb9f6415c89418401be7ebad041adeb600515)  )
	ROM_REGION( 0x200000, REGION_GFX4, 0 )
	ROM_LOAD( "dw2001_u9.u9", 0x000000, 0x200000, CRC(ccbca572) SHA1(4d3512e82cb65e5cdfcc6cb18deec9f4a6dd350a)  )
	ROM_REGION( 0x400000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "dw2001_u7.u7", 0x200000, 0x200000, CRC(4ea62f21) SHA1(318f8a1ff5d4ff029a1c4133fe7acc2fc185d112)  )
ROM_END

ROM_START( dwpc )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "dwpc_v110cn_u22.u22", 0x100000, 0x080000, CRC(64f22362) SHA1(5f7c58498ae5cbec1c36eaa65c75287c36b6bd52)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, ROMREGION_ERASEFF )
	ROM_LOAD( "dw2001_igs027a_japan.bin", 0x000000, 0x004000, BAD_DUMP CRC(3a79159b) SHA1(0d693c798ce24c6a749669be8c7b1e4633409e49)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASEFF )
	ROM_LOAD( "dwpc_v110cn_u12.u12", 0x000000, 0x080000, CRC(5bb1ee6a) SHA1(7844e7eb8c10a5aeb18c6057d9dc2fee7ff822ba) ) /* external ARM data ROM (encrypted ) */
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "dwpc_v110cn_u11.u11", 0x400000, 0x400000, CRC(db219cb8) SHA1(8af5a8dac8db93a7720675c64212293d7eab106d)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x400000, REGION_GFX3, 0 )
	ROM_LOAD( "dwpc_v101xx_u2.u2", 0x000000, 0x200000, CRC(48b2f407) SHA1(9b3c0f315805aaca72c9dc3a35406f775856a8bb)  )
	ROM_LOAD( "dwpc_v101xx_u3.u3", 0x200000, 0x200000, CRC(3bb45a97) SHA1(5c5cd5a241ed25dbb83690cb879472b60cd03260)  )
	ROM_REGION( 0x200000, REGION_GFX4, 0 )
	ROM_LOAD( "dwpc_v101xx_u9.u9", 0x000000, 0x200000, CRC(481b89b1) SHA1(6a241dc3b4a53ce320f3f17e972ffffe46adda4f)  )
	ROM_REGION( 0x400000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "dwpc_v101xx_u7.u7", 0x200000, 0x200000, CRC(5cf9bada) SHA1(c5868a31e09e6909c724411a402d8964c29584fc)  )
ROM_END

ROM_START( dwpc101j )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "dwpc_v101jp_u22.u22", 0x100000, 0x080000, CRC(b93027c0) SHA1(602e5f651ccb63e6465ebd7762d8d2dcf7d54077)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, ROMREGION_ERASEFF )
	ROM_LOAD( "dw2001_igs027a_japan.bin", 0x000000, 0x004000, CRC(3a79159b) SHA1(0d693c798ce24c6a749669be8c7b1e4633409e49)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, ROMREGION_ERASEFF )
	ROM_LOAD( "dwpc_v100jp_u12.u12", 0x000000, 0x080000, CRC(0d112126) SHA1(2b569b8ef974d1d9906cc052eee63b869c8d4fa4) ) /* external ARM data ROM (encrypted ) */
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "dwpc_v100jp_u11.u11", 0x400000, 0x400000, CRC(c29d8831) SHA1(0ae93ef31fffc244111f636d47e5762d3ba23fe5)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x400000, REGION_GFX3, 0 )
	ROM_LOAD( "dwpc_v100jp_u2.u2", 0x000000, 0x200000, CRC(e7115763) SHA1(f1bf06e9434a3b962166849f51b9dc3a74d7f2a4)  )
	ROM_LOAD( "dwpc_v100jp_u3.u3", 0x200000, 0x200000, CRC(49c184a4) SHA1(320504adf596c38db56247e9cef02e7c7a363ccb)  )
	ROM_REGION( 0x200000, REGION_GFX4, 0 )
	ROM_LOAD( "dwpc_v100jp_u9.u9", 0x000000, 0x200000, CRC(412b9913) SHA1(52fc42a966575e02991aa92382b855744f44854a)  )
	ROM_REGION( 0x400000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "dwpc_v100jp_u7.u7", 0x200000, 0x200000, CRC(5cf9bada) SHA1(c5868a31e09e6909c724411a402d8964c29584fc)  )
ROM_END

ROM_START( dmnfrnt )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v105_16m.u5", 0x100000, 0x200000, CRC(bda083bd) SHA1(58d6438737a2c43aa8bbcb7f34fb51375b781b1c)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "dmnfrnt_igs027a.bin", 0x000000, 0x004000, NO_DUMP  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v105_32m.u26", 0x000000, 0x400000, CRC(c798c2ef) SHA1(91e364c33b935293fa765ca521cdb67ac45ec70f)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t04501w064.u29", 0x400000, 0x800000, CRC(900eaaac) SHA1(4033cb7b28fcadb92d5af3ea7fdd1c22747618fd)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a04501w064.u3", 0x000000, 0x800000, CRC(9741bea6) SHA1(e3e904249be228628c8c2bd3495cda23586dc048)  )
	ROM_LOAD( "igs_a04502w064.u4", 0x800000, 0x800000, CRC(e104f405) SHA1(124b3deed3e838f8bae6c7d78bdd788859597585)  )
	ROM_LOAD( "igs_a04503w064.u6", 0x1000000, 0x800000, CRC(bfd5cfe3) SHA1(fbe4c0a2987c2036df707b86597d78124ee2e665)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b04501w064.u9", 0x000000, 0x800000, CRC(29320b7d) SHA1(59c78805e666f912df201c34616744f46057937b)  )
	ROM_LOAD( "igs_b04502w016.u11", 0x800000, 0x200000, CRC(578c00e9) SHA1(14235cc8b0f8c7dd659512f017a2d4aacd91d89d)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w04501b064.u5", 0x400000, 0x800000, CRC(3ab58137) SHA1(b221f7e551ff0bfa3fd97b6ebedbac69442a66e9)  )
ROM_END

ROM_START( dmnfrnt103 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v103_16m.u5", 0x100000, 0x200000, CRC(2ddafb3d) SHA1(c7d22e007952459de6d23a42ce32aab67b493fc3)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "dmnfrnt_igs027a.bin", 0x000000, 0x004000, NO_DUMP  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v103_32m.u26", 0x000000, 0x400000, CRC(e78383a3) SHA1(7ae99e93489e79fb1e4240124d22b6002fb7fe18)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t04501w064.u29", 0x400000, 0x800000, CRC(900eaaac) SHA1(4033cb7b28fcadb92d5af3ea7fdd1c22747618fd)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a04501w064.u3", 0x000000, 0x800000, CRC(9741bea6) SHA1(e3e904249be228628c8c2bd3495cda23586dc048)  )
	ROM_LOAD( "igs_a04502w064.u4", 0x800000, 0x800000, CRC(e104f405) SHA1(124b3deed3e838f8bae6c7d78bdd788859597585)  )
	ROM_LOAD( "igs_a04503w064.u6", 0x1000000, 0x800000, CRC(bfd5cfe3) SHA1(fbe4c0a2987c2036df707b86597d78124ee2e665)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b04501w064.u9", 0x000000, 0x800000, CRC(29320b7d) SHA1(59c78805e666f912df201c34616744f46057937b)  )
	ROM_LOAD( "igs_b04502w016.u11", 0x800000, 0x200000, CRC(578c00e9) SHA1(14235cc8b0f8c7dd659512f017a2d4aacd91d89d)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w04501b064.u5", 0x400000, 0x800000, CRC(3ab58137) SHA1(b221f7e551ff0bfa3fd97b6ebedbac69442a66e9)  )
ROM_END

ROM_START( dmnfrnt102 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v102_16m.u5", 0x100000, 0x200000, CRC(3d4d481a) SHA1(95953b8f31343389405cc722b4177ff5adf67b62)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "dmnfrnt_igs027a.bin", 0x000000, 0x004000, NO_DUMP  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v101_32m.u26", 0x000000, 0x400000, CRC(93965281) SHA1(89da198aaa7ca759cb96b5f18859a477e55fd590)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t04501w064.u29", 0x400000, 0x800000, CRC(900eaaac) SHA1(4033cb7b28fcadb92d5af3ea7fdd1c22747618fd)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a04501w064.u3", 0x000000, 0x800000, CRC(9741bea6) SHA1(e3e904249be228628c8c2bd3495cda23586dc048)  )
	ROM_LOAD( "igs_a04502w064.u4", 0x800000, 0x800000, CRC(e104f405) SHA1(124b3deed3e838f8bae6c7d78bdd788859597585)  )
	ROM_LOAD( "igs_a04503w064.u6", 0x1000000, 0x800000, CRC(bfd5cfe3) SHA1(fbe4c0a2987c2036df707b86597d78124ee2e665)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b04501w064.u9", 0x000000, 0x800000, CRC(29320b7d) SHA1(59c78805e666f912df201c34616744f46057937b)  )
	ROM_LOAD( "igs_b04502w016.u11", 0x800000, 0x200000, CRC(578c00e9) SHA1(14235cc8b0f8c7dd659512f017a2d4aacd91d89d)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w04501b064.u5", 0x400000, 0x800000, CRC(3ab58137) SHA1(b221f7e551ff0bfa3fd97b6ebedbac69442a66e9)  )
ROM_END

ROM_START( dmnfrntpcb )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p02s.u42", 0x000000, 0x020000, CRC(78c15fa2) SHA1(885a6558e022602cc6f482ac9667ba9f61e75092)  )
	ROM_LOAD16_WORD_SWAP( "demon_front_v107kr_u43.u43", 0x100000, 0x200000, CRC(671d8a31) SHA1(a0c2af67d7c56b4b355883892a47640fc72408a1)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "dmnfrnt_igs027a.bin", 0x000000, 0x004000, NO_DUMP  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "demon_front_v107kr_u62.u62", 0x000000, 0x400000, CRC(cb94772e) SHA1(4213600be41fd9ea295dd308920b1d89b635724f)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t04501w064.u71", 0x400000, 0x800000, CRC(900eaaac) SHA1(4033cb7b28fcadb92d5af3ea7fdd1c22747618fd)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a04501w064.u30", 0x000000, 0x800000, CRC(9741bea6) SHA1(e3e904249be228628c8c2bd3495cda23586dc048)  )
	ROM_LOAD( "igs_a04502w064.u31", 0x800000, 0x800000, CRC(e104f405) SHA1(124b3deed3e838f8bae6c7d78bdd788859597585)  )
	ROM_LOAD( "igs_a04503w064.u32", 0x1000000, 0x800000, CRC(bfd5cfe3) SHA1(fbe4c0a2987c2036df707b86597d78124ee2e665)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b04501w064.u40", 0x000000, 0x800000, CRC(29320b7d) SHA1(59c78805e666f912df201c34616744f46057937b)  )
	ROM_LOAD( "igs_b04502w016.u41", 0x800000, 0x200000, CRC(578c00e9) SHA1(14235cc8b0f8c7dd659512f017a2d4aacd91d89d)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w04501b064.u8", 0x400000, 0x800000, CRC(3ab58137) SHA1(b221f7e551ff0bfa3fd97b6ebedbac69442a66e9)  )
ROM_END

ROM_START( theglad )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v101_u6.u6", 0x100000, 0x080000, CRC(f799e866) SHA1(dccc3c903357c40c3cf85ac0ae8fc12fb0f853a6)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "theglad_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "theglad_igs027a_v100_overseas.bin", 0x000188, 0x003e78, CRC(02fe6f52) SHA1(0b0ddf4507856cfc5b7d4ef7e4c5375254c2a024)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v107_u26.u26", 0x000000, 0x200000, CRC(f7c61357) SHA1(52d31c464dfc83c5371b078cb6b73c0d0e0d57e3)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t04601w64m.u33", 0x400000, 0x800000, CRC(e5dab371) SHA1(2e3c93958eb0326b6b84b95c2168626f26bbac76)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a04601w64m.u2", 0x000000, 0x800000, CRC(d9b2e004) SHA1(8e1882b800fe9f12d7d49303e7417ba5b6f8ef85)  )
	ROM_LOAD( "igs_a04602w64m.u4", 0x800000, 0x800000, CRC(14f22308) SHA1(7fad54704e8c97eab723f53dfb50fb3e7bb606d2)  )
	ROM_LOAD( "igs_a04603w64m.u6", 0x1000000, 0x800000, CRC(8f621e17) SHA1(b0f87f378e0115d0c95017ca0f1b0d508827a7c6)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b04601w64m.u11", 0x000000, 0x800000, CRC(ee72bccf) SHA1(73c25fe659f6c903447066e4ef83d2f580449d76)  )
	ROM_LOAD( "igs_b04602w32m.u12", 0x800000, 0x400000, CRC(7dba9c38) SHA1(a03d509274e8f6a500a7ebe2da5aab8bed4e7f2f)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w04601b64m.u1", 0x400000, 0x800000, CRC(5f15ddb3) SHA1(c38dcef8e06802a84e42a7fc9fa505475fc3ac65)  )
ROM_END

ROM_START( theglad104 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v100.u6", 0x100000, 0x080000, CRC(bcf3b172) SHA1(df7e2808c0341be0a59eefa852c857a3a919223e)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "theglad_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "theglad_igs027a_v100_overseas.bin", 0x000188, 0x003e78, BAD_DUMP CRC(02fe6f52) SHA1(0b0ddf4507856cfc5b7d4ef7e4c5375254c2a024)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v104_u26.u26", 0x000000, 0x200000, CRC(81b5df6d) SHA1(63ab9806be458cfe9e5561606fd200c599dcb527)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t04601w64m.u33", 0x400000, 0x800000, CRC(e5dab371) SHA1(2e3c93958eb0326b6b84b95c2168626f26bbac76)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a04601w64m.u2", 0x000000, 0x800000, CRC(d9b2e004) SHA1(8e1882b800fe9f12d7d49303e7417ba5b6f8ef85)  )
	ROM_LOAD( "igs_a04602w64m.u4", 0x800000, 0x800000, CRC(14f22308) SHA1(7fad54704e8c97eab723f53dfb50fb3e7bb606d2)  )
	ROM_LOAD( "igs_a04603w64m.u6", 0x1000000, 0x800000, CRC(8f621e17) SHA1(b0f87f378e0115d0c95017ca0f1b0d508827a7c6)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b04601w64m.u11", 0x000000, 0x800000, CRC(ee72bccf) SHA1(73c25fe659f6c903447066e4ef83d2f580449d76)  )
	ROM_LOAD( "igs_b04602w32m.u12", 0x800000, 0x400000, CRC(7dba9c38) SHA1(a03d509274e8f6a500a7ebe2da5aab8bed4e7f2f)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w04601b64m.u1", 0x400000, 0x800000, CRC(5f15ddb3) SHA1(c38dcef8e06802a84e42a7fc9fa505475fc3ac65)  )
ROM_END

ROM_START( theglad101 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v100.u6", 0x100000, 0x080000, CRC(bcf3b172) SHA1(df7e2808c0341be0a59eefa852c857a3a919223e)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "theglad_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "theglad_igs027a_v100_overseas.bin", 0x000188, 0x003e78, CRC(02fe6f52) SHA1(0b0ddf4507856cfc5b7d4ef7e4c5375254c2a024)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v101.u26", 0x000000, 0x200000, CRC(23faec02) SHA1(9065d55c2a14e6889e735a452bbc32530056645a)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t04601w64m.u33", 0x400000, 0x800000, CRC(e5dab371) SHA1(2e3c93958eb0326b6b84b95c2168626f26bbac76)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a04601w64m.u2", 0x000000, 0x800000, CRC(d9b2e004) SHA1(8e1882b800fe9f12d7d49303e7417ba5b6f8ef85)  )
	ROM_LOAD( "igs_a04602w64m.u4", 0x800000, 0x800000, CRC(14f22308) SHA1(7fad54704e8c97eab723f53dfb50fb3e7bb606d2)  )
	ROM_LOAD( "igs_a04603w64m.u6", 0x1000000, 0x800000, CRC(8f621e17) SHA1(b0f87f378e0115d0c95017ca0f1b0d508827a7c6)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b04601w64m.u11", 0x000000, 0x800000, CRC(ee72bccf) SHA1(73c25fe659f6c903447066e4ef83d2f580449d76)  )
	ROM_LOAD( "igs_b04602w32m.u12", 0x800000, 0x400000, CRC(7dba9c38) SHA1(a03d509274e8f6a500a7ebe2da5aab8bed4e7f2f)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w04601b64m.u1", 0x400000, 0x800000, CRC(5f15ddb3) SHA1(c38dcef8e06802a84e42a7fc9fa505475fc3ac65)  )
ROM_END

ROM_START( theglad100 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "u6.rom", 0x100000, 0x080000, CRC(14c85212) SHA1(8d2489708e176a2c460498a13173be01f645b79e)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "theglad_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "theglad_igs027a_older.bin", 0x000188, 0x003e78, BAD_DUMP CRC(02fe6f52) SHA1(0b0ddf4507856cfc5b7d4ef7e4c5375254c2a024)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "u2.rom", 0x000000, 0x200000, CRC(c7bcf2ae) SHA1(10bc012c83987f594d5375a51bc4be2e17568a81)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t04601w64m.u33", 0x400000, 0x800000, CRC(e5dab371) SHA1(2e3c93958eb0326b6b84b95c2168626f26bbac76)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a04601w64m.u2", 0x000000, 0x800000, CRC(d9b2e004) SHA1(8e1882b800fe9f12d7d49303e7417ba5b6f8ef85)  )
	ROM_LOAD( "igs_a04602w64m.u4", 0x800000, 0x800000, CRC(14f22308) SHA1(7fad54704e8c97eab723f53dfb50fb3e7bb606d2)  )
	ROM_LOAD( "igs_a04603w64m.u6", 0x1000000, 0x800000, CRC(8f621e17) SHA1(b0f87f378e0115d0c95017ca0f1b0d508827a7c6)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b04601w64m.u11", 0x000000, 0x800000, CRC(ee72bccf) SHA1(73c25fe659f6c903447066e4ef83d2f580449d76)  )
	ROM_LOAD( "igs_b04602w32m.u12", 0x800000, 0x400000, CRC(7dba9c38) SHA1(a03d509274e8f6a500a7ebe2da5aab8bed4e7f2f)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w04601b64m.u1", 0x400000, 0x800000, CRC(5f15ddb3) SHA1(c38dcef8e06802a84e42a7fc9fa505475fc3ac65)  )
ROM_END

ROM_START( thegladpcb )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "bios.u42", 0x000000, 0x020000, CRC(517cf7a2) SHA1(f5720b29e3be6ec22be03a768618cb2a1aa4ade7)  )
	ROM_LOAD16_WORD_SWAP( "v100_u43.u43", 0x100000, 0x080000, CRC(bcf3b172) SHA1(df7e2808c0341be0a59eefa852c857a3a919223e)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "thegladpcb_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "thegladpcb_igs027a_v100_japan.bin", 0x000188, 0x003e78, CRC(d7f06e2d) SHA1(9c3aca7a487f5329d84731e2c63d5ed591bf9d24)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v101_u62.u62", 0x000000, 0x200000, CRC(23faec02) SHA1(9065d55c2a14e6889e735a452bbc32530056645a)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.u72", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3)  )
	ROM_LOAD( "igs_t04601w64m.u71", 0x400000, 0x800000, CRC(e5dab371) SHA1(2e3c93958eb0326b6b84b95c2168626f26bbac76)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a04601w64m.u30", 0x000000, 0x800000, CRC(d9b2e004) SHA1(8e1882b800fe9f12d7d49303e7417ba5b6f8ef85)  )
	ROM_LOAD( "igs_a04602w64m.u31", 0x800000, 0x800000, CRC(14f22308) SHA1(7fad54704e8c97eab723f53dfb50fb3e7bb606d2)  )
	ROM_LOAD( "igs_a04603w64m.u32", 0x1000000, 0x800000, CRC(8f621e17) SHA1(b0f87f378e0115d0c95017ca0f1b0d508827a7c6)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b04601w64m.u40", 0x000000, 0x800000, CRC(ee72bccf) SHA1(73c25fe659f6c903447066e4ef83d2f580449d76)  )
	ROM_LOAD( "igs_b04602w32m.u41", 0x800000, 0x400000, CRC(7dba9c38) SHA1(a03d509274e8f6a500a7ebe2da5aab8bed4e7f2f)  )
	ROM_REGION( 0xe00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.u4", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8)  )
	ROM_LOAD( "igs_w04601b64m.u8", 0x400000, 0x800000, CRC(5f15ddb3) SHA1(c38dcef8e06802a84e42a7fc9fa505475fc3ac65)  )
	ROM_LOAD( "wave_u29.u29", 0xc00000, 0x200000, CRC(51acb395) SHA1(65a2ecd3de2ff782f2aa0f0f905f9b18323aea64)  )
ROM_END

ROM_START( thegladpcba )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "bios.u42", 0x000000, 0x020000, CRC(517cf7a2) SHA1(f5720b29e3be6ec22be03a768618cb2a1aa4ade7)  )
	ROM_LOAD16_WORD_SWAP( "v100_u43.u43", 0x100000, 0x080000, CRC(bcf3b172) SHA1(df7e2808c0341be0a59eefa852c857a3a919223e)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "thegladpcb_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "thegladpcb_igs027a_v100_japan.bin", 0x000188, 0x003e78, CRC(d7f06e2d) SHA1(9c3aca7a487f5329d84731e2c63d5ed591bf9d24)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v100_u62.u62", 0x000000, 0x200000, CRC(0f3f511e) SHA1(28dd8d27495cec86e968a3ea549c5b30513dbb6e)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.u72", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3)  )
	ROM_LOAD( "igs_t04601w64m.u71", 0x400000, 0x800000, CRC(e5dab371) SHA1(2e3c93958eb0326b6b84b95c2168626f26bbac76)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a04601w64m.u30", 0x000000, 0x800000, CRC(d9b2e004) SHA1(8e1882b800fe9f12d7d49303e7417ba5b6f8ef85)  )
	ROM_LOAD( "igs_a04602w64m.u31", 0x800000, 0x800000, CRC(14f22308) SHA1(7fad54704e8c97eab723f53dfb50fb3e7bb606d2)  )
	ROM_LOAD( "igs_a04603w64m.u32", 0x1000000, 0x800000, CRC(8f621e17) SHA1(b0f87f378e0115d0c95017ca0f1b0d508827a7c6)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b04601w64m.u40", 0x000000, 0x800000, CRC(ee72bccf) SHA1(73c25fe659f6c903447066e4ef83d2f580449d76)  )
	ROM_LOAD( "igs_b04602w32m.u41", 0x800000, 0x400000, CRC(7dba9c38) SHA1(a03d509274e8f6a500a7ebe2da5aab8bed4e7f2f)  )
	ROM_REGION( 0xe00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.u4", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8)  )
	ROM_LOAD( "igs_w04601b64m.u8", 0x400000, 0x800000, CRC(5f15ddb3) SHA1(c38dcef8e06802a84e42a7fc9fa505475fc3ac65)  )
	ROM_LOAD( "wave_u29.u29", 0xc00000, 0x200000, CRC(51acb395) SHA1(65a2ecd3de2ff782f2aa0f0f905f9b18323aea64)  )
ROM_END

ROM_START( svg )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "svg_v200_u30.u30", 0x100000, 0x080000, CRC(34c18f3f) SHA1(42d1edd0dcfaa5e44861c6a1d4cb24f51ba23de8)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "svg_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "svg_igs027a_v200_china.bin", 0x000188, 0x003e78, CRC(72b73169) SHA1(ffc0caea855ab4b01beb3aebd0bf17187c66c22c)  )
	ROM_REGION32_LE( 0x800000, REGION_USER1, 0 )
	ROM_LOAD( "epr.u26", 0x000000, 0x400000, CRC(46826ec8) SHA1(ad1daf6f615fb8d748ce7f98f19dd3bf22f79fba)  )
	ROM_LOAD( "epr.u36", 0x400000, 0x400000, CRC(fa5f3901) SHA1(8ab7c6763df4f752b50ed2197063f58046b32ddb)  )
	ROM_REGION( 0x780000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t05601w016.u29", 0x400000, 0x200000, CRC(03e110dc) SHA1(41c8f286e9303b24ba6235b341371c298226fb6a)  )
	ROM_REGION( 0x780000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1c00000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a05601w064.u3", 0x000000, 0x800000, CRC(ea6453e4) SHA1(b5c82edafa8008ad59b5f2219511947d078d446e)  )
	ROM_LOAD( "igs_a05602w064.u4", 0x800000, 0x800000, CRC(6d00621b) SHA1(55a4bc357e14b975b0234a9cd49e2224f509dad9)  )
	ROM_LOAD( "igs_a05603w064.u6", 0x1000000, 0x800000, CRC(7b71c64f) SHA1(bec7c7edf0634cf8351a54abb867c56af08ad2c3)  )
	ROM_LOAD( "igs_a05604w032.u8", 0x1800000, 0x400000, CRC(9452a567) SHA1(01fdb8e1f131603843ef4c49ab76d7a56b2d6414)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "igs_b05601w064.u9", 0x000000, 0x800000, CRC(35c0a489) SHA1(a7d5527da01f8eaa7499fb6785b57094521bce97)  )
	ROM_LOAD( "igs_b05602w064.u11", 0x800000, 0x800000, CRC(8aad3f85) SHA1(da6996d901d42b3a2ba7019ad014bb938a5e328b)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w05601b064.u5", 0x400000, 0x800000, CRC(bfe61a71) SHA1(e682ca8d57ca51c4d72f64fc091161f3dbdce871)  )
	ROM_LOAD( "igs_w05602b032.u7", 0xc00000, 0x400000, CRC(0685166d) SHA1(64dac49abd2a46d5fb58c678027aa5e23d672dc4)  )
ROM_END

ROM_START( svghk )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v101hk_u30.u30", 0x100000, 0x080000, CRC(8d0405e4) SHA1(b6175c9ffeaac531d28e7845cb34c673476e286a)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "svgpcb_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "svgcpb_igs027a_v100_japan.bin", 0x000188, 0x003e78, CRC(7a59da5d) SHA1(d67ba465db40ca716b4b901b1c8e762716fb954e)  )
	ROM_REGION32_LE( 0x800000, REGION_USER1, 0 )
	ROM_LOAD( "v101hk_u26.u26", 0x000000, 0x400000, CRC(42b0d5a9) SHA1(1dd2b6530f982dbb720e4c017fca7f90cf441f57)  )
	ROM_LOAD( "v101hk_u36.u36", 0x400000, 0x400000, CRC(bf15a47a) SHA1(822aadb222d4f0278b2e2375cb59d8b35667f5ef)  )
	ROM_REGION( 0x780000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t05601w016.u29", 0x400000, 0x200000, CRC(03e110dc) SHA1(41c8f286e9303b24ba6235b341371c298226fb6a)  )
	ROM_REGION( 0x780000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1c00000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a05601w064.u3", 0x000000, 0x800000, CRC(ea6453e4) SHA1(b5c82edafa8008ad59b5f2219511947d078d446e)  )
	ROM_LOAD( "igs_a05602w064.u4", 0x800000, 0x800000, CRC(6d00621b) SHA1(55a4bc357e14b975b0234a9cd49e2224f509dad9)  )
	ROM_LOAD( "igs_a05603w064.u6", 0x1000000, 0x800000, CRC(7b71c64f) SHA1(bec7c7edf0634cf8351a54abb867c56af08ad2c3)  )
	ROM_LOAD( "igs_a05604w032.u8", 0x1800000, 0x400000, CRC(9452a567) SHA1(01fdb8e1f131603843ef4c49ab76d7a56b2d6414)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "igs_b05601w064.u9", 0x000000, 0x800000, CRC(35c0a489) SHA1(a7d5527da01f8eaa7499fb6785b57094521bce97)  )
	ROM_LOAD( "igs_b05602w064.u11", 0x800000, 0x800000, CRC(8aad3f85) SHA1(da6996d901d42b3a2ba7019ad014bb938a5e328b)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w05601b064.u5", 0x400000, 0x800000, CRC(bfe61a71) SHA1(e682ca8d57ca51c4d72f64fc091161f3dbdce871)  )
	ROM_LOAD( "igs_w05602b032.u7", 0xc00000, 0x400000, CRC(0685166d) SHA1(64dac49abd2a46d5fb58c678027aa5e23d672dc4)  )
ROM_END

ROM_START( svgtw )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v101tw_u30.u30", 0x100000, 0x080000, CRC(8d0405e4) SHA1(b6175c9ffeaac531d28e7845cb34c673476e286a)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "svgpcb_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "svgcpb_igs027a_v100_japan.bin", 0x000188, 0x003e78, CRC(7a59da5d) SHA1(d67ba465db40ca716b4b901b1c8e762716fb954e)  )
	ROM_REGION32_LE( 0x800000, REGION_USER1, 0 )
	ROM_LOAD( "v101tw_u26.u26", 0x000000, 0x400000, CRC(cc24f542) SHA1(623ed398d2eeea229833d92eb4fb6492133202b3)  )
	ROM_LOAD( "v101tw_u36.u36", 0x400000, 0x400000, CRC(f18283e2) SHA1(15323c5f816a0bf6f510311eb49d485ccf713cf7)  )
	ROM_REGION( 0x780000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t05601w016.u29", 0x400000, 0x200000, CRC(03e110dc) SHA1(41c8f286e9303b24ba6235b341371c298226fb6a)  )
	ROM_REGION( 0x780000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1c00000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a05601w064.u3", 0x000000, 0x800000, CRC(ea6453e4) SHA1(b5c82edafa8008ad59b5f2219511947d078d446e)  )
	ROM_LOAD( "igs_a05602w064.u4", 0x800000, 0x800000, CRC(6d00621b) SHA1(55a4bc357e14b975b0234a9cd49e2224f509dad9)  )
	ROM_LOAD( "igs_a05603w064.u6", 0x1000000, 0x800000, CRC(7b71c64f) SHA1(bec7c7edf0634cf8351a54abb867c56af08ad2c3)  )
	ROM_LOAD( "igs_a05604w032.u8", 0x1800000, 0x400000, CRC(9452a567) SHA1(01fdb8e1f131603843ef4c49ab76d7a56b2d6414)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "igs_b05601w064.u9", 0x000000, 0x800000, CRC(35c0a489) SHA1(a7d5527da01f8eaa7499fb6785b57094521bce97)  )
	ROM_LOAD( "igs_b05602w064.u11", 0x800000, 0x800000, CRC(8aad3f85) SHA1(da6996d901d42b3a2ba7019ad014bb938a5e328b)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w05601b064.u5", 0x400000, 0x800000, CRC(bfe61a71) SHA1(e682ca8d57ca51c4d72f64fc091161f3dbdce871)  )
	ROM_LOAD( "igs_w05602b032.u7", 0xc00000, 0x400000, CRC(0685166d) SHA1(64dac49abd2a46d5fb58c678027aa5e23d672dc4)  )
ROM_END

ROM_START( svgpcb )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "svg_bios.u49", 0x000000, 0x020000, CRC(3346401f) SHA1(28bd730b6026c1e521c95072d33c7bdcd19c1460)  )
	ROM_LOAD16_WORD_SWAP( "svg_v100jp_u50.u50", 0x100000, 0x080000, CRC(8d0405e4) SHA1(b6175c9ffeaac531d28e7845cb34c673476e286a)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "svgpcb_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "svgcpb_igs027a_v100_japan.bin", 0x000188, 0x003e78, CRC(7a59da5d) SHA1(d67ba465db40ca716b4b901b1c8e762716fb954e)  )
	ROM_REGION32_LE( 0x800000, REGION_USER1, 0 )
	ROM_LOAD( "svg_v100jp_u64.u64", 0x000000, 0x400000, CRC(399d4a8b) SHA1(b120e8386a259e6fd7941acf3c33cf288eda616c)  )
	ROM_LOAD( "svg_v100jp_u65.u65", 0x400000, 0x400000, CRC(6e1c33b1) SHA1(66f26b2f4c0b3dcf6d1bb1df48e2ddbcc9d9432d)  )
	ROM_REGION( 0x780000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_t05601w016.u70", 0x400000, 0x200000, CRC(03e110dc) SHA1(41c8f286e9303b24ba6235b341371c298226fb6a)  )
	ROM_REGION( 0x780000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1c00000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a05601w064.u44", 0x000000, 0x800000, CRC(ea6453e4) SHA1(b5c82edafa8008ad59b5f2219511947d078d446e)  )
	ROM_LOAD( "igs_a05602w064.u45", 0x800000, 0x800000, CRC(6d00621b) SHA1(55a4bc357e14b975b0234a9cd49e2224f509dad9)  )
	ROM_LOAD( "igs_a05603w064.u46", 0x1000000, 0x800000, CRC(7b71c64f) SHA1(bec7c7edf0634cf8351a54abb867c56af08ad2c3)  )
	ROM_LOAD( "igs_a05604w032.u47", 0x1800000, 0x400000, CRC(9452a567) SHA1(01fdb8e1f131603843ef4c49ab76d7a56b2d6414)  )
	ROM_REGION( 0x1000000, REGION_GFX4, 0 )
	ROM_LOAD( "igs_b05601w064.u61", 0x000000, 0x800000, CRC(35c0a489) SHA1(a7d5527da01f8eaa7499fb6785b57094521bce97)  )
	ROM_LOAD( "igs_b05602w064.u62", 0x800000, 0x800000, CRC(8aad3f85) SHA1(da6996d901d42b3a2ba7019ad014bb938a5e328b)  )
	ROM_REGION( 0x1000000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_w05601b064.u30", 0x400000, 0x800000, CRC(bfe61a71) SHA1(e682ca8d57ca51c4d72f64fc091161f3dbdce871)  )
	ROM_LOAD( "igs_w05602b032.u31", 0xc00000, 0x400000, CRC(0685166d) SHA1(64dac49abd2a46d5fb58c678027aa5e23d672dc4)  )
ROM_END

ROM_START( killbldp )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v300xx_u6.u6", 0x100000, 0x080000, CRC(b7fb8ec9) SHA1(e71b2d74269a82c7155b9818821156e128b68b28)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "killbldp_igs027a_alt.bin", 0x000000, 0x004000, CRC(98316b06) SHA1(09be9fad24d68980a0a5beae60ced48012286216)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v300xx_u26.u26", 0x000000, 0x200000, CRC(144388c8) SHA1(d7469df077c1a674129f18210584ba4d05a61888)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "igs_t05701w032.u33", 0x400000, 0x400000, CRC(567c714f) SHA1(b25b20e1ec9f077d6f7b9d41723a68d0d461bef2)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1800000, REGION_GFX3, 0 )
	ROM_LOAD( "igs_a05701w064.u3", 0x000000, 0x800000, CRC(8c0c992c) SHA1(28391e50ca4400060676f1524bd49ede373292da)  )
	ROM_LOAD( "igs_a05702w064.u4", 0x800000, 0x800000, CRC(7e5b0f27) SHA1(9e8d69f34c30216925fcb7af87f8b37f703317e7)  )
	ROM_LOAD( "igs_a05703w064.u6", 0x1000000, 0x800000, CRC(accbdb44) SHA1(d59b2452c7a5b4e666473dc973b73a0f2b4edc13)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "igs_b05701w064.u9", 0x000000, 0x800000, CRC(a20cdcef) SHA1(029a49971adf1e72ab556a207172bdfbd0b86b03)  )
	ROM_LOAD( "igs_b05702w016.u11", 0x800000, 0x200000, CRC(fe7457df) SHA1(d66b1b31102b0210f9faf40e1473cd1511ccaf1f)  )
	ROM_REGION( 0x800000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "igs_w05701b032.u5", 0x400000, 0x400000, CRC(2d3ae593) SHA1(b9c1d2994be95ba974bc134a3bf115bc9c9c9c16)  )
ROM_END

ROM_START( happy6 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "s101xx_u5.u5", 0x100000, 0x080000, CRC(aa4646e3) SHA1(e6772cc480ddd3e1d199364b1f2ff93b973e6842)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "happy6_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "happy6_igs027a_v100_china.bin", 0x000188, 0x003e78, CRC(ed530445) SHA1(05c92d649701be2541557b1334dd6c820ca1009e)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v-102cn_u26.u26", 0x000000, 0x400000, CRC(310510fb) SHA1(e0e80a04e9f7bf27e6581a8935c960bad33bb6de)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "t01w64m_u29.u29", 0x400000, 0x800000, CRC(2d3feb8b) SHA1(9832b1c46b1ee73febf5c5c8913859f4e0581665)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1000000, REGION_GFX3, 0 )
	ROM_LOAD( "a01w64m_u5.u5", 0x000000, 0x800000, CRC(bbaa3df3) SHA1(a72268d3989e96d571242279922291d0dc72db28)  )
	ROM_LOAD( "a02w64m_u6.u6", 0x800000, 0x800000, CRC(f8c9cd36) SHA1(d9613a83bcc2364492fa922fde1c4f0d07b3009c)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "b01w64m_u19.u19", 0x000000, 0x800000, CRC(73f5f225) SHA1(507126fa96dcec967bdbc0978d79fbce9d25db37)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "w01w64m_u17.u17", 0x400000, 0x800000, CRC(7e23e2be) SHA1(5e920b8e480f00b6666292d4a56039b40af18141)  )
ROM_END

ROM_START( happy6101 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v100cn_u5.u5", 0x100000, 0x080000, CRC(a25418e8) SHA1(acd7e7b69956cb4ce8e26c6420cb97bb4bf404e7)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "happy6_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "happy6_igs027a_v100_china.bin", 0x000188, 0x003e78, CRC(ed530445) SHA1(05c92d649701be2541557b1334dd6c820ca1009e)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v101cn_u26.u26", 0x000000, 0x400000, CRC(4a48ca1c) SHA1(3bebc091787903d45cb84c7302046602a903f59c)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "t01w64m_u29.u29", 0x400000, 0x800000, CRC(2d3feb8b) SHA1(9832b1c46b1ee73febf5c5c8913859f4e0581665)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1000000, REGION_GFX3, 0 )
	ROM_LOAD( "a01w64m_u5.u5", 0x000000, 0x800000, CRC(bbaa3df3) SHA1(a72268d3989e96d571242279922291d0dc72db28)  )
	ROM_LOAD( "a02w64m_u6.u6", 0x800000, 0x800000, CRC(f8c9cd36) SHA1(d9613a83bcc2364492fa922fde1c4f0d07b3009c)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "b01w64m_u19.u19", 0x000000, 0x800000, CRC(73f5f225) SHA1(507126fa96dcec967bdbc0978d79fbce9d25db37)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "w01w64m_u17.u17", 0x400000, 0x800000, CRC(7e23e2be) SHA1(5e920b8e480f00b6666292d4a56039b40af18141)  )
ROM_END

ROM_START( happy6100hk )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v100hk_u5.u5", 0x100000, 0x080000, CRC(a25418e8) SHA1(acd7e7b69956cb4ce8e26c6420cb97bb4bf404e7)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "happy6_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "happy6_igs027a_v100_china.bin", 0x000188, 0x003e78, BAD_DUMP CRC(ed530445) SHA1(05c92d649701be2541557b1334dd6c820ca1009e)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v100hk_u26.u26", 0x000000, 0x400000, CRC(8f2feb1f) SHA1(acbc6620a296e8a6819bf088886bcbfc329f286d)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "t01w64m_u29.u29", 0x400000, 0x800000, CRC(2d3feb8b) SHA1(9832b1c46b1ee73febf5c5c8913859f4e0581665)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1000000, REGION_GFX3, 0 )
	ROM_LOAD( "a01w64m_u5.u5", 0x000000, 0x800000, CRC(bbaa3df3) SHA1(a72268d3989e96d571242279922291d0dc72db28)  )
	ROM_LOAD( "a02w64m_u6.u6", 0x800000, 0x800000, CRC(f8c9cd36) SHA1(d9613a83bcc2364492fa922fde1c4f0d07b3009c)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "b01w64m_u19.u19", 0x000000, 0x800000, CRC(73f5f225) SHA1(507126fa96dcec967bdbc0978d79fbce9d25db37)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "w01w64m_u17.u17", 0x400000, 0x800000, CRC(7e23e2be) SHA1(5e920b8e480f00b6666292d4a56039b40af18141)  )
ROM_END

ROM_START( happy6100cn )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v100cn_u5.u5", 0x100000, 0x080000, CRC(a25418e8) SHA1(acd7e7b69956cb4ce8e26c6420cb97bb4bf404e7)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "happy6_igs027a_execute_only_area", 0x000000, 0x000188, NO_DUMP  )
	ROM_LOAD( "happy6_igs027a_v100_china.bin", 0x000188, 0x003e78, CRC(ed530445) SHA1(05c92d649701be2541557b1334dd6c820ca1009e)  )
	ROM_REGION32_LE( 0x400000, REGION_USER1, 0 )
	ROM_LOAD( "v100cn_u26.u26", 0x000000, 0x400000, CRC(9c29e482) SHA1(17a054cb4ab0663e3eba9661c3a9d4dfb7dad010)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "t01w64m_u29.u29", 0x400000, 0x800000, CRC(2d3feb8b) SHA1(9832b1c46b1ee73febf5c5c8913859f4e0581665)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1000000, REGION_GFX3, 0 )
	ROM_LOAD( "a01w64m_u5.u5", 0x000000, 0x800000, CRC(bbaa3df3) SHA1(a72268d3989e96d571242279922291d0dc72db28)  )
	ROM_LOAD( "a02w64m_u6.u6", 0x800000, 0x800000, CRC(f8c9cd36) SHA1(d9613a83bcc2364492fa922fde1c4f0d07b3009c)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "b01w64m_u19.u19", 0x000000, 0x800000, CRC(73f5f225) SHA1(507126fa96dcec967bdbc0978d79fbce9d25db37)  )
	ROM_REGION( 0xc00000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "w01w64m_u17.u17", 0x400000, 0x800000, CRC(7e23e2be) SHA1(5e920b8e480f00b6666292d4a56039b40af18141)  )
ROM_END

ROM_START( kovsh )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "pgm_p0605_v104.u1", 0x100000, 0x400000, CRC(7c78e5f3) SHA1(9b1e4bd63fb1294ebeb539966842273c8dc7683b)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kovsh_v100_china.asic", 0x000000, 0x004000, CRC(0f09a5c1) SHA1(621b38c05f33277608d58b49822aebc930ae4870)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t0600.u11", 0x400000, 0x800000, CRC(4acc1ad6) SHA1(0668dbd5e856c2406910c6b7382548b37c631780)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1e00000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a0600.u1", 0x000000, 0x800000, CRC(d8167834) SHA1(fa55a99629d03b2ea253392352f70d2c8639a991) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0601.u3", 0x800000, 0x800000, CRC(ff7a4373) SHA1(7def9fca7513ad5a117da230bebd2e3c78679041) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0602.u5", 0x1000000, 0x800000, CRC(e7a32959) SHA1(3d0ed684dc5b269238890836b2ce7ef46aa5265b) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0613.u7", 0x1800000, 0x400000, CRC(ec31abda) SHA1(ee526655369bae63b0ef0730e9768b765c9950fc)  )
	ROM_LOAD( "pgm_a0604_v200.u9", 0x1a00000, 0x400000, CRC(26b59fd3) SHA1(53219376056f4766dc5236735599d982ceb56b84)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_b0600.u6", 0x000000, 0x800000, CRC(7d3cd059) SHA1(00cf994b63337e0e4ebe96453daf45f24192af1c)  )
	ROM_LOAD( "pgm_b0601.u8", 0x800000, 0x400000, CRC(a0bb1c2f) SHA1(0542348c6e27779e0a98de16f04f9c18158f2b28)  )
	ROM_LOAD( "pgm_b0602_v200.u10", 0xc00000, 0x100000, CRC(9df77934) SHA1(99a3fe337c13702c9aa2373bcd1bb1befd0e2a13)  )
	ROM_REGION( 0x800000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m0600.u4", 0x400000, 0x400000, CRC(3ada4fd6) SHA1(4c87adb25d31cbd41f04fbffe31f7bc37173da76)  )
ROM_END

ROM_START( kovsh103 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "pgm_p0604_v103.u1", 0x100000, 0x400000, CRC(f0b3da82) SHA1(4067beb69c049b51bce6154f4cf880600ca4de11)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kovsh_v100_china.asic", 0x000000, 0x004000, CRC(0f09a5c1) SHA1(621b38c05f33277608d58b49822aebc930ae4870)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t0600.u11", 0x400000, 0x800000, CRC(4acc1ad6) SHA1(0668dbd5e856c2406910c6b7382548b37c631780)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1e00000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a0600.u1", 0x000000, 0x800000, CRC(d8167834) SHA1(fa55a99629d03b2ea253392352f70d2c8639a991) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0601.u3", 0x800000, 0x800000, CRC(ff7a4373) SHA1(7def9fca7513ad5a117da230bebd2e3c78679041) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0602.u5", 0x1000000, 0x800000, CRC(e7a32959) SHA1(3d0ed684dc5b269238890836b2ce7ef46aa5265b) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0613.u7", 0x1800000, 0x400000, CRC(ec31abda) SHA1(ee526655369bae63b0ef0730e9768b765c9950fc)  )
	ROM_LOAD( "pgm_a0604_v200.u9", 0x1a00000, 0x400000, CRC(26b59fd3) SHA1(53219376056f4766dc5236735599d982ceb56b84)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_b0600.u6", 0x000000, 0x800000, CRC(7d3cd059) SHA1(00cf994b63337e0e4ebe96453daf45f24192af1c)  )
	ROM_LOAD( "pgm_b0601.u8", 0x800000, 0x400000, CRC(a0bb1c2f) SHA1(0542348c6e27779e0a98de16f04f9c18158f2b28)  )
	ROM_LOAD( "pgm_b0602_v200.u10", 0xc00000, 0x100000, CRC(9df77934) SHA1(99a3fe337c13702c9aa2373bcd1bb1befd0e2a13)  )
	ROM_REGION( 0x800000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m0600.u4", 0x400000, 0x400000, CRC(3ada4fd6) SHA1(4c87adb25d31cbd41f04fbffe31f7bc37173da76)  )
ROM_END

ROM_START( kovsh102 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "p0600.102", 0x100000, 0x400000, CRC(fdd4fb0f) SHA1(6906ce68f37b82e52ba30e5cceb1304d9e01430a)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kovsh_v100_china.asic", 0x000000, 0x004000, CRC(0f09a5c1) SHA1(621b38c05f33277608d58b49822aebc930ae4870)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t0600.u11", 0x400000, 0x800000, CRC(4acc1ad6) SHA1(0668dbd5e856c2406910c6b7382548b37c631780)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1e00000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a0600.u1", 0x000000, 0x800000, CRC(d8167834) SHA1(fa55a99629d03b2ea253392352f70d2c8639a991) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0601.u3", 0x800000, 0x800000, CRC(ff7a4373) SHA1(7def9fca7513ad5a117da230bebd2e3c78679041) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0602.u5", 0x1000000, 0x800000, CRC(e7a32959) SHA1(3d0ed684dc5b269238890836b2ce7ef46aa5265b) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0613.u7", 0x1800000, 0x400000, CRC(ec31abda) SHA1(ee526655369bae63b0ef0730e9768b765c9950fc)  )
	ROM_LOAD( "pgm_a0604_v200.u9", 0x1a00000, 0x400000, CRC(26b59fd3) SHA1(53219376056f4766dc5236735599d982ceb56b84)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_b0600.u6", 0x000000, 0x800000, CRC(7d3cd059) SHA1(00cf994b63337e0e4ebe96453daf45f24192af1c)  )
	ROM_LOAD( "pgm_b0601.u8", 0x800000, 0x400000, CRC(a0bb1c2f) SHA1(0542348c6e27779e0a98de16f04f9c18158f2b28)  )
	ROM_LOAD( "pgm_b0602_v200.u10", 0xc00000, 0x100000, CRC(9df77934) SHA1(99a3fe337c13702c9aa2373bcd1bb1befd0e2a13)  )
	ROM_REGION( 0x800000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m0600.u4", 0x400000, 0x400000, CRC(3ada4fd6) SHA1(4c87adb25d31cbd41f04fbffe31f7bc37173da76)  )
ROM_END

ROM_START( kovsh101 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "p0600.101", 0x100000, 0x400000, CRC(517a9bcf) SHA1(1ee0333aee2a7569e15bb2a1be8dd03f8b08e08c)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kovsh_v100_china.asic", 0x000000, 0x004000, CRC(0f09a5c1) SHA1(621b38c05f33277608d58b49822aebc930ae4870)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t0600.u11", 0x400000, 0x800000, CRC(4acc1ad6) SHA1(0668dbd5e856c2406910c6b7382548b37c631780)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1e00000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a0600.u1", 0x000000, 0x800000, CRC(d8167834) SHA1(fa55a99629d03b2ea253392352f70d2c8639a991) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0601.u3", 0x800000, 0x800000, CRC(ff7a4373) SHA1(7def9fca7513ad5a117da230bebd2e3c78679041) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0602.u5", 0x1000000, 0x800000, CRC(e7a32959) SHA1(3d0ed684dc5b269238890836b2ce7ef46aa5265b) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0613.u7", 0x1800000, 0x400000, CRC(ec31abda) SHA1(ee526655369bae63b0ef0730e9768b765c9950fc)  )
	ROM_LOAD( "pgm_a0604_v200.u9", 0x1a00000, 0x400000, CRC(26b59fd3) SHA1(53219376056f4766dc5236735599d982ceb56b84)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_b0600.u6", 0x000000, 0x800000, CRC(7d3cd059) SHA1(00cf994b63337e0e4ebe96453daf45f24192af1c)  )
	ROM_LOAD( "pgm_b0601.u8", 0x800000, 0x400000, CRC(a0bb1c2f) SHA1(0542348c6e27779e0a98de16f04f9c18158f2b28)  )
	ROM_LOAD( "pgm_b0602_v200.u10", 0xc00000, 0x100000, CRC(9df77934) SHA1(99a3fe337c13702c9aa2373bcd1bb1befd0e2a13)  )
	ROM_REGION( 0x800000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m0600.u4", 0x400000, 0x400000, CRC(3ada4fd6) SHA1(4c87adb25d31cbd41f04fbffe31f7bc37173da76)  )
ROM_END

ROM_START( kovsh100 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "kovsh-v0100-u1.bin", 0x100000, 0x400000, CRC(d145c1ca) SHA1(ce4da36791bc5eea9fe1ef6db180d789bab0bab7)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "kovsh_v100_china.asic", 0x000000, 0x004000, CRC(0f09a5c1) SHA1(621b38c05f33277608d58b49822aebc930ae4870)  )
	ROM_REGION( 0xc80000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t0600.u11", 0x400000, 0x800000, CRC(4acc1ad6) SHA1(0668dbd5e856c2406910c6b7382548b37c631780)  )
	ROM_REGION( 0xc80000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1e00000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a0600.u1", 0x000000, 0x800000, CRC(d8167834) SHA1(fa55a99629d03b2ea253392352f70d2c8639a991) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0601.u3", 0x800000, 0x800000, CRC(ff7a4373) SHA1(7def9fca7513ad5a117da230bebd2e3c78679041) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0602.u5", 0x1000000, 0x800000, CRC(e7a32959) SHA1(3d0ed684dc5b269238890836b2ce7ef46aa5265b) ) /* FIXED BITS (xxxxxxxx1xxxxxxx ) */
	ROM_LOAD( "pgm_a0613.u7", 0x1800000, 0x400000, CRC(ec31abda) SHA1(ee526655369bae63b0ef0730e9768b765c9950fc)  )
	ROM_LOAD( "pgm_a0604_v200.u9", 0x1a00000, 0x400000, CRC(26b59fd3) SHA1(53219376056f4766dc5236735599d982ceb56b84)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_b0600.u6", 0x000000, 0x800000, CRC(7d3cd059) SHA1(00cf994b63337e0e4ebe96453daf45f24192af1c)  )
	ROM_LOAD( "pgm_b0601.u8", 0x800000, 0x400000, CRC(a0bb1c2f) SHA1(0542348c6e27779e0a98de16f04f9c18158f2b28)  )
	ROM_LOAD( "pgm_b0602_v200.u10", 0xc00000, 0x100000, CRC(9df77934) SHA1(99a3fe337c13702c9aa2373bcd1bb1befd0e2a13)  )
	ROM_REGION( 0x800000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m0600.u4", 0x400000, 0x400000, CRC(3ada4fd6) SHA1(4c87adb25d31cbd41f04fbffe31f7bc37173da76)  )
ROM_END

ROM_START( photoy2k )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "pgm_p0701_v105.u2", 0x100000, 0x200000, CRC(fab142e0) SHA1(8dc7e53b740ed68bac98c0ef7ca4943c517e6f5d)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "igs027a_photoy2k_v100_china.asic", 0x000000, 0x004000, CRC(1a0b68f6) SHA1(290441ed652f54b26ace8f59a26220881fb62084)  )
	ROM_REGION( 0x500000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t0700.u11", 0x400000, 0x080000, CRC(93943b4d) SHA1(3b439903853727d45d62c781af6073024eb3c5a3)  )
	ROM_REGION( 0x500000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1100000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a0700.u2", 0x000000, 0x800000, CRC(503c855b) SHA1(aa910cc33a23ac8f1c91f88da388ed92e49fa1b8)  )
	ROM_LOAD( "pgm_a0701.u4", 0x800000, 0x800000, CRC(845e11a8) SHA1(9e35d0e6620acd023eba83f86d970e9895204767)  )
	ROM_LOAD( "pgm_a0702.u3", 0x1000000, 0x080000, CRC(42239e1b) SHA1(2b6d20958abf8a67ce525d5c8964b6d225ccaeda)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_b0700.u7", 0x000000, 0x800000, CRC(8cd027f6) SHA1(e377c64facbf657f58b8567d8b483ca067967fc0)  )
	ROM_LOAD( "photo_y2k_cg_v101_u6.u6", 0x800000, 0x020000, CRC(da02ec3e) SHA1(7ee21d748c9b932f53e790a9040167f904fecefc)  )
	ROM_REGION( 0x500000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m0700.u5", 0x400000, 0x080000, CRC(acc7afce) SHA1(ac2d344ebac336f0f363bb045dd8ea4e83d1fb50)  )
ROM_END

ROM_START( photoy2k104 )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_WORD_SWAP( "v104.16m", 0x100000, 0x200000, CRC(e051070f) SHA1(a5a1a8dd7542a30632501af8d02fda07475fd9aa)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "igs027a_photoy2k_v100_china_alt.asic", 0x000000, 0x004000, CRC(6dd7f257) SHA1(1984f98a282d8b3264674f231c3b7def1757cf72)  )
	ROM_REGION( 0x500000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t0700.u11", 0x400000, 0x080000, CRC(93943b4d) SHA1(3b439903853727d45d62c781af6073024eb3c5a3)  )
	ROM_REGION( 0x500000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1100000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a0700.u2", 0x000000, 0x800000, CRC(503c855b) SHA1(aa910cc33a23ac8f1c91f88da388ed92e49fa1b8)  )
	ROM_LOAD( "pgm_a0701.u4", 0x800000, 0x800000, CRC(845e11a8) SHA1(9e35d0e6620acd023eba83f86d970e9895204767)  )
	ROM_LOAD( "pgm_a0702.u3", 0x1000000, 0x080000, CRC(42239e1b) SHA1(2b6d20958abf8a67ce525d5c8964b6d225ccaeda)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_b0700.u7", 0x000000, 0x800000, CRC(8cd027f6) SHA1(e377c64facbf657f58b8567d8b483ca067967fc0)  )
	ROM_LOAD( "photo_y2k_cg_v101_u6.u6", 0x800000, 0x020000, CRC(da02ec3e) SHA1(7ee21d748c9b932f53e790a9040167f904fecefc)  )
	ROM_REGION( 0x500000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "pgm_m0700.u5", 0x400000, 0x080000, CRC(acc7afce) SHA1(ac2d344ebac336f0f363bb045dd8ea4e83d1fb50)  )
ROM_END

ROM_START( photoy2k103j )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_BYTE( "photo_y2k_v103_u4.u4", 0x100001, 0x080000, CRC(c16dc699) SHA1(062d38ed32f56c1e640c5e2be046bc6e150123b1)  )
	ROM_LOAD16_BYTE( "photo_y2k_v103_u6.u6", 0x100000, 0x080000, CRC(2e2671a4) SHA1(5f37b6d789fedeb5e291081f2908061f30875dc6)  )
	ROM_LOAD16_BYTE( "photo_y2k_v103_u5.u5", 0x200001, 0x080000, CRC(97839a61) SHA1(bf34e3fab90a846baa5b5e0a3c3d9d99a603c8ee)  )
	ROM_LOAD16_BYTE( "photo_y2k_v103_u8.u8", 0x200000, 0x080000, CRC(43af9664) SHA1(00dc74960cb126adfc223783b09a2787fe37625e)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "igs027a_photoy2k_v100_china.asic", 0x000000, 0x004000, CRC(1a0b68f6) SHA1(290441ed652f54b26ace8f59a26220881fb62084)  )
	ROM_REGION( 0x500000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t0700.u11", 0x400000, 0x080000, CRC(93943b4d) SHA1(3b439903853727d45d62c781af6073024eb3c5a3)  )
	ROM_REGION( 0x500000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1100000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a0700.u2", 0x000000, 0x800000, CRC(503c855b) SHA1(aa910cc33a23ac8f1c91f88da388ed92e49fa1b8)  )
	ROM_LOAD( "pgm_a0701.u4", 0x800000, 0x800000, CRC(845e11a8) SHA1(9e35d0e6620acd023eba83f86d970e9895204767)  )
	ROM_LOAD( "photo_yk2_cg_v101_u3.u3", 0x1000000, 0x080000, CRC(42239e1b) SHA1(2b6d20958abf8a67ce525d5c8964b6d225ccaeda)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_b0700.u7", 0x000000, 0x800000, CRC(8cd027f6) SHA1(e377c64facbf657f58b8567d8b483ca067967fc0)  )
	ROM_LOAD( "photo_y2k_cg_v101_u6.u6", 0x800000, 0x020000, CRC(da02ec3e) SHA1(7ee21d748c9b932f53e790a9040167f904fecefc)  )
	ROM_REGION( 0x500000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "photo_y2k_sp_v102_u5.u5", 0x400000, 0x080000, CRC(acc7afce) SHA1(ac2d344ebac336f0f363bb045dd8ea4e83d1fb50)  )
ROM_END

ROM_START( photoy2k102j )
	ROM_REGION( 0x600000, REGION_CPU1, 0 )
	ROM_LOAD16_WORD_SWAP( "pgm_p01s.u20", 0x000000, 0x020000, CRC(e42b166e) SHA1(2a9df9ec746b14b74fae48b1a438da14973702ea) ) /* (BIOS) */
	ROM_LOAD16_BYTE( "photo_y2k_v102_u4.u4", 0x100001, 0x080000, CRC(a65eda9f) SHA1(6307cacf4a262e781753eff14700a0455837780c)  )
	ROM_LOAD16_BYTE( "photo_y2k_v102_u6.u6", 0x100000, 0x080000, CRC(b9ca5504) SHA1(058cf01316f233236ca9861349f515935283b75e)  )
	ROM_LOAD16_BYTE( "photo_y2k_v102_u5.u5", 0x200001, 0x080000, CRC(9201621b) SHA1(1ca3ebe7eec40614bfa8b911657fa2b51f2c51a4)  )
	ROM_LOAD16_BYTE( "photo_y2k_v102_u8.u8", 0x200000, 0x080000, CRC(3be22b8f) SHA1(03634fbd6a8a8369c6cb1fd6694a3784dac5bf59)  )
	ROM_REGION( 0x10000, REGION_CPU2, 0 ) /* Z80 - romless */
	ROM_REGION( 0x4000, REGION_CPU3, 0 )
	ROM_LOAD( "igs027a_photoy2k_v100_china_alt.asic", 0x000000, 0x004000, CRC(6dd7f257) SHA1(1984f98a282d8b3264674f231c3b7def1757cf72)  )
	ROM_REGION( 0x500000, REGION_GFX1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_t01s.rom", 0x000000, 0x200000, CRC(1a7123a0) SHA1(cc567f577bfbf45427b54d6695b11b74f2578af3) ) /* (BIOS) */
	ROM_LOAD( "pgm_t0700.u11", 0x400000, 0x080000, CRC(93943b4d) SHA1(3b439903853727d45d62c781af6073024eb3c5a3)  )
	ROM_REGION( 0x500000/5*8, REGION_GFX2, ROMREGION_DISPOSE | ROMREGION_ERASEFF ) /* Region for 32x32 BG Tiles */
	ROM_REGION( 0x1100000, REGION_GFX3, 0 )
	ROM_LOAD( "pgm_a0700.u2", 0x000000, 0x800000, CRC(503c855b) SHA1(aa910cc33a23ac8f1c91f88da388ed92e49fa1b8)  )
	ROM_LOAD( "pgm_a0701.u4", 0x800000, 0x800000, CRC(845e11a8) SHA1(9e35d0e6620acd023eba83f86d970e9895204767)  )
	ROM_LOAD( "pgm_a0702.u3", 0x1000000, 0x080000, CRC(42239e1b) SHA1(2b6d20958abf8a67ce525d5c8964b6d225ccaeda)  )
	ROM_REGION( 0x1000000, REGION_GFX4, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_b0700.u7", 0x000000, 0x800000, CRC(8cd027f6) SHA1(e377c64facbf657f58b8567d8b483ca067967fc0)  )
	ROM_LOAD( "photo_y2k_cg_v101_u6.u6", 0x800000, 0x020000, CRC(da02ec3e) SHA1(7ee21d748c9b932f53e790a9040167f904fecefc)  )
	ROM_REGION( 0x500000, REGION_SOUND1, ROMREGION_ERASE00 )
	ROM_LOAD( "pgm_m01s.rom", 0x000000, 0x200000, CRC(45ae7159) SHA1(d3ed3ff3464557fd0df6b069b2e431528b0ebfa8) ) /* (BIOS) */
	ROM_LOAD( "photo_y2k_sp_v102_u5.u5", 0x400000, 0x080000, CRC(acc7afce) SHA1(ac2d344ebac336f0f363bb045dd8ea4e83d1fb50)  )
ROM_END

/*** GAME ********************************************************************/

GAMEX( 1997, pgm,      0,          pgm,     pgm,      0,         ROT0, "IGS", "PGM (Polygame Master) System BIOS", NOT_A_DRIVER )

GAMEX( 1997, orlegend, pgm,        pgm,     pgm,      orlegend,  ROT0, "IGS", "Oriental Legend - Xi Yo Gi Shi Re Zuang (ver. 126)", GAME_IMPERFECT_SOUND )
GAMEX( 1997, orlegnde, orlegend,   pgm,     pgm,      orlegend,  ROT0, "IGS", "Oriental Legend - Xi Yo Gi Shi Re Zuang (ver. 112)", GAME_IMPERFECT_SOUND )
GAMEX( 1997, orlegndc, orlegend,   pgm,     pgm,      orlegend,  ROT0, "IGS", "Oriental Legend - Xi Yo Gi Shi Re Zuang (ver. 112, Chinese Board)", GAME_IMPERFECT_SOUND )

GAMEX( 1997, dragwld2, pgm,        pgm,     pgm,      dragwld2,  ROT0, "IGS", "Zhong Guo Long II (ver. 100C, China)", GAME_IMPERFECT_SOUND )

GAMEX( 1998, olds,     pgm,        olds,    olds,     olds,      ROT0, "IGS", "Oriental Legend Special - Xi You Shi E Zhuan Super (ver. 101, Korean Board)", GAME_UNEMULATED_PROTECTION | GAME_IMPERFECT_SOUND )
GAMEX( 1998, olds103t, olds,       pgm,     pgm,      olds103t,  ROT0, "IGS", "Oriental Legend Special - Xi You Shi E Zhuan Super (ver. 103, China, Tencent) (unprotected)", GAME_IMPERFECT_SOUND )

GAMEX( 1998, killbld,  pgm,        killbld, killbld,  killbld,   ROT0, "IGS", "The Killing Blade (ver. 109, Chinese Board)", GAME_IMPERFECT_SOUND )

GAMEX( 1999, kov,      pgm,        pgm,     sango,    kov, 	     ROT0, "IGS", "Knights of Valour - Sangoku Senki (ver. 117)", GAME_IMPERFECT_SOUND ) /* ver # provided by protection? */
GAMEX( 1999, kov115,   kov,        pgm,     sango,    kov, 	     ROT0, "IGS", "Knights of Valour - Sangoku Senki (ver. 115)", GAME_IMPERFECT_SOUND ) /* ver # provided by protection? */
GAMEX( 1999, kovplus,  kov,        pgm,     sango,    kov, 	     ROT0, "IGS", "Knights of Valour Plus - Sangoku Senki Plus (ver. 119)", GAME_IMPERFECT_SOUND )

GAMEX( 1999, puzlstar, pgm,        pgm,     sango,    pstar,     ROT0, "IGS", "Puzzle Star", GAME_UNEMULATED_PROTECTION | GAME_IMPERFECT_SOUND )
GAMEX( 1999, puzzli2,  pgm,        pgm,     puzzli2,  puzzli2,   ROT0, "IGS", "Puzzli 2 (ver. 100)", GAME_IMPERFECT_SOUND ) /* ROM label is V100 ( V0001, 11/22/99 09:27:58 in program ROM ) */
GAMEX( 2001, puzzli2s, puzzli2,    pgm,     puzzli2,  puzzli2,   ROT0, "IGS", "Puzzli 2 Super (ver. 200)", GAME_IMPERFECT_SOUND )  /* ( V200, 12/28/01 12:53:34 in program ROM ) */
GAMEX( 2001, py2k2,    pgm,        pgm,     photoy2k, py2k2,     ROT0, "IGS", "Photo Y2K 2", GAME_IMPERFECT_SOUND )  /* need internal rom of IGS027A */

/* not working */
GAMEX( 2001, ddp2,     pgm,      pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi II - Bee Storm (World, ver. 102)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2101,  ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi II - Bee Storm (World, ver. 101)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2100,  ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi II - Bee Storm (World, ver. 100)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2hk,   ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi II - Fung Bou (Hong Kong, ver. 102)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2101hk, ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi II - Fung Bou (Hong Kong, ver. 101)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2100hk, ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi II - Fung Bou (Hong Kong, ver. 100)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2k,    ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi II - Bee Storm (Korea, ver. 102)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2101k, ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi II - Bee Storm (Korea, ver. 101)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2100k, ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi II - Bee Storm (Korea, ver. 100)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2j,    ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS (Cave license)", "DoDonPachi II (Japan, ver. 102)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2101j, ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS (Cave license)", "DoDonPachi II (Japan, ver. 101)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2100j, ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS (Cave license)", "DoDonPachi II (Japan, ver. 100)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2t,    ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi - Feng Bao (Taiwan, ver. 102)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2101t, ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi - Feng Bao (Taiwan, ver. 101)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2100t, ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi - Feng Bao (Taiwan, ver. 100)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2c,    ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi - Feng Bao (China, ver. 102)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2101c, ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi - Feng Bao (China, ver. 101)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, ddp2100c, ddp2,     pgm_arm_type2, pgm, ddp2, ROT270, "IGS", "DoDonPachi - Feng Bao (China, ver. 100)", GAME_IMPERFECT_SOUND )
GAMEX( 2000, kov2,        pgm,      pgm_arm_type2,     pgm, kov2,      ROT0, "IGS", "Knights of Valour 2 / Sanguo Zhan Ji 2 / Sangoku Senki 2 (ver. 107, 102, 100HK)", GAME_IMPERFECT_SOUND )
GAMEX( 2000, kov2106,     kov2,     pgm_arm_type2,     pgm, kov2,      ROT0, "IGS", "Knights of Valour 2 / Sanguo Zhan Ji 2 / Sangoku Senki 2 (ver. 106, 102, 100HK)", GAME_IMPERFECT_SOUND )
GAMEX( 2000, kov2104,     kov2,     pgm_arm_type2,     pgm, kov2,      ROT0, "IGS", "Knights of Valour 2 / Sanguo Zhan Ji 2 / Sangoku Senki 2 (ver. 104, 102, 100HK)", GAME_IMPERFECT_SOUND )
GAMEX( 2000, kov2103,     kov2,     pgm_arm_type2,     pgm, kov2,      ROT0, "IGS", "Knights of Valour 2 / Sanguo Zhan Ji 2 / Sangoku Senki 2 (ver. 103, 101, 100HK)", GAME_IMPERFECT_SOUND )
GAMEX( 2000, kov21022,    kov2,     pgm_arm_type2,     pgm, kov2,      ROT0, "IGS", "Knights of Valour 2 / Sanguo Zhan Ji 2 / Sangoku Senki 2 (ver. 102, 102, 100HK)", GAME_IMPERFECT_SOUND )
GAMEX( 2000, kov2102,     kov2,     pgm_arm_type2,     pgm, kov2,      ROT0, "IGS", "Knights of Valour 2 / Sanguo Zhan Ji 2 / Sangoku Senki 2 (ver. 102, 101, 100HK)", GAME_IMPERFECT_SOUND )
GAMEX( 2000, kov2101,     kov2,     pgm_arm_type2,     pgm, kov2,      ROT0, "IGS", "Knights of Valour 2 / Sanguo Zhan Ji 2 / Sangoku Senki 2 (ver. 101, 101, 100HK)", GAME_IMPERFECT_SOUND )
GAMEX( 2000, kov2100,     kov2,     pgm_arm_type2,     pgm, kov2,      ROT0, "IGS", "Knights of Valour 2 / Sanguo Zhan Ji 2 / Sangoku Senki 2 (ver. 100, 100, 100HK)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, kov2p,       pgm,      pgm_arm_type2,     pgm, kov2p,     ROT0, "IGS", "Knights of Valour 2 Plus - Nine Dragons / Sanguo Zhan Ji 2 Qunxiong Zhengba / Sanguo Zhan Ji 2 Feilong Zai Tian / Sangoku Senki Busyou Souha (ver. M205XX, 200, 100CN)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, kov2p204,    kov2p,    pgm_arm_type2,     pgm, kov2p,     ROT0, "IGS", "Knights of Valour 2 Plus - Nine Dragons / Sanguo Zhan Ji 2 Qunxiong Zhengba / Sanguo Zhan Ji 2 Feilong Zai Tian / Sangoku Senki Busyou Souha (ver. M204XX, 200, 100CN)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, kov2p203,    kov2p,    pgm_arm_type2,     pgm, kov2p,     ROT0, "IGS", "Knights of Valour 2 Plus - Nine Dragons / Sanguo Zhan Ji 2 Qunxiong Zhengba / Sanguo Zhan Ji 2 Feilong Zai Tian / Sangoku Senki Busyou Souha (ver. M203XX, 200, 100CN)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, kov2p202,    kov2p,    pgm_arm_type2,     pgm, kov2p,     ROT0, "IGS", "Knights of Valour 2 Plus - Nine Dragons / Sanguo Zhan Ji 2 Qunxiong Zhengba / Sanguo Zhan Ji 2 Feilong Zai Tian / Sangoku Senki Busyou Souha (ver. M202XX, 200, 100CN)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, kov2p200,    kov2p,    pgm_arm_type2,     pgm, kov2p,     ROT0, "IGS", "Knights of Valour 2 Plus - Nine Dragons / Sanguo Zhan Ji 2 Qunxiong Zhengba / Sanguo Zhan Ji 2 Feilong Zai Tian / Sangoku Senki Busyou Souha (ver. M200XX, 200, 100CN)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, martmast,    pgm,      pgm_arm_type2_22m, pgm, martmast,  ROT0, "IGS", "Martial Masters / Xing Yi Quan (ver. 104, 102, 102US)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, martmast104c, martmast, pgm_arm_type2_22m, pgm, martmast,  ROT0, "IGS", "Martial Masters / Xing Yi Quan (ver. 104, 102, 101CN)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, martmast103c, martmast, pgm_arm_type2_22m, pgm, martmast,  ROT0, "IGS", "Martial Masters / Xing Yi Quan (ver. 103, 102, 101CN)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, martmast102c, martmast, pgm_arm_type2_22m, pgm, martmast,  ROT0, "IGS", "Martial Masters / Xing Yi Quan (ver. 102, 101, 101CN)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, dw2001,      pgm,      pgm_arm_type2_22m, pgm, dw2001,    ROT0, "IGS", "Chuugokuryuu 2001 [Dragon World 2001] (V100 02/21/01 16:05:16, Japan)", GAME_IMPERFECT_SOUND )
GAMEX( 2001, dwpc,        pgm,      pgm_arm_type2_22m, pgm, dwpc,      ROT0, "IGS", "Zhongguo Long Pretty Chance [Dragon World Pretty Chance] (V110 03/19/02 11:13:16, China)", GAME_IMPERFECT_SOUND | GAME_UNEMULATED_PROTECTION | GAME_NOT_WORKING ) /* only the Japanese internal ROM is dumped: stops at "ASIC27 NOT DETECT" */
GAMEX( 2001, dwpc101j,    dwpc,     pgm_arm_type2_22m, pgm, dwpc101j,  ROT0, "IGS", "Chuugokuryuu Pretty Chance [Dragon World Pretty Chance] (V101 09/26/01 10:23:26, Japan)", GAME_IMPERFECT_SOUND )
GAMEX( 2002, dmnfrnt,     pgm,      pgm_arm_type3_22m, pgm, dmnfrnt,   ROT0, "IGS", "Demon Front / Moyu Zhanxian (68k label V105, ROM M105XX 08/05/02) (ARM label V105, ROM 08/05/02 S105XX)", GAME_IMPERFECT_SOUND )
GAMEX( 2002, dmnfrnt103,  dmnfrnt,  pgm_arm_type3_22m, pgm, dmnfrnt,   ROT0, "IGS", "Demon Front / Moyu Zhanxian (68k label V103, ROM M103XX 07/05/02) (ARM label V103, ROM 07/05/02 S103XX)", GAME_IMPERFECT_SOUND )
GAMEX( 2002, dmnfrnt102,  dmnfrnt,  pgm_arm_type3_22m, pgm, dmnfrnt,   ROT0, "IGS", "Demon Front / Moyu Zhanxian (68k label V102, ROM M102XX 06/19/02) (ARM label V102, ROM 05/24/02 S101XX)", GAME_IMPERFECT_SOUND )
GAMEX( 2002, dmnfrntpcb,  dmnfrnt,  pgm_arm_type3_24m, pgm, dmnfrnt,   ROT0, "IGS", "Demon Front V1.1 / Moyu Zhanxian V1.1 (68k label V107KR, ROM M107KR 11/03/03) (ARM label V106KR, ROM 10/16/03 S106KR) (JAMMA PCB)", GAME_NOT_WORKING | GAME_IMPERFECT_SOUND | GAME_UNEMULATED_PROTECTION )
GAMEX( 2003, theglad,     pgm,      pgm_arm_type3_22m, pgm, theglad,   ROT0, "IGS", "The Gladiator / Shen Jian Fu Mo Lu / Shen Jian Fengyun (M68k label V101) (ARM label V107, ROM 06/06/03 SHEN JIAN V107)", GAME_IMPERFECT_SOUND )
GAMEX( 2003, theglad104,  theglad,  pgm_arm_type3_22m, pgm, theglad,   ROT0, "IGS", "The Gladiator / Shen Jian Fu Mo Lu / Shen Jian Fengyun (M68k label V100) (ARM label V104, ROM 04/02/03 SHEN JIAN V104)", GAME_IMPERFECT_SOUND )
GAMEX( 2003, theglad101,  theglad,  pgm_arm_type3_22m, pgm, theglad,   ROT0, "IGS", "The Gladiator / Shen Jian Fu Mo Lu / Shen Jian Fengyun (M68k label V100) (ARM label V101, ROM 03/13/03 SHEN JIAN)", GAME_IMPERFECT_SOUND )
/* we don't have the internal ROM of this version: the one we have is used, with the external ROM's jump table patched */
GAMEX( 2003, theglad100,  theglad,  pgm_arm_type3_22m, pgm, theglada,  ROT0, "IGS", "The Gladiator / Shen Jian Fu Mo Lu / Shen Jian Fengyun (M68k label V100) (ARM label V100, ROM 01/16/03 SHEN JIAN)", GAME_IMPERFECT_SOUND )
GAMEX( 2003, thegladpcb,  theglad,  pgm_arm_type3_33m, pgm, theglad,   ROT0, "IGS (Alta/AMI license)", "Tougenkyou - Road of the Sword (M68k label V100) (ARM label V101, ROM 03/13/03 SHEN JIAN) (Japan, JAMMA PCB)", GAME_IMPERFECT_SOUND )
GAMEX( 2003, thegladpcba, theglad,  pgm_arm_type3_33m, pgm, theglad,   ROT0, "IGS (Alta/AMI license)", "Tougenkyou - Road of the Sword (M68k label V100) (ARM label V100, ROM 02/25/03 SHEN JIAN) (Japan, JAMMA PCB)", GAME_IMPERFECT_SOUND )
GAMEX( 2005, svg,         pgm,      pgm_arm_type3_33m, pgm, svg,       ROT0, "IGS / Idea Factory", "S.V.G. - Spectral vs Generation / Sheng Mo Shiji (M68k label V200) (ARM label V200, ROM 10/11/05 S.V.G V201)", GAME_IMPERFECT_SOUND )
GAMEX( 2005, svghk,       svg,      pgm_arm_type3_33m, pgm, svgpcb,    ROT0, "IGS / Idea Factory", "S.V.G. - Spectral vs Generation / Sheng Mo Shiji (M68k label V101HK) (ARM label V101HK, ROM 06/20/05 S.V.G V100)", GAME_IMPERFECT_SOUND )
GAMEX( 2005, svgtw,       svg,      pgm_arm_type3_33m, pgm, svgpcb,    ROT0, "IGS / Idea Factory", "S.V.G. - Spectral vs Generation / Sheng Mo Shiji (M68k label V101TW) (ARM label V101TW, ROM 06/20/05 S.V.G V100)", GAME_NOT_WORKING )
GAMEX( 2005, svgpcb,      svg,      pgm_arm_type3_33m, pgm, svgpcb,    ROT0, "IGS / Idea Factory (AMI license)", "S.V.G. - Spectral vs Generation / Sheng Mo Shiji (M68k label V100JP) (ARM label V100JP, ROM 05/12/05 S.V.G V100) (Japan, JAMMA PCB)", GAME_IMPERFECT_SOUND )
GAMEX( 2005, killbldp,    pgm,      pgm_arm_type3_33_8688m, pgm, killbldp,  ROT0, "IGS", "The Killing Blade Plus / Ao Jian Kuang Dao Jiaqiang Ban (China, ver. 300)", GAME_IMPERFECT_SOUND )
GAMEX( 2004, happy6,      pgm,      pgm_arm_type3_24m, pgm, happy6,    ROT0, "IGS", "Huanle Liuhe Yi (Happy 6-in-1) (M68K ver. V101, ARM ver. V102CN)", GAME_IMPERFECT_SOUND )
GAMEX( 2004, happy6101,   happy6,   pgm_arm_type3_24m, pgm, happy6,    ROT0, "IGS", "Huanle Liuhe Yi (Happy 6-in-1) (M68K ver. V100, ARM ver. V101CN)", GAME_IMPERFECT_SOUND )
GAMEX( 2004, happy6100hk, happy6,   pgm_arm_type3_24m, pgm, happy6,    ROT0, "IGS", "Huanle Liuhe Yi (Happy 6-in-1) (M68K ver. V100HK, ARM ver. V100HK)", GAME_IMPERFECT_SOUND )
GAMEX( 2004, happy6100cn, happy6,   pgm_arm_type3_24m, pgm, happy6,    ROT0, "IGS", "Huanle Liuhe Yi (Happy 6-in-1) (M68K ver. V100, ARM ver. V100CN)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, kovsh,       pgm,      pgm_arm_type1,     pgm, kovsh,     ROT0, "IGS", "Knights of Valour Super Heroes / Sanguo Zhan Ji Fengyun Zaiqi / Sangoku Senki Super Heroes (ver. 104, CN)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, kovsh103,    kovsh,    pgm_arm_type1,     pgm, kovsh,     ROT0, "IGS", "Knights of Valour Super Heroes / Sanguo Zhan Ji Fengyun Zaiqi / Sangoku Senki Super Heroes (ver. 103, CN)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, kovsh102,    kovsh,    pgm_arm_type1,     pgm, kovsh,     ROT0, "IGS", "Knights of Valour Super Heroes / Sanguo Zhan Ji Fengyun Zaiqi / Sangoku Senki Super Heroes (ver. 102, CN)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, kovsh101,    kovsh,    pgm_arm_type1,     pgm, kovsh,     ROT0, "IGS", "Knights of Valour Super Heroes / Sanguo Zhan Ji Fengyun Zaiqi / Sangoku Senki Super Heroes (ver. 101, CN)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, kovsh100,    kovsh,    pgm_arm_type1,     pgm, kovsh,     ROT0, "IGS", "Knights of Valour Super Heroes / Sanguo Zhan Ji Fengyun Zaiqi / Sangoku Senki Super Heroes (ver. 100, CN)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, photoy2k,    pgm,      pgm_arm_type1,     photoy2k, photoy2k,  ROT0, "IGS", "Photo Y2K / Chaoji Bi Yi Bi / Dajia Lai Zhao Cha / Real and Fake (ver. 105)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, photoy2k104, photoy2k, pgm_arm_type1,     photoy2k, photoy2k,  ROT0, "IGS", "Photo Y2K / Chaoji Bi Yi Bi / Dajia Lai Zhao Cha / Real and Fake (ver. 104)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, photoy2k103j, photoy2k, pgm_arm_type1,     photoy2k, photoy2k,  ROT0, "IGS", "Photo Y2K / Chaoji Bi Yi Bi / Dajia Lai Zhao Cha / Real and Fake (ver. 103, Japanese Board)", GAME_IMPERFECT_SOUND )
GAMEX( 1999, photoy2k102j, photoy2k, pgm_arm_type1,     photoy2k, photoy2k,  ROT0, "IGS", "Photo Y2K / Chaoji Bi Yi Bi / Dajia Lai Zhao Cha / Real and Fake (ver. 102, Japanese Board)", GAME_IMPERFECT_SOUND )

/* Cave Games On PGM Hardware */

GAMEX( 2002, ddp3,    0,         cavepgm,    pgm,     ddp3,      ROT270, "Cave", "DoDonPachi Dai-Ou-Jou", GAME_IMPERFECT_SOUND )
GAMEX( 2002, ddp3a,   ddp3,      cavepgm,    pgm,     ddp3,      ROT270, "Cave", "DoDonPachi Dai-Ou-Jou (V100, second revision)", GAME_IMPERFECT_SOUND ) /* Displays "2002.04.05.Master Ver" */
GAMEX( 2002, ddp3b,   ddp3,      cavepgm,    pgm,     ddp3,      ROT270, "Cave", "DoDonPachi Dai-Ou-Jou (V100, first revision)", GAME_IMPERFECT_SOUND ) /* Displays "2002.04.05 Master Ver" */
GAMEX( 2002, ddp3blk, ddp3,      cavepgm,    pgm,     ddp3blk,   ROT270, "Cave", "DoDonPachi Dai-Ou-Jou (Black Label)", GAME_IMPERFECT_SOUND )

/* the exact text of the 'version' shows which revision of the game it is; the newest has 2 '.' symbols in the string, the oldest, none. */

GAMEX( 2002, espgal,  0,         cavepgm,    pgm,     espgal,    ROT270, "Cave", "EspGaluda", GAME_IMPERFECT_SOUND )
GAMEX( 2002, ket,     0,         cavepgm,    pgm,     ket,       ROT270, "Cave", "Ketsui Kizuna Jigoku Tachi", GAME_IMPERFECT_SOUND )  /* Displays 2003/01/01. Master Ver */
GAMEX( 2002, keta,    ket,       cavepgm,    pgm,     ket,       ROT270, "Cave", "Ketsui Kizuna Jigoku Tachi (older)", GAME_IMPERFECT_SOUND )  /* Displays 2003/01/01 Master Ver */
GAMEX( 2002, ketb,    ket,       cavepgm,    pgm,     ket,       ROT270, "Cave", "Ketsui Kizuna Jigoku Tachi (first revision)", GAME_IMPERFECT_SOUND ) /* Displays 2003/01/01 Master Ver */
GAMEX( 2007, ketikd,  ket,       cavepgm,    pgm,     ket,       ROT270, "Cave", "Ketsui Kizuna Jigoku Tachi (IKD 2007 Special - 2007 Cave Matsuri Version)", GAME_IMPERFECT_SOUND )
