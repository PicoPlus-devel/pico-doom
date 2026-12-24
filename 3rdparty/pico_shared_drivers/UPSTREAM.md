A vendored subset of pico_shared (https://github.com/fhoedemakers/pico_shared), taken over
from fruitjam-doom.

pico_hdmi/: video_output.c, hstx_data_island_queue.c and hstx_data_island_queue.h were re-copied
on 2026-11-11 from pico_shared 722f019, unchanged. This brings real DVI 1.0 output in DVI mode
(3e19ce0, PICO_HDMI_DVI_USE_DATA_ISLANDS 0), the HSTX block reset on start and resync (a252e47)
and the split back porch of DVI lines (722f019). CMakeLists.txt keeps its local queue size and
NOHSTXCLOCK and now links hardware_resets explicitly. hstx.c is not built.

pico_hdmi/hstx.h: local change, the second declaration of video_output_core1_run() is removed
(it comes from video_output.h and tripped -Wredundant-decls). The HSTX_CUSTOM_FRAME_SIZE block
of upstream is not taken; it belongs to hstx.c.

pwm_audio/ and drivers/ili9341/: re-copied on 2026-12-21 from pico_shared a90ae7c (in
main since 645237e), unchanged. This brings the single PWM speaker of the PicoPocket (PWM_AUDIO_PIN_R -1,
with a fade between silence and sound so the speaker does not pop) and the volume setting, and
the ST7789 panel (LCD_ST7789) with colour inversion, the panel check and its recovery.
The local addition pwm_audio_get_fill() is gone: i_picosound.c uses upstream's
pwm_audio_queued_frames(), which returns the same ring fill.
