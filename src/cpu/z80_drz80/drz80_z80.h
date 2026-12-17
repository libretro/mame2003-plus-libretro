#ifndef DRZ80_Z80_H
#define DRZ80_Z80_H

#include "cpuintrf.h"
#include "osd_cpu.h"
#include "drz80.h"

typedef struct {
	struct DrZ80 regs;
	unsigned int nmi_state;
	unsigned int irq_state;
	int previouspc;
	int (*MAMEIrqCallback)(int int_level);
} drz80_regs;

extern  drz80_regs DRZ80;

#define drz80_ICount DRZ80.regs.cycles

void drz80_get_info(UINT32 state, union cpuinfo *info);
extern void drz80_burn(int cycles);
extern unsigned drz80_get_pc (void);
extern void drz80_set_pc (unsigned val);
extern unsigned drz80_get_sp (void);
extern void drz80_set_sp (unsigned val);
extern void drz80_state_save(void *file);
extern void drz80_state_load(void *file);

#ifdef __cplusplus
extern "C" {
#endif
extern void Interrupt(void); /* required for DrZ80 int hack */
#ifdef __cplusplus
} /* End of extern "C" */
#endif

#endif
