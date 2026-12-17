#ifndef C68000_H
#define C68000_H
#include "cyclone.h"
#include "cpuintrf.h"

typedef struct
{
        struct Cyclone regs;
        int pending_interrupts;
        int (*MAMEIrqCallback)(int int_level);
} Cyclone_Regs;

extern Cyclone_Regs cyclone;

#define cyclone_ICount  cyclone.regs.cycles

#define cyclone_INT_NONE 0							  
#define cyclone_IRQ_1    1
#define cyclone_IRQ_2    2
#define cyclone_IRQ_3    3
#define cyclone_IRQ_4    4
#define cyclone_IRQ_5    5
#define cyclone_IRQ_6    6
#define cyclone_IRQ_7    7
#define cyclone_INT_ACK_AUTOVECTOR    -1
#define cyclone_STOP     0x10

void cyclone_get_info(UINT32 state, union cpuinfo *info);

#endif
