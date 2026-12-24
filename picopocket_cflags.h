#ifndef PICOPOCKET_CFLAGS_H
#define PICOPOCKET_CFLAGS_H 1
// HW_CONFIG 20: the PicoPocket and PicoPocket Royale handhelds (Megazoid's Hut)
// with a Raspberry Pi Pico 2: no PSRAM, 4 MB of flash, a 320x240 ST7789 SPI LCD
// (src/pico/doom_lcd_glue.c, in place of HDMI), eight buttons on GPIO pins, a
// speaker on PWM and a microSD card. The two differ in the panel: the
// PicoPocket's 2-inch panel needs its colours inverted, the Royale's 2.8-inch
// panel does not; that is /lcd.txt on the SD card (see doom_lcd_glue.c).
// Values as pico_shared BoardConfigs.cmake HW_CONFIG 20. Only doom_tiny (the
// shareware WHX in flash) is built for it: doom_tiny_full needs PSRAM.
#define PICO_SCANVIDEO_COLOR_PIN_BASE 8
#define PICO_SCANVIDEO_PIXEL_RCOUNT 5
#define PICO_SCANVIDEO_PIXEL_GCOUNT 5
#define PICO_SCANVIDEO_PIXEL_BCOUNT 5
// also affects palette conversion for hstx! pico_hdmi expects RGB555.
#define PICO_SCANVIDEO_PIXEL_RSHIFT 10
#define PICO_SCANVIDEO_PIXEL_GSHIFT 5
#define PICO_SCANVIDEO_PIXEL_BSHIFT 0
#define PICO_SCANVIDEO_SYNC_PIN_BASE 6
// SD pins, on hardware SPI1. SD_TX = MOSI, SD_RX = MISO.
#define SD_TX 11
#define SD_RX 12
#define SD_SCK 10
#define SD_CS 13
#define USE_SD 1
#define USE_HSTX 1
// The LCD in place of HDMI (also set by the build scripts' -DUSE_LCD=1, which
// selects doom_lcd_glue.c). Defined here as well so that every source file
// sees it. The console runs on the UART, TX GPIO 0 and RX GPIO 1.
#define DOOM_LCD 1

// --- LCD (3rdparty/pico_shared_drivers/drivers/ili9341, LCD_ST7789) ----------
#define LCD_ST7789 1
#define LCD_SPI spi0
#define LCD_PIN_SCK 18
#define LCD_PIN_MOSI 19
#define LCD_PIN_MISO -1          // not wired: no scan line read-back
#define LCD_PIN_CS 21
#define LCD_PIN_DC 17
#define LCD_PIN_RST 20
#define LCD_PIN_BL 16
// clk_peri is 384 MHz (i_main.c), so 64 MHz is the divisor 6.
#define LCD_SPI_MAX_HZ 64000000
#define LCD_FLIP_X 0
#define LCD_FLIP_Y 1
// The default when /lcd.txt does not say: not inverted (the Royale's panel).
#define LCD_INVERT_COLORS 0
// core1's 4 KB stack (src/pico/doom_lcd_glue.c), above Doom's zone heap, as on
// the Touch Deck (fruitjamtd_cflags.h).
#define DOOM_LCD_CORE1_STACK_ADDRESS 0x20076000u

