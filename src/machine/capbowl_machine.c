/***************************************************************************

	Coors Light Bowling/Bowl-O-Rama hardware

***************************************************************************/

#include "driver.h"
#include "machine/ticket.h"

static int currentaddress = 0;
static int GRHighByte = 0;
static int GRMidByte  = 0;
static int GRLowByte = 0;

MACHINE_INIT( capbowl )
{
	memory_configure_bank(1, 0, (memory_region_length(REGION_CPU1) - 0x10000) / 0x4000, memory_region(REGION_CPU1) + 0x10000, 0x4000);
	/* Initialize the ticket dispenser to 100 milliseconds */
	/* (I'm not sure what the correct value really is) */
	ticket_dispenser_init(100, TICKET_MOTOR_ACTIVE_HIGH, TICKET_STATUS_ACTIVE_LOW);
}


WRITE8_HANDLER( capbowl_rom_select_w )
{
	memory_set_bank(1, ((data & 0x0c) >> 1) + (data & 0x01));
}


/*
	Write to GR Address upper word (2 bits)
*/
WRITE8_HANDLER( bowlrama_turbo_w )
{
	switch( offset )
	{
		case 0x08:	  /* Write address high byte (only 2 bits used) */
			GRHighByte = data;
			break;

		case 0x17:    /* Write address mid byte (8 bits)   */
			GRMidByte = data;
			break;

		case 0x18:	  /* Write Address low byte (8 bits)   */
			GRLowByte = data;
			break;

		default:
			log_cb(RETRO_LOG_DEBUG, LOGPRE "PC=%04X Write to unsupported Turbo address %02X Data=%02X\n",activecpu_get_pc(),offset, data);
	}

	currentaddress = ((GRHighByte << 16) | (GRMidByte << 8) | GRLowByte);
}


READ8_HANDLER( bowlrama_turbo_r )
{
	int ret = 0;
	int data = memory_region(REGION_GFX1)[currentaddress];

	switch (offset)
	{
	case 0:	/* Read Mask */

		/*  Graphics data are 4bpp (2 pixels per byte).
			This function returns 0's for new pixel data.
			This allows data to be read as a mask, AND the mask with
			the screen data, then OR new data read by read data command.
		*/

		if(!(data & 0xf0))
		{
			ret = 0xf0;  /* High nibble is transparent */
		}

		if(!(data & 0x0f))
		{
			ret |= 0x0f;  /* Low nibble is transparent */
		}

		break;

	case 4: /* Read data and increment address */

		ret	= data;

		currentaddress = (currentaddress + 1) & 0x3ffff;

		GRHighByte = (currentaddress >> 16);
		GRMidByte  = (currentaddress >> 8) & 0xff;
		GRLowByte  = (currentaddress & 0xff);

		break;

	default:
		log_cb(RETRO_LOG_DEBUG, LOGPRE "PC=%04X Read from unsupported Turbo address %02X\n",activecpu_get_pc(),offset);
	}

	return ret;
}
