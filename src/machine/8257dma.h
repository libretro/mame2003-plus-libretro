/***************************************************************************

	Intel 8257 DMA Controller

	Ported from current MAME's i8257 (license:BSD-3-Clause,
	copyright-holders:Curt Coder,Carl).

***************************************************************************/

#ifndef DMA8257_H
#define DMA8257_H

#define MAX_DMA8257		1

struct dma8257_interface
{
	int cpunum;
	int clock;
	read8_handler memory_read;
	write8_handler memory_write;
	read8_handler channel_read[4];
	write8_handler channel_write[4];
	void (*tc_callback)(int state);
	int reverse_rw;
};

void dma8257_init(int which, const struct dma8257_interface *intf);
void dma8257_reset(int which);

data8_t dma8257_r(int which, offs_t offset);
void dma8257_w(int which, offs_t offset, data8_t data);
void dma8257_drq_w(int which, int channel, int state);
void dma8257_update(int which);

READ8_HANDLER( dma8257_0_r );
WRITE8_HANDLER( dma8257_0_w );

#endif
