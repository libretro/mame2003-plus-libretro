#include <ctype.h>
#include <stdarg.h>

#include "driver.h"
#include <streams/file_stream.h>
#include "sound/samples.h"
#include "info.h"
#include "hash.h"
#include "datafile.h"
#include "fileio.h"
#include "libretro.h"
#include "log.h"

#define XML_ROOT "mame"
#define XML_TOP "game"

/* Print a free format string */
static char xml_buf[0x10000];
static unsigned xml_len;

static void xml_flush(RFILE *out)
{
	if (xml_len)
		filestream_write(out, xml_buf, xml_len);
	xml_len = 0;
}

static void xml_putc(RFILE *out, char c)
{
	if (xml_len == sizeof(xml_buf))
		xml_flush(out);
	xml_buf[xml_len++] = c;
}

static void xml_putnum(RFILE *out, unsigned v, unsigned base)
{
	char digits[12];
	int i = 0;

	do
	{
		digits[i++] = "0123456789abcdef"[v % base];
		v /= base;
	} while (v);
	while (i)
		xml_putc(out, digits[--i]);
}

static int xml_simple_format(const char *fmt)
{
	for (; *fmt; fmt++)
		if (*fmt == '%')
		{
			fmt++;
			if (*fmt != 'd' && *fmt != 's' && *fmt != 'x' && *fmt != '%')
				return 0;
		}
	return 1;
}

static void xml_printf(RFILE *out, const char *fmt, ...)
{
	va_list va;
	int n;

	if (xml_simple_format(fmt))
	{
		va_start(va, fmt);
		for (; *fmt; fmt++)
		{
			const char *str;

			if (*fmt != '%')
			{
				xml_putc(out, *fmt);
				continue;
			}
			switch (*++fmt)
			{
				case 's':
					str = va_arg(va, const char *);
					if (!str)
						str = "(null)";
					while (*str)
						xml_putc(out, *str++);
					break;
				case 'd':
					n = va_arg(va, int);
					if (n < 0)
					{
						xml_putc(out, '-');
						xml_putnum(out, 0u - (unsigned)n, 10);
					}
					else
						xml_putnum(out, (unsigned)n, 10);
					break;
				case 'x':
					xml_putnum(out, va_arg(va, unsigned), 16);
					break;
				default:
					xml_putc(out, '%');
					break;
			}
		}
		va_end(va);
		return;
	}
	va_start(va, fmt);
	n = vsnprintf(xml_buf + xml_len, sizeof(xml_buf) - xml_len, fmt, va);
	va_end(va);
	if (n >= 0 && (unsigned)n < sizeof(xml_buf) - xml_len)
	{
		xml_len += n;
		return;
	}
	xml_flush(out);
	va_start(va, fmt);
	n = vsnprintf(xml_buf, sizeof(xml_buf), fmt, va);
	va_end(va);
	if (n >= 0 && (unsigned)n < sizeof(xml_buf))
	{
		xml_len = n;
		return;
	}
	va_start(va, fmt);
	filestream_vprintf(out, fmt, va);
	va_end(va);
}

static void print_free_string(RFILE* out, const char* s)
{
    if (s)
    {
        while (*s)
        {
            switch (*s)
            {
                case '\"' : xml_printf(out, "&quot;"); break;
                case '&'  : xml_printf(out, "&amp;"); break;
                case '<'  : xml_printf(out, "&lt;"); break;
                case '>'  : xml_printf(out, "&gt;"); break;
                default:
                    if (*s>=' ' && *s<='~')
                        xml_putc(out, *s);
                    else
                        xml_printf(out, "&#%d;", (unsigned)(unsigned char)*s);
            }
            ++s;
        }
    }
}

static void print_game_switch(RFILE* out, const struct GameDriver* game)
{
	const struct InputPortTiny* input = input_port_resolve(game->input_ports);

	while ((input->type & ~IPF_MASK) != IPT_END)
	{
		if ((input->type & ~IPF_MASK)==IPT_DIPSWITCH_NAME)
		{
			int def = input->default_value;

			xml_printf(out, "\t\t<dipswitch name=\"");
			print_free_string(out, input->name);
			xml_printf(out, "%s", "\">\n");
			++input;

			while ((input->type & ~IPF_MASK)==IPT_DIPSWITCH_SETTING)
			{
				xml_printf(out, "\t\t\t<dipvalue name=\"");
				print_free_string(out, input->name);
				xml_printf(out, "%s", "\"");
				if (def == input->default_value)
				{
					xml_printf(out, " default=\"yes\"");
				}

				xml_printf(out, "%s", "/>\n");

				++input;
			}

			xml_printf(out, "\t\t</dipswitch>\n");
		}
		else
			++input;
	}
}

