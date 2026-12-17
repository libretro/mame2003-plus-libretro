/***************************************************************************

    QS1000 wavetable synthesizer (with its internal 8052)

    The 8052 is a normal CPU of the machine driver (CPU_I8052, clock
    24MHz / I8051_CLOCK_DIVIDER), running the external program ROM; the
    driver maps its ports and calls qs1000_init() to route its MOVX space:

      MOVX 0x0000-0x00ff  external RAM
      MOVX 0x0100-0xffff  (read) program ROM bank, set by qs1000_set_bank():
                          0x100 + bank * bank_stride in the program ROM
                          (bank_stride 0 = no banked ROM, as on the first
                          Eolith boards; 0x7f00 on the SemiCom/Sun boards,
                          0x10000 on the Eolith Vega board)
      MOVX 0x0200-0x0211  (write) wavetable registers

    The wavetable engine is a CUSTOM sound (qs1000_custom_interface) that
    reads its samples from the region given to qs1000_init().

***************************************************************************/

#ifndef QS1000_H
#define QS1000_H

ADDRESS_MAP_EXTERN(qs1000_data_map);
void qs1000_init(int cpunum, int cpu_region, int sample_region, UINT32 bank_stride);
void qs1000_set_bank(int bank);
void qs1000_set_irq(int state);

extern struct CustomSound_interface qs1000_custom_interface;

#endif
