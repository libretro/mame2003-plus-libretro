/***************************************************************************

	Intel 8257 DMA Controller

	Ported from current MAME's i8257 (license:BSD-3-Clause,
	copyright-holders:Curt Coder,Carl).

***************************************************************************/

#include "driver.h"
#include "state.h"
#include "machine/8257dma.h"

#define MODE_CHAN_ENABLE(c,x)		(((c)->transfer_mode >> (x)) & 1)
#define MODE_ROTATING_PRIORITY(c)	(((c)->transfer_mode >> 4) & 1)
#define MODE_EXTENDED_WRITE(c)		(((c)->transfer_mode >> 5) & 1)
#define MODE_TC_STOP(c)				(((c)->transfer_mode >> 6) & 1)
#define MODE_AUTOLOAD(c)			(((c)->transfer_mode >> 7) & 1)

#define MODE_TRANSFER_VERIFY		0
#define MODE_TRANSFER_WRITE			1
#define MODE_TRANSFER_READ			2

#define MAX_BURST					0x10000

struct dma8257
{
	struct dma8257_interface intf;
	int tc;
	int msb;
	int current_channel;
	int last_channel;
	UINT8 transfer_mode;
	UINT8 status;
	UINT8 request;
	UINT8 temp;
	int running;
	UINT16 address[4];
	UINT16 count[4];
	UINT8 mode[4];
};

static struct dma8257 chip[MAX_DMA8257];


static void set_tc(struct dma8257 *c, int state)
{
	if (c->tc != state)
	{
		if (c->intf.tc_callback)
			(*c->intf.tc_callback)(state);
		c->tc = state;
	}
}

static int is_request_active(struct dma8257 *c, int channel)
{
	return ((c->request >> channel) & 1) && MODE_CHAN_ENABLE(c, channel);
}

static int next_channel(struct dma8257 *c)
{
	int priority[4] = { 0, 1, 2, 3 };
	int i;

	if (MODE_ROTATING_PRIORITY(c))
	{
		int last_channel = c->last_channel;
		int channel;

		for (channel = 3; channel >= 0; channel--)
		{
			priority[channel] = last_channel;
			last_channel--;
			if (last_channel < 0) last_channel = 3;
		}
	}

	for (i = 0; i < 4; i++)
		if (is_request_active(c, priority[i]))
		{
			c->current_channel = c->last_channel = priority[i];
			return 1;
		}
	return 0;
}

static void dma_read(struct dma8257 *c)
{
	int ch = c->current_channel;
	offs_t offset = c->address[ch];

	switch (c->mode[ch])
	{
		case MODE_TRANSFER_VERIFY:
			break;

		case MODE_TRANSFER_WRITE:
			c->temp = c->intf.channel_read[ch] ? (*c->intf.channel_read[ch])(offset) : 0;
			break;

		case MODE_TRANSFER_READ:
			c->temp = c->intf.memory_read ? (*c->intf.memory_read)(offset) : 0;
			break;
	}
}

static void dma_write(struct dma8257 *c)
{
	int ch = c->current_channel;
	offs_t offset = c->address[ch];

	switch (c->mode[ch])
	{
		case MODE_TRANSFER_VERIFY:
			break;

		case MODE_TRANSFER_WRITE:
			if (c->intf.memory_write)
				(*c->intf.memory_write)(offset, c->temp);
			break;

		case MODE_TRANSFER_READ:
			if (c->intf.channel_write[ch])
				(*c->intf.channel_write[ch])(offset, c->temp);
			break;
	}
}

static void advance(struct dma8257 *c)
{
	int ch = c->current_channel;
	int tc = c->tc;
	int al = (MODE_AUTOLOAD(c) && (ch == 2));

	set_tc(c, 0);
	if (tc)
	{
		c->status |= 1 << ch;

		if (al)
		{
			/* autoinitialize */
			c->address[2] = c->address[3];
			c->count[2] = c->count[3];
			c->mode[2] = c->mode[3];
		}
		else if (MODE_TC_STOP(c))
			/* disable channel */
			c->transfer_mode &= ~(1 << ch);
	}

	if (!(al && tc))
	{
		c->count[ch] = (c->count[ch] - 1) & 0x3fff;
		c->address[ch]++;
	}
}

static void run(struct dma8257 *c)
{
	int clocks = 0, transfers = 0;

	if (c->running)
		return;
	c->running = 1;

	set_tc(c, 0);
	if (next_channel(c))
	{
		clocks += 2;
		do
		{
			int ch = c->current_channel;

			set_tc(c, 0);
			dma_read(c);
			if (MODE_EXTENDED_WRITE(c))
				dma_write(c);
			if (c->count[ch] == 0 && c->mode[ch] != MODE_TRANSFER_READ)
				set_tc(c, 1);
			if (!MODE_EXTENDED_WRITE(c))
				dma_write(c);
			if (c->count[ch] == 0 && c->mode[ch] == MODE_TRANSFER_READ)
				set_tc(c, 1);
			advance(c);
			clocks += 4;
		} while (++transfers < MAX_BURST && next_channel(c));

		c->current_channel = -1;
	}

	c->running = 0;

	if (clocks && c->intf.clock && cpu_getactivecpu() == c->intf.cpunum)
	{
		double cpu_clock = Machine->drv->cpu[c->intf.cpunum].cpu_clock;
		activecpu_adjust_icount(-(int)(clocks * cpu_clock / c->intf.clock + 0.5));
	}
}