static void print_game_input(RFILE* out, const struct GameDriver* game)
{
	const struct InputPortTiny* input = input_port_resolve(game->input_ports);
	int nplayer = 0;
	const char* control = 0;
	int nbutton = 0;
	int ncoin = 0;
	const char* service = 0;
	const char* tilt = 0;

	while ((input->type & ~IPF_MASK) != IPT_END)
	{
		/* skip analog extension fields */
		if ((input->type & ~IPF_MASK) != IPT_EXTENSION)
		{
			switch (input->type & IPF_PLAYERMASK)
			{
				case IPF_PLAYER1:
					if (nplayer<1) nplayer = 1;
					break;
				case IPF_PLAYER2:
					if (nplayer<2) nplayer = 2;
					break;
				case IPF_PLAYER3:
					if (nplayer<3) nplayer = 3;
					break;
				case IPF_PLAYER4:
					if (nplayer<4) nplayer = 4;
					break;
				case IPF_PLAYER5:
					if (nplayer<5) nplayer = 5;
					break;
				case IPF_PLAYER6:
					if (nplayer<6) nplayer = 6;
					break;
				case IPF_PLAYER7:
					if (nplayer<7) nplayer = 7;
					break;
				case IPF_PLAYER8:
					if (nplayer<8) nplayer = 8;
					break;
			}
			switch (input->type & ~IPF_MASK)
			{
				case IPT_JOYSTICK_UP:
				case IPT_JOYSTICK_DOWN:
				case IPT_JOYSTICK_LEFT:
				case IPT_JOYSTICK_RIGHT:
					if (input->type & IPF_2WAY)
						control = "joy2way";
					else if (input->type & IPF_4WAY)
						control = "joy4way";
					else
						control = "joy8way";
					break;
				case IPT_JOYSTICKRIGHT_UP:
				case IPT_JOYSTICKRIGHT_DOWN:
				case IPT_JOYSTICKRIGHT_LEFT:
				case IPT_JOYSTICKRIGHT_RIGHT:
				case IPT_JOYSTICKLEFT_UP:
				case IPT_JOYSTICKLEFT_DOWN:
				case IPT_JOYSTICKLEFT_LEFT:
				case IPT_JOYSTICKLEFT_RIGHT:
					if (input->type & IPF_2WAY)
						control = "doublejoy2way";
					else if (input->type & IPF_4WAY)
						control = "doublejoy4way";
					else
						control = "doublejoy8way";
					break;
				case IPT_BUTTON1:
					if (nbutton<1) nbutton = 1;
					break;
				case IPT_BUTTON2:
					if (nbutton<2) nbutton = 2;
					break;
				case IPT_BUTTON3:
					if (nbutton<3) nbutton = 3;
					break;
				case IPT_BUTTON4:
					if (nbutton<4) nbutton = 4;
					break;
				case IPT_BUTTON5:
					if (nbutton<5) nbutton = 5;
					break;
				case IPT_BUTTON6:
					if (nbutton<6) nbutton = 6;
					break;
				case IPT_BUTTON7:
					if (nbutton<7) nbutton = 7;
					break;
				case IPT_BUTTON8:
					if (nbutton<8) nbutton = 8;
					break;
				case IPT_BUTTON9:
					if (nbutton<9) nbutton = 9;
					break;
				case IPT_BUTTON10:
					if (nbutton<10) nbutton = 10;
					break;
				case IPT_PADDLE:
					control = "paddle";
					break;
				case IPT_DIAL:
					control = "dial";
					break;
				case IPT_TRACKBALL_X:
				case IPT_TRACKBALL_Y:
					control = "trackball";
					break;
				case IPT_AD_STICK_X:
				case IPT_AD_STICK_Y:
					control = "stick";
					break;
				case IPT_LIGHTGUN_X:
				case IPT_LIGHTGUN_Y:
					control = "lightgun";
					break;
				case IPT_COIN1:
					if (ncoin < 1) ncoin = 1;
					break;
				case IPT_COIN2:
					if (ncoin < 2) ncoin = 2;
					break;
				case IPT_COIN3:
					if (ncoin < 3) ncoin = 3;
					break;
				case IPT_COIN4:
					if (ncoin < 4) ncoin = 4;
					break;
				case IPT_COIN5:
					if (ncoin < 5) ncoin = 5;
					break;
				case IPT_COIN6:
					if (ncoin < 6) ncoin = 6;
					break;
				case IPT_COIN7:
					if (ncoin < 7) ncoin = 7;
					break;
				case IPT_COIN8:
					if (ncoin < 8) ncoin = 8;
					break;
				case IPT_SERVICE :
					service = "yes";
					break;
				case IPT_TILT :
					tilt = "yes";
					break;
			}
		}
		++input;
	}

	xml_printf(out, "\t\t<input");
	xml_printf(out, " players=\"%d\"", nplayer );
	if (control)
		xml_printf(out, " control=\"%s\"", control );
	if (nbutton)
		xml_printf(out, " buttons=\"%d\"", nbutton );
	if (ncoin)
		xml_printf(out, " coins=\"%d\"", ncoin );
	if (service)
		xml_printf(out, " service=\"%s\"", service );
	if (tilt)
		xml_printf(out, " tilt=\"%s\"", tilt );
	xml_printf(out, "/>\n");
}

static void print_game_bios(RFILE* out, const struct GameDriver* game)
{
	const struct SystemBios *thisbios;

	if(!game->bios)
		return;

	thisbios = game->bios;

	/* Match against bios short names */
	while(!BIOSENTRY_ISEND(thisbios))
	{
		xml_printf(out, "\t\t<biosset");

		if (thisbios->_name)
			xml_printf(out, " name=\"%s\"", thisbios->_name);
		if (thisbios->_description)
			xml_printf(out, " description=\"%s\"", thisbios->_description);
		if (thisbios->value == 0)
			xml_printf(out, " default=\"yes\"");

		xml_printf(out, "/>\n");

		thisbios++;
	}
}

