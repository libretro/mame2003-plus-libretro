/***************************************************************************

   cchip.c

Mega Blast: the C-Chip is simply used as RAM, the game doesn't even bother
to change banks. It does read the chip id though. The dump is confirmed to
be from an original board.

The games that need the real C-Chip program (Operation Wolf, Rainbow
Islands, Bonze Adventure, Volfied and Superman) run the uPD78C11 MCU, see
machine/taitocchip.c.

***************************************************************************/

#include "driver.h"

/* Mega Blast */

data16_t *cchip_ram;

WRITE16_HANDLER( cchip2_word_w )
{
    log_cb(RETRO_LOG_DEBUG, LOGPRE "cchip2_w pc: %06x offset %04x: %02x\n", activecpu_get_pc(), offset, data);

    COMBINE_DATA(&cchip_ram[offset]);
}

READ16_HANDLER( cchip2_word_r )
{
	/* C-Chip ID */

	if (offset == 0x401)
	{
		return 0x01;
	}

	log_cb(RETRO_LOG_DEBUG, LOGPRE "cchip2_r offset: %04x\n", offset);

	return cchip_ram[offset];
}
