#define CPUTAG_T5182 "T5182"

MACHINE_DRIVER_EXTERN( t5182_audio );

extern WRITE8_HANDLER(t5182_sound_irq_w );
extern READ8_HANDLER(t5182_sharedram_semaphore_snd_r);
extern READ8_HANDLER(t5182_sharedram_semaphore_main_r);	/* T5182 port 0x20 */
extern READ8_HANDLER(t5182shared_r);
extern WRITE8_HANDLER(t5182_sharedram_semaphore_main_acquire_w);
extern WRITE8_HANDLER(t5182_sharedram_semaphore_main_release_w);
extern WRITE8_HANDLER(t5182shared_w);

extern UINT8 *t5182_sharedram;

/* the T5182 port writes, for a driver giving the T5182 its own port map */
extern WRITE8_HANDLER(t5182_ym2151_irq_ack_w);
extern WRITE8_HANDLER(t5182_cpu_irq_ack_w);
extern WRITE8_HANDLER(t5182_sharedram_semaphore_snd_acquire_w);
extern WRITE8_HANDLER(t5182_sharedram_semaphore_snd_release_w);