/* Which DAT is being written: the full one, ROMs (the sets with ROMs */
/* of their own; their disks stay listed, so a ROM manager knows the */
/* set folder holding the CHD belongs to the set) or CHDs (the sets */
/* with disks, just their disks) */
enum
{
	XML_DAT_FULL = 0,
	XML_DAT_ROMS,
	XML_DAT_CHDS
};

static int xml_dat_mode = XML_DAT_FULL;

static int xml_hash_equal(const char *a, const char *b)
{
	int i;

	if (a[0] == 'c' && a[1] == ':' && b[0] == 'c' && b[1] == ':')
		for (i = 2; i < 10; i++)
			if (tolower(a[i]) != tolower(b[i]))
				return 0;
	return hash_data_is_equal(a, b, 0);
}

static int game_has_disk(const struct GameDriver* game)
{
	const struct RomModule *region;

	if (!game || !game->rom)
		return 0;

	for (region = rom_first_region(game); region; region = rom_next_region(region))
		if (ROMREGION_ISDISKDATA(region) && rom_first_file(region))
			return 1;
	return 0;
}

static const struct GameDriver *xml_dat_parent(const struct GameDriver* game);

/* a ROM the set needs in its own zip: dumped and not merged from the */
/* parent it has in the DAT being written */
static int game_has_own_roms(const struct GameDriver* game)
{
	const struct RomModule *region, *rom, *pregion, *prom;
	const struct GameDriver *parent;

	if (!game->rom)
		return 0;

	parent = xml_dat_parent(game);

	for (region = rom_first_region(game); region; region = rom_next_region(region))
	{
		if (ROMREGION_ISDISKDATA(region))
			continue;
		for (rom = rom_first_file(region); rom; rom = rom_next_file(rom))
		{
			int in_parent = 0;

			if (ROM_NOGOODDUMP(rom))
				continue;
			if (parent)
				for (pregion = rom_first_region(parent); pregion && !in_parent; pregion = rom_next_region(pregion))
					for (prom = rom_first_file(pregion); prom && !in_parent; prom = rom_next_file(prom))
						if (xml_hash_equal(ROM_GETHASHDATA(rom), ROM_GETHASHDATA(prom)))
							in_parent = 1;
			if (!in_parent)
				return 1;
		}
	}
	return 0;
}

/* whether a set goes in the DAT being written */
static int game_in_xml_dat(const struct GameDriver* game)
{
	switch (xml_dat_mode)
	{
		case XML_DAT_ROMS:	return !game_has_disk(game) || game_has_own_roms(game);
		case XML_DAT_CHDS:	return game_has_disk(game);
	}
	return 1;
}

/* the parent (or BIOS) a set refers to in the DAT being written: when */
/* its parent isn't in it, the nearest ancestor that is */
static const struct GameDriver *xml_dat_parent(const struct GameDriver* game)
{
	const struct GameDriver *parent;

	for (parent = game->clone_of; parent; parent = parent->clone_of)
		if (game_in_xml_dat(parent))
			return parent;
	return NULL;
}

