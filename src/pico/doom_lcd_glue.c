/*
 *  doom_lcd_glue.c — Doom on an SPI LCD (DOOM_LCD), in place of
 *  pico_hdmi_glue.c: the ILI9341 of the Adafruit Fruit Jam Touch Deck, or the
 *  ST7789 of the PicoPocket handhelds (LCD_ST7789).
 *
 *  The display is driven by the scan-out engine of pico_shared's standalone
 *  ili9341 driver (3rdparty/pico_shared_drivers/drivers/ili9341): core1 runs
 *  its interrupts and a steady 60 Hz tick that stands in for the HDMI vertical
 *  sync. i_video.c keeps its HSTX structure: the tick calls the vsync callback
 *  and core1's main loop calls the background task, which converts the frame
 *  into doom_rgb_fb (RGB555) and asks for a send with doom_lcd_present(). The
 *  panel is written in ON_DEMAND mode: a send starts only after a frame is
 *  complete, and the next conversion waits until the send has read it
 *  (doom_lcd_busy), so the picture never tears.
 *
 *  There is no HDMI audio: the sound always takes the path that DVI mode uses
 *  on the HDMI boards (doom_audio_dvi stays true): I2S on the Fruit Jam, whose
 *  speaker plays unless headphones are plugged in, or the PWM speaker of the
 *  PicoPocket.
 *
 *  The ST7789 has no MISO on the PicoPocket, so there is no read-back of its
 *  scan line and the sends are not locked to its refresh. Its colours are
 *  inverted or not as /lcd.txt on the SD card says (INVERT=1 or INVERT=0), the
 *  file the emulators and pico-bootLoader write for their Invert Colors
 *  setting; without it, LCD_INVERT_COLORS of the cflags header.
 */

#include "pico_hdmi_glue.h"

#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "hardware/dma.h"
#include "hardware/sync.h"

#include "ili9341.h"
#include "ili9341_scan.h"
#include "ili9341_tick.h"

#include "doom_sdcard.h"     // doom_sd_read_file: /lcd.txt (ST7789)
#include "audio_i2s.h"       // pico_shared: audio_i2s_muteInternalSpeaker
#include "pwm_audio.h"       // pico_shared: PWM audio jack (no-op stubs without one)
#include "tlv320dac3100.h"   // pico_shared: tlv320_poll_headphone

#include <stdio.h>
#include <strings.h>

#ifndef LCD_SPI_MAX_HZ
#define LCD_SPI_MAX_HZ 62500000
#endif
#ifndef LCD_SPI_READ_HZ
#define LCD_SPI_READ_HZ 6000000
#endif
#ifndef LCD_SPI_MODE
// Mode 3: the PL022 sends 16-bit words back to back only with SPH=1.
#define LCD_SPI_MODE 3
#endif
#ifndef LCD_FLIP_X
#define LCD_FLIP_X 0
#endif
#ifndef LCD_FLIP_Y
#define LCD_FLIP_Y 0
#endif
#ifndef LCD_PIN_HOLD_HIGH
#define LCD_PIN_HOLD_HIGH -1
#endif
// Panel refresh calibrated to 60.000 Hz, and a "vertical blank" as long as the
// one of 640x480 HDMI (45 of 525 lines).
#define LCD_FRAME_MHZ 60000
#define LCD_VBLANK_US 1430

volatile doom_audio_sink_t doom_audio_sink = DOOM_SINK_HEADPHONES;
volatile bool doom_audio_dvi = true;

static bool hp_in;
static bool route_dirty = true;

// core1's stack, 4 KB at DOOM_LCD_CORE1_STACK_ADDRESS (fruitjamtd_cflags.h):
// above Doom's zone heap, where the HDMI boards keep their audio ring, so it
// costs no zone memory. Else a static array.
#define DOOM_LCD_CORE1_STACK_BYTES 4096
#ifdef DOOM_LCD_CORE1_STACK_ADDRESS
static uint32_t *const doom_lcd_core1_stack = (uint32_t *)DOOM_LCD_CORE1_STACK_ADDRESS;
#else
static uint32_t doom_lcd_core1_stack[DOOM_LCD_CORE1_STACK_BYTES / 4] __attribute__((aligned(8)));
#endif
static video_output_vsync_cb_t vsync_cb;
static video_output_task_fn bg_task;
static uint dma_ch;
static bool started;

#if LCD_ST7789
#define LCD_PANEL_NAME "ST7789"
// Colour inversion of the ST7789 from /lcd.txt, as pico_shared's
// loadLcdSettings() reads it: a line "INVERT=1" or "INVERT=0". Before
// ili9341_init(), which sends the value set last. The card is mounted by then
// (i_main.c); no card or no file keeps LCD_INVERT_COLORS.
static void doom_lcd_load_invert(void)
{
    char text[128];
    uint32_t got = 0;
    if (!doom_sd_read_file("/lcd.txt", text, sizeof(text) - 1, &got)) {
        return;
    }
    text[got] = 0;
    for (const char *p = text; *p;) {
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (strncasecmp(p, "INVERT", 6) == 0) {
            p += 6;
            while (*p == ' ' || *p == '\t' || *p == '=') {
                p++;
            }
            if (*p == '0' || *p == '1') {
                ili9341_set_invert(*p == '1');
            }
        }
        while (*p && *p != '\n') {
            p++;
        }
        if (*p) {
            p++;
        }
    }
}
#else
#define LCD_PANEL_NAME "ILI9341"
#endif