// --- Audio: the speaker on PWM, no I2S DAC ----------------------------------
// Driver 0 = PICO_AUDIO_I2S_DRIVER_NONE (see audio_i2s.h): i_picosound.c skips
// the I2S setup, and the PWM output alone plays and paces the mixer.
#define DOOM_AUDIO_I2S_DRIVER 0
#define PICO_AUDIO_I2S_DATA_PIN -1
#define PICO_AUDIO_I2S_CLOCK_PIN_BASE -1
#define PICO_AUDIO_I2S_CLOCK_PINS_SWAPPED 0
#define PICO_AUDIO_I2S_PIO 1
#define PICO_AUDIO_I2S_RESET_PIN -1
#define PICO_AUDIO_I2S_INTERRUPT_PIN -1
#define PICO_AUDIO_I2S_INTERRUPT_IS_BUTTON 0
// One speaker on GPIO 15, driven by a transistor (the Royale adds an amplifier
// with a volume wheel and a headphone jack). PWM_AUDIO_PIN_R -1: the vendored
// pwm_audio mixes both channels into it, and fades between silence and sound
// so that the speaker does not pop.
#define PWM_AUDIO_PIN_L 15
#define PWM_AUDIO_PIN_R -1
// No TLV320 codec and no Wii extension port. WIIPAD_I2C must stay a valid i2c
// instance: tlv320dac3100.c uses it as an i2c_inst_t* in always-compiled code.
#define WIIPAD_I2C i2c1
#define WII_PIN_SDA -1
#define WII_PIN_SCL -1
// The sound rate of the other boards.
#undef PICO_SOUND_SAMPLE_FREQ
#define PICO_SOUND_SAMPLE_FREQ 48000

// --- Buttons (src/pico/doom_gpiopad.c) --------------------------------------
// To ground, with the internal pull-ups. X (top left) is Select, Y (top right)
// is Start. Read as a NES pad, so the four-button NES layout is the default
// here (m_controls.c); Options -> Nes Pad still switches it off.
#ifndef DOOM_GPIO_PAD
#define DOOM_GPIO_PAD 1
#endif
#define DOOM_PAD_RIGHT 2
#define DOOM_PAD_LEFT 3
#define DOOM_PAD_UP 4
#define DOOM_PAD_DOWN 5
#define DOOM_PAD_B 6
#define DOOM_PAD_A 7
#define DOOM_PAD_SELECT 9
#define DOOM_PAD_START 8
#define DOOM_NES_PAD_DEFAULT 1

// Native USB host on the Pico 2's own port (a controller through an OTG
// adapter): no HAS_USBPIO / PIN_USB_HOST_* here, as on adafruitdvisd.

// pico_shared BoardConfigs.cmake identity of this board. Consumed by the
// vendored nespad.cpp to pick its PIO program variant.
#define HW_CONFIG 20
// No NES/SNES controller ports. -1 disables the nespad code paths.
#define NES_PIN_CLK -1
#define NES_PIN_DATA -1
#define NES_PIN_LAT -1
#define NES_PIO pio1
#define NES_PIN_CLK_1 -1
#define NES_PIN_DATA_1 -1
#define NES_PIN_LAT_1 -1
#define NES_PIO_1 pio1

// --- Status LEDs (src/pico/doom_leds.c) -------------------------------------
// The handheld's LED (GPIO 22, active low) is kept off; no blinking LED and no
// NeoPixels.
#define DOOM_LED_PIN -1
#define DOOM_LED_OFF_PIN 22
#define DOOM_VU_WS2812_PIN -1

// The WHX in flash, as on the other Pico 2 board (adafruitdvisd_cflags.h):
// standalone at 0x10080000, right after the 512 KB program; for pico-bootLoader
// at 0x10200000, behind the 1.5 MB app slot, ending at 0x103B7898, below the
// 4 MB mark. The build scripts pass the matching -DDOOM_APP_SIZE,
// -DDOOM_FLASH_TOTAL and picotool -o; keep them in sync.
#undef TINY_WAD_ADDR
#if BUILD_FOR_BOOTLOADER
#define TINY_WAD_ADDR 0x10200000
#else
#define TINY_WAD_ADDR 0x10080000
#endif

// --- SD card ----------------------------------------------------------------
// SD SPI instance for the vendored pico_fatfs driver, for save games and
// settings (src/pico/doom_sdcard.c). No PSRAM on the Pico 2.
#define SDCARD_SPI spi1
#define SDCARD_PIO pio1
#define PSRAM_CS_PIN 0

#endif