static void print_game_rom(RFILE* out, const struct GameDriver* game)
{
	const struct RomModule *region, *rom, *chunk;
	const struct RomModule *pregion, *prom, *fprom=NULL;
	const struct GameDriver *parent;
/*	extern struct GameDriver driver_0;*/

	if (!game->rom)
		return;

	parent = xml_dat_parent(game);

	for (region = rom_first_region(game); region; region = rom_next_region(region))
		for (rom = rom_first_file(region); rom; rom = rom_next_file(rom))
		{
			int offset, length, in_parent, is_disk, is_bios, found_bios, i;
			char name[100], bios_name[100];

			strcpy(name,ROM_GETNAME(rom));
			offset = ROM_GETOFFSET(rom);
			is_disk = ROMREGION_ISDISKDATA(region);
			is_bios = ROM_GETBIOSFLAGS(rom);

			if (xml_dat_mode == XML_DAT_CHDS && !is_disk)
				continue;

			/* a disk is <name>.chd for ROM managers; the core opens it as */
			/* its name up to the last '.' plus ".chd" (common.c), so */
			/* "carnevil.chd" in a driver must be listed as "carnevil" */
			if (is_disk)
			{
				char *ext = strrchr(name, '.');
				if (ext)
					*ext = 0;
			}

			in_parent = 0;
			length = 0;
			for (chunk = rom_first_chunk(rom); chunk; chunk = rom_next_chunk(chunk))
				length += ROM_GETLENGTH(chunk);


			if (!ROM_NOGOODDUMP(rom) && parent)
			{
				fprom=NULL;
				for (pregion = rom_first_region(parent); pregion; pregion = rom_next_region(pregion))
					for (prom = rom_first_file(pregion); prom; prom = rom_next_file(prom))
						if (xml_hash_equal(ROM_GETHASHDATA(rom), ROM_GETHASHDATA(prom)))
						{
							if (!fprom || !strcmp(ROM_GETNAME(prom), name))
								fprom=prom;
							in_parent = 1;
						}
			}

			found_bios = 0;
			if(!is_disk && is_bios && game->bios)
			{
				const struct SystemBios *thisbios = game->bios;

				/* Match against bios short names */
				while(!found_bios && !BIOSENTRY_ISEND(thisbios) )
				{
					if((is_bios-1) == thisbios->value) /* Note '-1' */
					{
						strcpy(bios_name,thisbios->_name);
						found_bios = 1;
					}

					thisbios++;
				}
			}


			if (!is_disk)
				xml_printf(out, "\t\t<rom");
			else
				xml_printf(out, "\t\t<disk");

			if (*name)
				xml_printf(out, " name=\"%s\"", name);
			if (!is_disk && in_parent)
				xml_printf(out, " merge=\"%s\"", ROM_GETNAME(fprom));
			if (!is_disk && found_bios)
				xml_printf(out, " bios=\"%s\"", bios_name);
			if (!is_disk)
				xml_printf(out, " size=\"%d\"", length);

			/* dump checksum information only if there is a known dump */
			if (!hash_data_has_info(ROM_GETHASHDATA(rom), HASH_INFO_NO_DUMP))
			{
				for (i=0;i<HASH_NUM_FUNCTIONS;i++)
				{
					int func = 1<<i;
					const char* func_name = hash_function_name(func);
					char checksum[1000];

					if (hash_data_extract_printable_checksum(ROM_GETHASHDATA(rom), func, checksum))
					{
						xml_printf(out, " %s=\"%s\"", func_name, checksum);
					}
				}
			}

			switch (ROMREGION_GETTYPE(region))
			{
				case REGION_CPU1:   xml_printf(out, " region=\"cpu1\""); break;
				case REGION_CPU2:   xml_printf(out, " region=\"cpu2\""); break;
				case REGION_CPU3:   xml_printf(out, " region=\"cpu3\""); break;
				case REGION_CPU4:   xml_printf(out, " region=\"cpu4\""); break;
				case REGION_CPU5:   xml_printf(out, " region=\"cpu5\""); break;
				case REGION_CPU6:   xml_printf(out, " region=\"cpu6\""); break;
				case REGION_CPU7:   xml_printf(out, " region=\"cpu7\""); break;
				case REGION_CPU8:   xml_printf(out, " region=\"cpu8\""); break;
				case REGION_GFX1:   xml_printf(out, " region=\"gfx1\""); break;
				case REGION_GFX2:   xml_printf(out, " region=\"gfx2\""); break;
				case REGION_GFX3:   xml_printf(out, " region=\"gfx3\""); break;
				case REGION_GFX4:   xml_printf(out, " region=\"gfx4\""); break;
				case REGION_GFX5:   xml_printf(out, " region=\"gfx5\""); break;
				case REGION_GFX6:   xml_printf(out, " region=\"gfx6\""); break;
				case REGION_GFX7:   xml_printf(out, " region=\"gfx7\""); break;
				case REGION_GFX8:   xml_printf(out, " region=\"gfx8\""); break;
				case REGION_PROMS:  xml_printf(out, " region=\"proms\""); break;
				case REGION_SOUND1: xml_printf(out, " region=\"sound1\""); break;
				case REGION_SOUND2: xml_printf(out, " region=\"sound2\""); break;
				case REGION_SOUND3: xml_printf(out, " region=\"sound3\""); break;
				case REGION_SOUND4: xml_printf(out, " region=\"sound4\""); break;
				case REGION_SOUND5: xml_printf(out, " region=\"sound5\""); break;
				case REGION_SOUND6: xml_printf(out, " region=\"sound6\""); break;
				case REGION_SOUND7: xml_printf(out, " region=\"sound7\""); break;
				case REGION_SOUND8: xml_printf(out, " region=\"sound8\""); break;
				case REGION_USER1:  xml_printf(out, " region=\"user1\""); break;
				case REGION_USER2:  xml_printf(out, " region=\"user2\""); break;
				case REGION_USER3:  xml_printf(out, " region=\"user3\""); break;
				case REGION_USER4:  xml_printf(out, " region=\"user4\""); break;
				case REGION_USER5:  xml_printf(out, " region=\"user5\""); break;
				case REGION_USER6:  xml_printf(out, " region=\"user6\""); break;
				case REGION_USER7:  xml_printf(out, " region=\"user7\""); break;
				case REGION_USER8:  xml_printf(out, " region=\"user8\""); break;
				case REGION_DISKS:  xml_printf(out, " region=\"disks\""); break;
				default:            xml_printf(out, " region=\"0x%x\"", ROMREGION_GETTYPE(region));
		}

		if (!is_disk)
		{

            if (hash_data_has_info(ROM_GETHASHDATA(rom), HASH_INFO_NO_DUMP))
                xml_printf(out, " status=\"nodump\"");
            if (hash_data_has_info(ROM_GETHASHDATA(rom), HASH_INFO_BAD_DUMP))
                xml_printf(out, " status=\"baddump\"");
            if (ROMREGION_GETFLAGS(region) & ROMREGION_DISPOSE)
                xml_printf(out, " dispose=\"yes\"");
            if (ROMREGION_GETFLAGS(region) & ROMREGION_SOUNDONLY)
                xml_printf(out, " soundonly=\"yes\"");

			xml_printf(out, " offset=\"%x\"", offset);
			xml_printf(out, "/>\n");
		}
		else
		{
			xml_printf(out, " index=\"%x\"", DISK_GETINDEX(rom));
			xml_printf(out, "/>\n");
		}
	}

}

