/***************************************************************************

    QS1000 wavetable synthesizer (with its internal 8052)

    The 8052 is a normal CPU of the machine driver (CPU_I8052, clock
    24MHz / I8051_CLOCK_DIVIDER), running the external program ROM; the
    driver maps its ports and calls qs1000_init() to route its MOVX space:

      MOVX 0x0000-0x00ff  external RAM
      MOVX 0x0100-0xffff  (read) program ROM bank, set by qs1000_set_bank()
                          (only when "banked", as on the SemiCom/Sun boards)
      MOVX 0x0200-0x0211  (write) wavetable registers

    The wavetable engine is a CUSTOM sound (qs1000_custom_interface) that
    reads its samples from the region given to qs1000_init().

***************************************************************************/

#ifndef QS1000_H
#define QS1000_H

void qs1000_init(int cpunum, int cpu_region, int sample_region, int banked);
void qs1000_set_bank(int bank);
void qs1000_set_irq(int state);

extern struct CustomSound_interface qs1000_custom_interface;

#endif
