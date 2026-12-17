/*************************************************************************

	Sega g80 common sound hardware

*************************************************************************/

WRITE8_HANDLER( sega_sh_speechboard_w );

ADDRESS_MAP_EXTERN(sega_speechboard_map);
ADDRESS_MAP_EXTERN(sega_speechboard_portmap);

extern struct sp0250_interface sega_sp0250_interface;