static int sampleof;
static void print_game_sampleof(RFILE* out, const struct GameDriver* game)
{
#if (HAS_SAMPLES)
	struct InternalMachineDriver drv;
	int i=0;
	sampleof =0;
	expand_machine_driver(game->drv, &drv);

	for( i = 0; drv.sound[i].sound_type && i < MAX_SOUND; i++ )	{
		const char **samplenames = NULL;
		if( drv.sound[i].sound_type == SOUND_SAMPLES )
			samplenames = ((struct Samplesinterface *)drv.sound[i].sound_interface)->samplenames;
		if (samplenames != 0 && samplenames[0] != 0){
			int k = 0;
			if (samplenames[k][0]=='*'){
				/* output sampleof only if different from game name */
				if (strcmp(samplenames[k] + 1, game->name)!=0){
					xml_printf(out, " sampleof=\"%s\"", samplenames[k] + 1);
					sampleof=1;
					++k;
				}
			}
		}
	}
#endif
}

static void print_game_sample(RFILE* out, const struct GameDriver* game)
{
#if (HAS_SAMPLES)
	struct InternalMachineDriver drv;
	int i=0;

  if (!sampleof || true){

		expand_machine_driver(game->drv, &drv);

		for( i = 0; drv.sound[i].sound_type && i < MAX_SOUND; i++ )
		{
			const char **samplenames = NULL;
			if( drv.sound[i].sound_type == SOUND_SAMPLES )
				samplenames = ((struct Samplesinterface *)drv.sound[i].sound_interface)->samplenames;
			if (samplenames != 0 && samplenames[0] != 0) {
				int k = 0;
				if (samplenames[k][0]=='*')
				{
					++k;
				}
				while (samplenames[k] != 0) {
					/* check if is not empty */
					if (*samplenames[k]) {
						/* check if sample is duplicate */
						int l = 0;
						while (l<k && strcmp(samplenames[k],samplenames[l])!=0)
							++l;
						if (l==k)
							xml_printf(out, "\t\t<sample name=\"%s\"/>\n", samplenames[k]);
					}
						++k;
				}
			}
		}
  }
#endif
}

static void print_game_micro(RFILE* out, const struct GameDriver* game)
{
	struct InternalMachineDriver driver;
	const struct MachineCPU* cpu;
	const struct MachineSound* sound;
	int j;

	expand_machine_driver(game->drv, &driver);
	cpu = driver.cpu;
	sound = driver.sound;

	for(j=0;j<MAX_CPU;++j)
	{
		if (cpu[j].cpu_type!=0)
		{
			xml_printf(out, "\t\t<chip");
			if (cpu[j].cpu_flags & CPU_AUDIO_CPU)
				xml_printf(out, " type=\"cpu\" soundonly=\"yes\"");
			else
				xml_printf(out, " type=\"cpu\"");

			xml_printf(out, " name=\"");
			print_free_string(out, cputype_name(cpu[j].cpu_type));
			xml_printf(out, "%s", "\"");

			xml_printf(out, " clock=\"%d\"/>\n", cpu[j].cpu_clock);
		}
	}

	for(j=0;j<MAX_SOUND;++j) if (sound[j].sound_type)
	{
		if (sound[j].sound_type)
		{
			int num = sound_num(&sound[j]);
			int l;

			if (num == 0) num = 1;

			for(l=0;l<num;++l)
			{
				xml_printf(out, "\t\t<chip type=\"audio\" name=\"");
				print_free_string(out, sound_name(&sound[j]));
				xml_printf(out, "%s", "\"");
				if (sound_clock(&sound[j]))
					xml_printf(out, " clock=\"%d\"", sound_clock(&sound[j]));
				xml_printf(out, "/>\n");
			}
		}
	}
}

static void print_game_video(RFILE* out, const struct GameDriver* game)
{
	struct InternalMachineDriver driver;

	int dx;
	int dy;
	int ax;
	int ay;
	int showxy;
	int orientation;

	expand_machine_driver(game->drv, &driver);

	xml_printf(out, "\t\t<video");
	if (driver.video_attributes & VIDEO_TYPE_VECTOR)
	{
		xml_printf(out, " screen=\"vector\"");
		showxy = 0;
	}
	else
	{
		xml_printf(out, " screen=\"raster\"");
		showxy = 1;
	}

	if (game->flags & ORIENTATION_SWAP_XY)
	{
		ax = driver.aspect_y;
		ay = driver.aspect_x;
		if (ax == 0 && ay == 0) {
			ax = 3;
			ay = 4;
		}
		dx = driver.default_visible_area.max_y - driver.default_visible_area.min_y + 1;
		dy = driver.default_visible_area.max_x - driver.default_visible_area.min_x + 1;
		orientation = 1;
	}
	else
	{
		ax = driver.aspect_x;
		ay = driver.aspect_y;
		if (ax == 0 && ay == 0) {
			ax = 4;
			ay = 3;
		}
		dx = driver.default_visible_area.max_x - driver.default_visible_area.min_x + 1;
		dy = driver.default_visible_area.max_y - driver.default_visible_area.min_y + 1;
		orientation = 0;
	}

	xml_printf(out, " orientation=\"%s\"", orientation ? "vertical" : "horizontal" );
	if (showxy)
	{
		xml_printf(out, " width=\"%d\" height=\"%d\"", dx, dy);
	}

	xml_printf(out, " aspectx=\"%d\" aspecty=\"%d\" refresh=\"%f\"/>\n", ax, ay, driver.frames_per_second);
}

