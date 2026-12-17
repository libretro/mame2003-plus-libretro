#ifndef YMZ770_H
#define YMZ770_H

/* Yamaha YMZ774 (the YMZ770C of the CV1000 is declared in includes/cv1k.h) */
extern struct CustomSound_interface ymz774_custom_interface;
READ8_HANDLER( ymz774_r );
WRITE8_HANDLER( ymz774_w );
void ymz770_reset_chip(void);

#endif
