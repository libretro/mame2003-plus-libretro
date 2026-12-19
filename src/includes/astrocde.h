/* defined in machine/astrocde.c */

extern UINT8 *wow_protected_ram;
extern size_t wow_protected_ram_size;

READ8_HANDLER( seawolf2_controller1_r );
READ8_HANDLER( seawolf2_controller2_r );
WRITE8_HANDLER( ebases_trackball_select_w );
READ8_HANDLER( ebases_trackball_r );
WRITE8_HANDLER( ebases_io_w );
READ8_HANDLER( spacezap_io_r );
WRITE8_HANDLER( wow_ramwrite_enable_w );
READ8_HANDLER( wow_protected_ram_r );
WRITE8_HANDLER( wow_protected_ram_w );
NVRAM_HANDLER( robby_nvram );
READ8_HANDLER( robby_nvram_r );
WRITE8_HANDLER( robby_nvram_w );
WRITE8_HANDLER( profpac_banksw_w );
void profpac_init_banks(void);
void astrocde_machine_state_register(void);
WRITE8_HANDLER( profpac_page_select_w );
WRITE8_HANDLER( profpac_screenram_ctrl_w );
READ8_HANDLER( profpac_nvram_r );
WRITE8_HANDLER( profpac_nvram_w );

/* defined in vidrhdw/astrocde.c */

extern UINT8 *wow_videoram;
extern read8_handler astrocde_videoram_r;

PALETTE_INIT( astrocde );
VIDEO_UPDATE( seawolf2 );
READ8_HANDLER( wow_intercept_r );
WRITE8_HANDLER( wow_videoram_w );
WRITE8_HANDLER( astrocde_magic_expand_color_w );
WRITE8_HANDLER( astrocde_magic_control_w );
WRITE8_HANDLER( wow_magicram_w );
WRITE8_HANDLER( astrocde_pattern_board_w );
VIDEO_UPDATE( astrocde );
READ8_HANDLER( wow_video_retrace_r );
WRITE8_HANDLER( astrocde_interrupt_vector_w );
WRITE8_HANDLER( astrocde_interrupt_enable_w );
WRITE8_HANDLER( astrocde_interrupt_w );
INTERRUPT_GEN( wow_interrupt );
INTERRUPT_GEN( gorf_interrupt );
READ8_HANDLER( gorf_timer_r );
READ8_HANDLER( gorf_io_1_r );
READ8_HANDLER( gorf_io_2_r );
VIDEO_START( astrocde );
VIDEO_START( astrocde_stars );
WRITE8_HANDLER( astrocde_mode_w );
WRITE8_HANDLER( astrocde_vertical_blank_w );
WRITE8_HANDLER( astrocde_colour_register_w );
WRITE8_HANDLER( astrocde_colour_split_w );
WRITE8_HANDLER( astrocde_colour_block_w );
READ8_HANDLER( robby_io_r );
WRITE8_HANDLER( profpac_videoram_w );
VIDEO_UPDATE( profpac );
READ8_HANDLER( profpac_intercept_r );
VIDEO_START( profpac );
READ8_HANDLER( profpac_io_1_r );
READ8_HANDLER( profpac_io_2_r );

/* defined in sndhrdw/astrocade.c */

extern const char *wow_sample_names[];

int  wow_sh_start(const struct MachineSound *msound);
void wow_sh_update(void);
READ8_HANDLER( wow_speech_r );
READ8_HANDLER( wow_port_2_r );
READ8_HANDLER( wow_io_r );

/* defined in sndhrdw/gorf.c */

extern const char *gorf_sample_names[];

int  gorf_sh_start(const struct MachineSound *msound);
void gorf_sh_update(void);
READ8_HANDLER( gorf_speech_r );
READ8_HANDLER( gorf_port_2_r );
WRITE8_HANDLER( gorf_sound_control_a_w );