static void print_game_sound(RFILE* out, const struct GameDriver* game)
{
	struct InternalMachineDriver driver;
	const struct MachineCPU* cpu;
	const struct MachineSound* sound;

	/* check if the game have sound emulation */
	int has_sound = 0;
	int i;

	expand_machine_driver(game->drv, &driver);
	cpu = driver.cpu;
	sound = driver.sound;

	i = 0;
	while (i < MAX_SOUND && !has_sound)
	{
		if (sound[i].sound_type)
			has_sound = 1;
		++i;
	}
	i = 0;
	while (i < MAX_CPU && !has_sound)
	{
		if  ((cpu[i].cpu_flags & CPU_AUDIO_CPU)!=0)
			has_sound = 1;
		++i;
	}

	xml_printf(out, "\t\t<sound");

	/* sound channel */
	if (has_sound)
	{
		if (driver.sound_attributes & SOUND_SUPPORTS_STEREO)
			xml_printf(out, " channels=\"2\"");
		else
			xml_printf(out, " channels=\"1\"");
	}
	else
		xml_printf(out, " channels=\"0\"");

	xml_printf(out, "/>\n");
}

#define HISTORY_BUFFER_MAX 16384

static void print_game_history(RFILE* out, const struct GameDriver* game)
{
	char buffer[HISTORY_BUFFER_MAX];

	if (load_driver_history(game,buffer,HISTORY_BUFFER_MAX)==0)
	{
		xml_printf(out, "\t\t<history>");
		print_free_string(out, buffer);
		xml_printf(out, "</history>\n");
	}
}

static void print_game_driver(RFILE* out, const struct GameDriver* game)
{
	struct InternalMachineDriver driver;

	expand_machine_driver(game->drv, &driver);

	xml_printf(out, "\t\t<driver");
	if (game->flags & GAME_NOT_WORKING)
		xml_printf(out, " status=\"preliminary\"");
	else if (game->flags & GAME_UNEMULATED_PROTECTION)
		xml_printf(out, " status=\"protection\"");
	else
		xml_printf(out, " status=\"good\"");

	if (game->flags & GAME_WRONG_COLORS)
		xml_printf(out, " color=\"preliminary\"");
	else if (game->flags & GAME_IMPERFECT_COLORS)
		xml_printf(out, " color=\"imperfect\"");
	else
		xml_printf(out, " color=\"good\"");

	if (game->flags & GAME_NO_SOUND)
		xml_printf(out, " sound=\"preliminary\"");
	else if (game->flags & GAME_IMPERFECT_SOUND)
		xml_printf(out, " sound=\"imperfect\"");
	else
		xml_printf(out, " sound=\"good\"");

	if (game->flags & GAME_IMPERFECT_GRAPHICS)
		xml_printf(out, " graphic=\"imperfect\"");
	else
		xml_printf(out, " graphic=\"good\"");

	xml_printf(out, " palettesize=\"%d\"/>\n", driver.total_colors);

}

/* Print the MAME info record for a game */
static void print_game_info(RFILE* out, const struct GameDriver* game)
{
	extern struct GameDriver driver_0;
	const char *start;
	const struct GameDriver *parent;

	if (!game_in_xml_dat(game))
		return;

	parent = xml_dat_parent(game);

	xml_printf(out, "\t<" XML_TOP);

	xml_printf(out, " name=\"%s\"", game->name ); /* use GameDrv "name" field as the filename */

	start = strrchr(game->source_file, '/');
	if (!start)
		start = strrchr(game->source_file, '\\');
	if (!start)
		start = game->source_file - 1;
	xml_printf(out, " sourcefile=\"%s\"", start + 1);


	if (parent && !(parent->flags & NOT_A_DRIVER))
		xml_printf(out, " cloneof=\"%s\"", parent->name);

	if (parent && parent != &driver_0)
		xml_printf(out, " romof=\"%s\"", parent->name);

	if (xml_dat_mode != XML_DAT_CHDS)
		print_game_sampleof(out, game);

	xml_printf(out, "%s", ">\n");

	xml_printf(out, "\t\t<description>");
	print_free_string(out, game->description);
	xml_printf(out, "</description>\n");

	/* print the year */
	if (game->year != NULL)
		xml_printf(out, "\t\t<year>%s</year>\n", game->year );

	if (game->manufacturer)
	{
		xml_printf(out, "\t\t<manufacturer>");
		print_free_string(out, game->manufacturer);
		xml_printf(out, "</manufacturer>\n");
	}

/*	print_game_history(out, game); */
	if (xml_dat_mode != XML_DAT_CHDS)
		print_game_bios(out, game);
	print_game_rom(out, game);
	if (xml_dat_mode != XML_DAT_CHDS)
		print_game_sample(out, game);
	print_game_micro(out, game);
	print_game_video(out, game);
	print_game_sound(out, game);
	print_game_input(out, game);
	print_game_switch(out, game);
	print_game_driver(out, game);

	xml_printf(out, "\t</" XML_TOP ">\n");
}

