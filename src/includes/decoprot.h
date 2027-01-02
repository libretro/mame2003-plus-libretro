READ16_HANDLER( deco16_60_prot_r );
READ16_HANDLER( deco16_66_prot_r );
READ16_HANDLER( deco16_104_prot_r );
READ16_HANDLER( deco16_104_cninja_prot_r );
READ16_HANDLER( dietgo_104_prot_r );
READ16_HANDLER( deco16_104_rohga_prot_r );
READ16_HANDLER( deco16_146_funkyjet_prot_r );
READ16_HANDLER( deco16_146_nitroball_prot_r );
READ16_HANDLER( deco16_104_pktgaldx_prot_r );
READ32_HANDLER( deco32_fghthist_prot_r );

WRITE16_HANDLER( deco16_60_prot_w );
WRITE16_HANDLER( deco16_66_prot_w );
WRITE16_HANDLER( deco16_104_prot_w );
WRITE16_HANDLER( deco16_104_cninja_prot_w );
WRITE16_HANDLER( dietgo_104_prot_w );
WRITE16_HANDLER( deco16_104_rohga_prot_w );
WRITE16_HANDLER( deco16_146_funkyjet_prot_w );
WRITE16_HANDLER( deco16_146_nitroball_prot_w );
WRITE16_HANDLER( deco16_104_pktgaldx_prot_w );
WRITE32_HANDLER( deco32_fghthist_prot_w );

void deco146_init(UINT16 (*port_a)(void), UINT16 (*port_b)(void), UINT16 (*port_c)(void));
void deco146_reset(void);
UINT16 deco146_read_data(int address);
void deco146_write_data(int address, data16_t data, data16_t mem_mask);

extern data16_t *deco16_prot_ram;
extern data32_t *deco32_prot_ram;