void dma8257_reset(int which)
{
	struct dma8257 *c = &chip[which];
	int ch;

	c->transfer_mode = 0;
	c->status = 0;
	c->msb = 0;
	c->current_channel = -1;
	c->last_channel = 3;
	c->tc = 0;
	c->temp = 0;
	c->running = 0;
	for (ch = 0; ch < 4; ch++)
	{
		c->address[ch] = 0;
		c->count[ch] = 0;
		c->mode[ch] = 0;
	}
}

void dma8257_init(int which, const struct dma8257_interface *intf)
{
	struct dma8257 *c = &chip[which];

	c->intf = *intf;
	c->request = 0;
	dma8257_reset(which);

	state_save_register_int   ("dma8257", which, "tc",              &c->tc);
	state_save_register_int   ("dma8257", which, "msb",             &c->msb);
	state_save_register_int   ("dma8257", which, "last_channel",    &c->last_channel);
	state_save_register_UINT8 ("dma8257", which, "transfer_mode",   &c->transfer_mode, 1);
	state_save_register_UINT8 ("dma8257", which, "status",          &c->status, 1);
	state_save_register_UINT8 ("dma8257", which, "request",         &c->request, 1);
	state_save_register_UINT8 ("dma8257", which, "temp",            &c->temp, 1);
	state_save_register_UINT16("dma8257", which, "address",         c->address, 4);
	state_save_register_UINT16("dma8257", which, "count",           c->count, 4);
	state_save_register_UINT8 ("dma8257", which, "mode",            c->mode, 4);
}


data8_t dma8257_r(int which, offs_t offset)
{
	struct dma8257 *c = &chip[which];
	data8_t data = 0;

	offset &= 0x0f;
	if (!(offset & 8))
	{
		int channel = (offset >> 1) & 0x03;

		if (!(offset & 1))
		{
			/* address register */
			data = c->msb ? (c->address[channel] >> 8) : (c->address[channel] & 0xff);
		}
		else
		{
			if (c->msb)
			{
				data = c->count[channel] >> 8;
				if (c->intf.reverse_rw && c->mode[channel])
					data |= (c->mode[channel] == 1) ? 0x80 : 0x40;
				else
					data |= c->mode[channel] << 6;
			}
			else
				data = c->count[channel] & 0xff;
		}
		c->msb = !c->msb;
	}
	else if (offset == 8)
	{
		data = c->status;
		/* clear TC bits */
		c->status &= 0xf0;
	}

	return data;
}

void dma8257_w(int which, offs_t offset, data8_t data)
{
	struct dma8257 *c = &chip[which];

	offset &= 0x0f;
	if (!(offset & 8))
	{
		int channel = (offset >> 1) & 0x03;

		if (!(offset & 1))
		{
			/* address register */
			if (c->msb)
			{
				c->address[channel] = (data << 8) | (c->address[channel] & 0xff);
				if (MODE_AUTOLOAD(c) && channel == 2)
					c->address[3] = (data << 8) | (c->address[3] & 0xff);
			}
			else
			{
				c->address[channel] = (c->address[channel] & 0xff00) | data;
				if (MODE_AUTOLOAD(c) && channel == 2)
					c->address[3] = (c->address[3] & 0xff00) | data;
			}
		}
		else
		{
			if (c->msb)
			{
				c->count[channel] = ((data & 0x3f) << 8) | (c->count[channel] & 0xff);
				c->mode[channel] = data >> 6;
				if (c->intf.reverse_rw && c->mode[channel])
					c->mode[channel] = (c->mode[channel] == 1) ? 2 : 1;
				if (MODE_AUTOLOAD(c) && channel == 2)
				{
					c->count[3] = ((data & 0x3f) << 8) | (c->count[3] & 0xff);
					c->mode[3] = c->mode[2];
				}
			}
			else
			{
				c->count[channel] = (c->count[channel] & 0xff00) | data;
				if (MODE_AUTOLOAD(c) && channel == 2)
					c->count[3] = (c->count[3] & 0xff00) | data;
			}
		}
		c->msb = !c->msb;
	}
	else if (offset == 8)
		c->transfer_mode = data;

	if ((c->transfer_mode & c->request & 0x0f) != 0)
		run(c);
}

void dma8257_drq_w(int which, int channel, int state)
{
	struct dma8257 *c = &chip[which];

	if (state)
		c->request |= 1 << channel;
	else
		c->request &= ~(1 << channel);
}

void dma8257_update(int which)
{
	struct dma8257 *c = &chip[which];

	if ((c->transfer_mode & c->request & 0x0f) != 0)
		run(c);
}

READ8_HANDLER( dma8257_0_r )  { return dma8257_r(0, offset); }
WRITE8_HANDLER( dma8257_0_w ) { dma8257_w(0, offset, data); }