/* Print the resource info */
static void print_resource_info(RFILE* out, const struct GameDriver* game)
{
	xml_printf(out, "\t<" XML_TOP " runnable=\"no\" name=\"%s\">\n", game->name);

	if (game->description)
	{
		xml_printf(out, "\t\t<description>");
		print_free_string(out, game->description);
		xml_printf(out, "</description>\n");
	}

	/* print the year */
	if (game->year != NULL)
		xml_printf(out, "\t\t<year>%s</year>\n", game->year );

	if (game->manufacturer)
	{
		xml_printf(out, "\t\t<manufacturer>");
		print_free_string(out, game->manufacturer);
		xml_printf(out, "</manufacturer>\n");
	}

	print_game_bios(out, game);
	print_game_rom(out, game);
	print_game_sample(out, game);

	xml_printf(out, "\t</" XML_TOP ">\n");
}

/* Import the driver object and print it as a resource */
#define PRINT_RESOURCE(s) \
	{ \
		extern struct GameDriver driver_##s; \
		if (game_in_xml_dat(&driver_##s)) \
			print_resource_info(xml_dat, &driver_##s); \
	}


/* Print the MAME database in XML format, as the DAT 'mode' */
static RFILE *xml_dat_begin(const char *filename, int mode)
{
    RFILE *xml_dat = osd_fopen(FILETYPE_XML_DAT, 1, filename, RETRO_VFS_FILE_ACCESS_WRITE);

    if (xml_dat != NULL)
    {
	    log_cb(RETRO_LOG_INFO, LOGPRE "Generating %s\n", filename);
    } else {
      log_cb(RETRO_LOG_WARN, LOGPRE "Unable to open %s for writing.\n", filename);
      return NULL;
    }

	xml_dat_mode = mode;

  xml_printf(xml_dat,
		"<?xml version=\"1.0\"?>\n"
		"<!DOCTYPE " XML_ROOT " [\n"
		"<!ELEMENT " XML_ROOT " (" XML_TOP "+)>\n"
		"\t<!ELEMENT " XML_TOP " (description, year?, manufacturer, history?, biosset*, rom*, disk*, sample*, chip*, video?, sound?, input?, dipswitch*, driver?)>\n"
		"\t\t<!ATTLIST " XML_TOP " name CDATA #REQUIRED>\n"
		"\t\t<!ATTLIST " XML_TOP " sourcefile CDATA #IMPLIED>\n"
		"\t\t<!ATTLIST " XML_TOP " runnable (yes|no) \"yes\">\n"
		"\t\t<!ATTLIST " XML_TOP " cloneof CDATA #IMPLIED>\n"
		"\t\t<!ATTLIST " XML_TOP " romof CDATA #IMPLIED>\n"
		"\t\t<!ATTLIST " XML_TOP " sampleof CDATA #IMPLIED>\n"
		"\t\t<!ELEMENT description (#PCDATA)>\n"
/*		"\t\t<!ELEMENT driver (#PCDATA)>\n" */
		"\t\t<!ELEMENT year (#PCDATA)>\n"
		"\t\t<!ELEMENT manufacturer (#PCDATA)>\n"
		/*"\t\t<!ELEMENT history (#PCDATA)>\n"*/
		"\t\t<!ELEMENT biosset EMPTY>\n"
		"\t\t\t<!ATTLIST biosset name CDATA #REQUIRED>\n"
		"\t\t\t<!ATTLIST biosset description CDATA #REQUIRED>\n"
		"\t\t\t<!ATTLIST biosset default (yes|no) \"no\">\n"
		"\t\t<!ELEMENT rom EMPTY>\n"
		"\t\t\t<!ATTLIST rom name CDATA #REQUIRED>\n"
		"\t\t\t<!ATTLIST rom bios CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST rom size CDATA #REQUIRED>\n"
		"\t\t\t<!ATTLIST rom crc CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST rom md5 CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST rom sha1 CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST rom merge CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST rom region CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST rom offset CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST rom status (baddump|nodump|good) \"good\">\n"
		"\t\t\t<!ATTLIST rom dispose (yes|no) \"no\">\n"
		"\t\t\t<!ATTLIST rom soundonly (yes|no) \"no\">\n"
		"\t\t<!ELEMENT disk EMPTY>\n"
		"\t\t\t<!ATTLIST disk name CDATA #REQUIRED>\n"
		"\t\t\t<!ATTLIST disk md5 CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST disk sha1 CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST disk region CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST disk index CDATA #IMPLIED>\n"
		"\t\t<!ELEMENT sample EMPTY>\n"
		"\t\t\t<!ATTLIST sample name CDATA #REQUIRED>\n"
		"\t\t<!ELEMENT chip EMPTY>\n"
		"\t\t\t<!ATTLIST chip name CDATA #REQUIRED>\n"
		"\t\t\t<!ATTLIST chip type (cpu|audio) #REQUIRED>\n"
		"\t\t\t<!ATTLIST chip soundonly (yes|no) \"no\">\n"
		"\t\t\t<!ATTLIST chip clock CDATA #IMPLIED>\n"
		"\t\t<!ELEMENT video EMPTY>\n"
		"\t\t\t<!ATTLIST video screen (raster|vector) #REQUIRED>\n"
		"\t\t\t<!ATTLIST video orientation (vertical|horizontal) #REQUIRED>\n"
		"\t\t\t<!ATTLIST video width CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST video height CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST video aspectx CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST video aspecty CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST video refresh CDATA #REQUIRED>\n"
		"\t\t<!ELEMENT sound EMPTY>\n"
		"\t\t\t<!ATTLIST sound channels CDATA #REQUIRED>\n"
		"\t\t<!ELEMENT input EMPTY>\n"
		"\t\t\t<!ATTLIST input service (yes|no) \"no\">\n"
		"\t\t\t<!ATTLIST input tilt (yes|no) \"no\">\n"
		"\t\t\t<!ATTLIST input players CDATA #REQUIRED>\n"
		"\t\t\t<!ATTLIST input control CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST input buttons CDATA #IMPLIED>\n"
		"\t\t\t<!ATTLIST input coins CDATA #IMPLIED>\n"
		"\t\t<!ELEMENT dipswitch (dipvalue*)>\n"
		"\t\t\t<!ATTLIST dipswitch name CDATA #REQUIRED>\n"
		"\t\t\t<!ELEMENT dipvalue EMPTY>\n"
		"\t\t\t\t<!ATTLIST dipvalue name CDATA #REQUIRED>\n"
		"\t\t\t\t<!ATTLIST dipvalue default (yes|no) \"no\">\n"
		"\t\t<!ELEMENT driver EMPTY>\n"
		"\t\t\t<!ATTLIST driver status (good|preliminary|protection) #REQUIRED>\n"
		"\t\t\t<!ATTLIST driver color (good|imperfect|preliminary) #REQUIRED>\n"
		"\t\t\t<!ATTLIST driver sound (good|imperfect|preliminary) #REQUIRED>\n"
		"\t\t\t<!ATTLIST driver graphic (good|imperfect) #REQUIRED>\n"
		"\t\t\t<!ATTLIST driver palettesize CDATA #REQUIRED>\n"
		"]>\n\n"
		"<" XML_ROOT ">\n"
	);

	return xml_dat;
}

static void xml_dat_end(RFILE *xml_dat)
{
#ifndef SPLIT_CORE
	/* print the resources (only if linked) */
	PRINT_RESOURCE(neogeo);
	PRINT_RESOURCE(cvs);
	PRINT_RESOURCE(decocass);
	PRINT_RESOURCE(playch10);
	PRINT_RESOURCE(pgm);
	PRINT_RESOURCE(skns);
	PRINT_RESOURCE(stvbios);
	PRINT_RESOURCE(konamigx);
	PRINT_RESOURCE(nss);
	PRINT_RESOURCE(megatech);
	PRINT_RESOURCE(megaplay);
	PRINT_RESOURCE(coh1000c);
	PRINT_RESOURCE(coh3002c);
	PRINT_RESOURCE(coh1002m);
	PRINT_RESOURCE(coh1000t);
	PRINT_RESOURCE(coh3002t);
	PRINT_RESOURCE(coh1002t);
	PRINT_RESOURCE(coh1000a);
	PRINT_RESOURCE(coh1000w);
	PRINT_RESOURCE(coh1001l);
	PRINT_RESOURCE(coh1002e);
	PRINT_RESOURCE(coh1002v);
	PRINT_RESOURCE(namcoc76);
	PRINT_RESOURCE(namcoc74);
	PRINT_RESOURCE(model1io);
	PRINT_RESOURCE(model1io2);
	PRINT_RESOURCE(cchip);
#endif
	xml_printf(xml_dat, "</" XML_ROOT ">\n");
	xml_flush(xml_dat);
    filestream_close(xml_dat);
	xml_dat_mode = XML_DAT_FULL;
}

static void print_xml_dat(const char *filename, int mode)
{
	int driver_index;
	RFILE *xml_dat = xml_dat_begin(filename, mode);

	if (!xml_dat)
		return;
	for (driver_index = 0; drivers[driver_index]; ++driver_index)
		print_game_info(xml_dat, drivers[driver_index]);
	xml_dat_end(xml_dat);
}

static const char *xml_step_names[] = { APPNAME"-roms.xml", APPNAME"-chds.xml" };
static const int xml_step_modes[] = { XML_DAT_ROMS, XML_DAT_CHDS };
static RFILE *xml_step_file;
static int xml_step_dat;
static int xml_step_driver;
static int xml_step_failed;

/* Split chds no need for full*/
void print_mame_xml()
{
//	print_xml_dat(APPNAME-full".xml", XML_DAT_FULL);
	print_xml_dat(xml_step_names[0], xml_step_modes[0]);
	print_xml_dat(xml_step_names[1], xml_step_modes[1]);
}

int print_mame_xml_step(int games)
{
	if (xml_step_dat == 0 && xml_step_driver == 0 && !xml_step_file)
		xml_step_failed = 0;

	while (games > 0 && xml_step_dat < 2)
	{
		if (!xml_step_file)
		{
			xml_step_file = xml_dat_begin(xml_step_names[xml_step_dat], xml_step_modes[xml_step_dat]);
			xml_step_driver = 0;
			if (!xml_step_file)
			{
				xml_step_failed = 1;
				xml_step_dat++;
				continue;
			}
		}
		if (drivers[xml_step_driver])
		{
			print_game_info(xml_step_file, drivers[xml_step_driver++]);
			games--;
			continue;
		}
		xml_dat_end(xml_step_file);
		xml_step_file = NULL;
		xml_step_dat++;
	}

	if (xml_step_dat < 2)
		return 1;

	xml_step_dat = 0;
	xml_step_driver = 0;
	return xml_step_failed ? -1 : 0;
}
