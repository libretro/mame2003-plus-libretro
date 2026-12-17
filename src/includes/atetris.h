/*************************************************************************

	Atari Tetris hardware

*************************************************************************/

/*----------- defined in vidhrdw/atetris.c -----------*/

VIDEO_START( atetris );
VIDEO_UPDATE( atetris );

WRITE8_HANDLER( atetris_videoram_w );
