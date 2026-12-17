/*************************************************************************

	Atari Dominos hardware

*************************************************************************/

/*----------- defined in machine/dominos.c -----------*/

READ8_HANDLER( dominos_port_r );
READ8_HANDLER( dominos_sync_r );
WRITE8_HANDLER( dominos_attract_w );
WRITE8_HANDLER( dominos_tumble_w );
WRITE8_HANDLER( dominos_lamp2_w );
WRITE8_HANDLER( dominos_lamp1_w );

void dominos_ac_signal_flip(int dummy);

/*----------- defined in vidhrdw/dominos.c -----------*/

VIDEO_UPDATE( dominos );

extern unsigned char *dominos_sound_ram;
