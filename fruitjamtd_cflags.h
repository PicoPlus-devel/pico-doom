#ifndef FRUITJAMTD_CFLAGS_H
#define FRUITJAMTD_CFLAGS_H 1
// HW_CONFIG 19: Adafruit Fruit Jam with the Fruit Jam Touch Deck 2.8" (Rev B).
// The Fruit Jam (fruitjam_cflags.h) with the picture on the Deck's ILI9341
// 320x240 SPI LCD instead of HDMI (src/pico/doom_lcd_glue.c), the sound on the
// Fruit Jam's own audio output, and the console over USB CDC on the USB-C port:
// the Deck wires a button to GPIO 44, the Fruit Jam's UART TX. The two USB-A
// ports stay USB hosts on PIO USB. Touch and the Deck buttons are not used.
#define PICO_SCANVIDEO_COLOR_PIN_BASE 8
#define PICO_SCANVIDEO_PIXEL_RCOUNT 5
#define PICO_SCANVIDEO_PIXEL_GCOUNT 5
#define PICO_SCANVIDEO_PIXEL_BCOUNT 5
// also affects palette conversion for hstx! pico_hdmi expects RGB555.
#define PICO_SCANVIDEO_PIXEL_RSHIFT 10
#define PICO_SCANVIDEO_PIXEL_GSHIFT 5
#define PICO_SCANVIDEO_PIXEL_BSHIFT 0
#define PICO_SCANVIDEO_SYNC_PIN_BASE 6
// SD pins (SPI0-capable; used by the doom_tiny_full WHD_LOAD_FROM_SD variant,
// wiring documentation otherwise). SD_TX = MOSI, SD_RX = MISO.
#define SD_TX 35
#define SD_RX 36
#define SD_SCK 34
#define SD_CS 39
#define USE_SD 1
#define USE_HSTX 1
// The LCD in place of HDMI (also set by the build scripts' -DUSE_LCD=1, which
// selects doom_lcd_glue.c). Defined here as well so that every source file
// sees it.
#define DOOM_LCD 1
// No UART: GPIO 44 is a Deck button. stdio runs over USB CDC on the native USB
// port (-DDOOM_USB_CDC_STDIO=1 in the build scripts); NO_USE_UART disables the
// UART keyboard input in i_input.c.
#define DOOM_USB_CDC_STDIO 1
#define NO_USE_UART 1

// --- LCD (3rdparty/pico_shared_drivers/drivers/ili9341) ----------------------
// Values as pico_shared BoardConfigs.cmake HW_CONFIG 19.
#define LCD_SPI spi1
#define LCD_PIN_SCK 30
#define LCD_PIN_MOSI 31
#define LCD_PIN_MISO 28          // scan line read-back
#define LCD_PIN_CS 6
#define LCD_PIN_DC 7
#define LCD_PIN_RST 41
#define LCD_PIN_BL 10
#define LCD_PIN_HOLD_HIGH 46     // the ESP32-C6's chip select on the same bus
// clk_peri is 384 MHz (i_main.c), so 64 MHz is the divisor 6.
#define LCD_SPI_MAX_HZ 64000000
// core1's 4 KB stack (src/pico/doom_lcd_glue.c). 0x20076000 is SHORTPTR_BASE +
// 0x40000, the top of Doom's zone heap (i_system.c's I_ZoneBase()); the SRAM up
// to the SCRATCH banks at 0x20080000 is not used by the zone or the pico-sdk's
// stacks. The HDMI boards keep the HDMI audio ring there (HSTX_DI_RING_ADDRESS
// in fruitjam_cflags.h), which this board does not have.
#define DOOM_LCD_CORE1_STACK_ADDRESS 0x20076000u
#define PICO_AUDIO_I2S_DATA_PIN 24
#define PICO_AUDIO_I2S_CLOCK_PIN_BASE 26
#define PICO_AUDIO_I2S_CLOCK_PINS_SWAPPED 0
#define PICO_AUDIO_I2S_PIO 1
#define PICO_AUDIO_I2S_RESET_PIN 22
#define PICO_AUDIO_I2S_INTERRUPT_PIN 23
#define PICO_AUDIO_I2S_INTERRUPT_IS_BUTTON 0
// Which audio_i2s driver this board carries, as a numeric literal (values
// from audio_i2s.h: 1 = TLV320, 2 = PCM5000A). Consumed by i_picosound.c.
#define DOOM_AUDIO_I2S_DRIVER 1
// I2C bus for the TLV320DAC3100 codec (macros consumed by tlv320dac3100.c).
// The very same bus and pins are the Wii extension port on the STEMMA QT
// connector, read by src/pico/doom_wiipad.cpp — which is why the pad has to be
// brought up before the codec, see doom_wiipad_init(). -1 would disable it,
// as with the NES pins below.
#define WIIPAD_I2C i2c0
#define WII_PIN_SDA 20
#define WII_PIN_SCL 21
// The sound rate as on the Fruit Jam (no HDMI here, but the same I2S set-up).
// Override the emu8950 OPL native rate (49716 Hz) with a standard HDMI-audio
// rate. pico_hdmi's ACR N/CTS table only covers 32k/44.1k/48k/88.2k/96k/etc.,
// and 49716 falls through to the 48 kHz default — sink plays at 48000 while
// we push at 49716, causing constant FIFO overruns that sound like static.
//
// 48000 Hz is the exact-lock rate for a 25.2 MHz pixel clock (N=6144,
// CTS=25200) AND matches the sample-frequency code baked into
// hstx_packet.c's channel_status_bit[] table. Strict HDMI monitors require
// the IEC 60958 channel status sample-rate field to agree with the actual
// stream rate, so both must be 48 kHz.
#undef PICO_SOUND_SAMPLE_FREQ
#define PICO_SOUND_SAMPLE_FREQ 48000

