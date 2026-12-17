/*************************************************************************

	Coors Light Bowling/Bowl-O-Rama hardware

*************************************************************************/

/*----------- defined in vidhrdw/capbowl.c -----------*/

MACHINE_INIT( capbowl );

VIDEO_START( capbowl );
VIDEO_UPDATE( capbowl );

extern unsigned char *capbowl_rowaddress;

WRITE8_HANDLER( capbowl_rom_select_w );

READ8_HANDLER( capbowl_pagedrom_r );

WRITE8_HANDLER( bowlrama_turbo_w );
READ8_HANDLER( bowlrama_turbo_r );

WRITE8_HANDLER( capbowl_tms34061_w );
READ8_HANDLER( capbowl_tms34061_r );