// The tick, in an interrupt on core1.
static void __not_in_flash_func(on_tick)(bool vblank_start)
{
    if (vblank_start && vsync_cb) {
        vsync_cb();
    }
}

static void __not_in_flash_func(doom_lcd_core1_run)(void)
{
    lcd_tick_start(on_tick, LCD_VBLANK_US);
    lcd_scan_core_start(dma_ch);
    while (true) {
        const video_output_task_fn task = bg_task;
        if (task) {
            task();
        }
    }
}

void doom_hdmi_init(video_output_scanline_cb_t scanline_cb,
                    video_output_vsync_cb_t vsync,
                    video_output_task_fn task,
                    uint32_t audio_sample_rate)
{
    (void)scanline_cb;        // the LCD has no scan lines
    (void)audio_sample_rate;  // no HDMI audio
    if (started) {
        return;
    }
    const ili9341_config_t c = {
        .spi = LCD_SPI,
        .pin_sck = LCD_PIN_SCK,
        .pin_mosi = LCD_PIN_MOSI,
        .pin_miso = LCD_PIN_MISO,
        .pin_cs = LCD_PIN_CS,
        .pin_dc = LCD_PIN_DC,
        .pin_rst = LCD_PIN_RST,
        .pin_bl = LCD_PIN_BL,
        .pin_hold_high = LCD_PIN_HOLD_HIGH,
        .write_hz = LCD_SPI_MAX_HZ,
        .read_hz = LCD_SPI_READ_HZ,
        .spi_mode = LCD_SPI_MODE,
        .flip_x = LCD_FLIP_X,
        .flip_y = LCD_FLIP_Y,
    };
#if LCD_ST7789
    doom_lcd_load_invert();
#endif
    ili9341_init(&c, LCD_FRAME_MHZ);
    lcd_scan_init();
    lcd_scan_set_mode(LCD_SCAN_ON_DEMAND);
    // Claimed here, on core0; lcd_scan_core_start() takes a claimed channel as it is.
    dma_ch = (uint)dma_claim_unused_channel(true);
    vsync_cb = vsync;
    bg_task = task;
    route_dirty = true;
    started = true;
    multicore_launch_core1_with_stack(doom_lcd_core1_run, doom_lcd_core1_stack,
                                      DOOM_LCD_CORE1_STACK_BYTES);
#if LCD_ST7789
    printf("LCD: colors %sinverted (/lcd.txt)\n", ili9341_get_invert() ? "" : "not ");
#endif
    // Without MISO (the PicoPocket's ST7789) the refresh is not measured: 0.
    const ili9341_info_t *info = ili9341_get_info();
    if (info->frame_mhz) {
        printf("Doom LCD video initialised (" LCD_PANEL_NAME ", %lu Hz SPI, %lu.%03lu Hz refresh).\n",
               (unsigned long)info->write_hz,
               (unsigned long)(info->frame_mhz / 1000),
               (unsigned long)(info->frame_mhz % 1000));
    } else {
        printf("Doom LCD video initialised (" LCD_PANEL_NAME ", %lu Hz SPI, refresh not measured).\n",
               (unsigned long)info->write_hz);
    }
}

// The whole screen shows src, scaled to 320x240 as the HDMI picture fills 640x480.
// Takes effect at the next send.
void doom_lcd_show(const void *base, uint16_t w, uint16_t h, bool idx8, const uint16_t *lut565)
{
    const lcd_source_t src = {
        .base = base,
        .stride = w,
        .w = w,
        .h = h,
        .fmt = idx8 ? LCD_FMT_IDX8 : LCD_FMT_RGB555,
        .lut = lut565,
        .rowmap = NULL,
    };
    const lcd_rect_t dst = {0, 0, ILI9341_WIDTH, ILI9341_HEIGHT};
    lcd_scan_set_view(&src, &dst);
}

bool __not_in_flash_func(doom_lcd_busy)(void)
{
    return lcd_scan_fb_busy();
}

void __not_in_flash_func(doom_lcd_present)(void)
{
    lcd_scan_present(NULL);
}

void doom_hdmi_set_dvi(bool dvi)
{
    (void)dvi; // no HDMI connector
}

// pico_hdmi is used for its headers only (DOOM_LCD links no HDMI driver), and
// doom_boot.c and i_picosound.c still call these two.
bool video_output_get_dvi_mode(void)
{
    return false;
}

uint32_t hstx_di_queue_get_level(void)
{
    return 0;
}

// No HDMI audio. Only a PWM output takes the samples here: none on the Touch
// Deck (a no-op), the speaker on the PicoPocket.
void __not_in_flash_func(hstx_push_audio_sample)(int left, int right)
{
    pwm_audio_push(left, right);
}

// As DVI mode on the HDMI boards: the I2S output always, the speaker unless
// headphones are plugged in.
void doom_poll_headphone(void)
{
    enum headphone_toggle_t ev = tlv320_poll_headphone();
    if (ev == HP_TOGGLE_CONNECT || ev == HP_TOGGLE_DISCONNECT) {
        hp_in = (ev == HP_TOGGLE_CONNECT);
        route_dirty = true;
    }
    if (!route_dirty) {
        return;
    }
    route_dirty = false;
    doom_audio_sink = DOOM_SINK_HEADPHONES;
#if DOOM_AUDIO_EXCLUSIVE_SINK
    audio_i2s_muteInternalSpeaker(hp_in);
#endif
}