#define HAS_USBPIO
#define PIN_USB_HOST_DP (1u)
#define PIN_USB_HOST_DM (2u)
#define PIN_USB_HOST_VBUS (11u)

// pico_shared BoardConfigs.cmake identity of this board (Fruit Jam with the
// Touch Deck = HW_CONFIG 19). Consumed by the vendored nespad.cpp to pick its
// PIO program variant.
#define HW_CONFIG 19
// No NES/SNES controller ports: GPIO 6/7 are the LCD's CS and DC. -1 disables
// the nespad code paths in i_usbhid.cpp.
#define NES_PIN_CLK -1
#define NES_PIN_DATA -1
#define NES_PIN_LAT -1
#define NES_PIO pio1
#define NES_PIN_CLK_1 -1
#define NES_PIN_DATA_1 -1
#define NES_PIN_LAT_1 -1
#define NES_PIO_1 pio1

// --- Status LEDs (src/pico/doom_leds.c) -------------------------------------
// -1 means the board does not have it, as with the NES pins above.
// Plain onboard LED, blinked every 60 frames. = PICO_DEFAULT_LED_PIN.
#define DOOM_LED_PIN 29
// The 5 onboard NeoPixels, driven as an audio VU meter (ported from
// pico-infonesPlus' vumeter.cpp, which this board also runs).
// = PICO_DEFAULT_WS2812_PIN. Being above GPIO 31 this needs a PIO whose GPIO
// base can be moved to 16, which only the otherwise-unused pio2 can offer.
#define DOOM_VU_WS2812_PIN 32

// Move the WAD base address way up since we have plenty of flash.
// Standalone build: 0x10080000 (as documented in README.md, "fruit jam
// ALWAYS uses the offset of 0x10080000").
// pico-bootLoader build (BUILD_FOR_BOOTLOADER=1): 0x10200000, behind the
// 1.5 MB app slot -- the same address on every board, so one
// doom1-whx-bootloader.uf2 serves them all.
// See cmake/BootPartition.cmake for the full flash-map rationale.
#undef TINY_WAD_ADDR
#if BUILD_FOR_BOOTLOADER
#define TINY_WAD_ADDR 0x10200000
#else
#define TINY_WAD_ADDR 0x10080000
#endif

// --- SD card and PSRAM ------------------------------------------------------
// SD SPI instance for the vendored pico_fatfs driver (the SD_* pins above are
// valid hardware-SPI0 pins on the RP2350B) and the PSRAM chip select: the
// Fruit Jam has 8 MB APS6404 PSRAM on QMI CS1 = GPIO 47. Values mirror
// pico-infonesPlus/pico_shared/BoardConfigs.cmake HW_CONFIG 8.
// The card is used by every build, for save games and settings
// (src/pico/doom_sdcard.c); doom_tiny_full additionally streams the WHD off
// it at boot.
#define SDCARD_SPI spi0
#define SDCARD_PIO pio1
#define PSRAM_CS_PIN 47
#if WHD_LOAD_FROM_SD
// The full WHD is copied from /roms/doom/doom.whd into PSRAM at boot
// (src/pico/whd_sdload.c) and read zero-copy through the cached XIP CS1
// window — same address for standalone and bootloader builds.
#undef TINY_WAD_ADDR
#define TINY_WAD_ADDR 0x11000000
#endif

#endif
