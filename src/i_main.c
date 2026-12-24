//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
// Copyright(C) 2021-2022 Graham Sanderson
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// DESCRIPTION:
//	Main program, simply calls D_DoomMain high level loop.
//

#include "config.h"

#include <stdlib.h>
#include <stdio.h>

#if !LIB_PICO_STDLIB
#include "SDL.h"
#else
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "pico/sem.h"
#include "pico/multicore.h"
#if PICO_ON_DEVICE
#include "hardware/clocks.h"
#include "hardware/vreg.h"
#include "hardware/pll.h"
#endif
#endif
#if USE_PICO_NET
#include "piconet.h"
#endif
#include "doomtype.h"
#include "i_system.h"
#include "m_argv.h"
#if PICO_RP2350
#include "hardware/structs/qmi.h"
#if DOOM_USB_CDC_STDIO
#include "tusb.h"
#endif
#endif
#if PICO_ON_DEVICE
#include "pico/doom_sdcard.h"
#if WHD_LOAD_FROM_SD
#include "pico/whd_sdload.h"
#endif
#endif
//
// D_DoomMain()
// Not a globally visible function, just included for source reference,
// calls all startup code, parses command line options.
//

void D_DoomMain (void);

#if defined(ADAFRUIT_FRUIT_JAM)
#include "hardware/i2c.h"
#define DAC_I2C_ADDR 0x18
#define DEBUG_I2C (0)

static void writeRegister(uint8_t reg, uint8_t value) {
  uint8_t buf[2];
  buf[0] = reg;
  buf[1] = value;
  int res = i2c_write_timeout_us(i2c0, DAC_I2C_ADDR, buf, sizeof(buf), /* nostop */ false, 1000);
  if (res != 2) {
    panic("i2c_write_timeout failed: res=%d\n", res);
  }
if(DEBUG_I2C)
  printf("Write Reg: %d = 0x%x\n", reg, value);
}

static uint8_t readRegister(uint8_t reg) {
  uint8_t buf[1];
  buf[0] = reg;
  int res = i2c_write_timeout_us(i2c0, DAC_I2C_ADDR, buf, sizeof(buf), /* nostop */ true, 1000);
  if (res != 1) {
if(DEBUG_I2C)
printf("res=%d\n", res);
    panic("i2c_write_timeout failed: res=%d\n", res);
  }
  res = i2c_read_timeout_us(i2c0, DAC_I2C_ADDR, buf, sizeof(buf), /* nostop */ false, 1000);
  if (res != 1) {
      if(DEBUG_I2C)
        printf("res=%d\n", res);
      panic("i2c_read_timeout failed: res=%d\n", res);
  }
  uint8_t value = buf[0];
  if(DEBUG_I2C)
    printf("Read Reg: %d = 0x%x\n", reg, value);
  return value;
}

static void modifyRegister(uint8_t reg, uint8_t mask, uint8_t value) {
  uint8_t current = readRegister(reg);
  if(DEBUG_I2C)
    printf("Modify Reg: %d = [Before: 0x%x] with mask 0x%x and value 0x%x\n", reg, current, mask, value);
  uint8_t new_value = (current & ~mask) | (value & mask);
  writeRegister(reg, new_value);
}

static void setPage(uint8_t page) {
  printf("Set page %d\n", page);
  writeRegister(0x00, page);
}


static void Wire_begin() {
    i2c_init(i2c0, 100000);
    gpio_set_function(20, GPIO_FUNC_I2C);
    gpio_set_function(21, GPIO_FUNC_I2C);
}

static void fruitjam_init_i2s(void) {
  gpio_init(22);
  gpio_set_dir(22, true);
  gpio_put(22, true); // allow i2s to come out of reset

  Wire_begin();
  sleep_ms(1000);
  
  if(DEBUG_I2C)
    printf("initialize codec\n");

  // Reset codec
  writeRegister(0x01, 0x01);
  sleep_ms(10);

  // Interface Control
  modifyRegister(0x1B, 0xC0, 0x00);
  modifyRegister(0x1B, 0x30, 0x00);

  // Clock MUX and PLL settings
  modifyRegister(0x04, 0x03, 0x03);
  modifyRegister(0x04, 0x0C, 0x04);
  
  writeRegister(0x06, 0x20); // PLL J
  writeRegister(0x08, 0x00); // PLL D LSB
  writeRegister(0x07, 0x00); // PLL D MSB
  
  modifyRegister(0x05, 0x0F, 0x02); // PLL P/R
  modifyRegister(0x05, 0x70, 0x10);

  // DAC/ADC Config
  modifyRegister(0x0B, 0x7F, 0x08); // NDAC
  modifyRegister(0x0B, 0x80, 0x80);
  
  modifyRegister(0x0C, 0x7F, 0x02); // MDAC
  modifyRegister(0x0C, 0x80, 0x80);
  
  modifyRegister(0x12, 0x7F, 0x08); // NADC
  modifyRegister(0x12, 0x80, 0x80);
  
  modifyRegister(0x13, 0x7F, 0x02); // MADC
  modifyRegister(0x13, 0x80, 0x80);

  // PLL Power Up
  modifyRegister(0x05, 0x80, 0x80);

  // Headset and GPIO Config
setPage(1);
modifyRegister(0x2e, 0xFF, 0x0b); 
setPage(0);
  modifyRegister(0x43, 0x80, 0x80); // Headset Detect
  modifyRegister(0x30, 0x80, 0x80); // INT1 Control
  modifyRegister(0x33, 0x3C, 0x14); // GPIO1


  // DAC Setup
  modifyRegister(0x3F, 0xC0, 0xC0);

  // DAC Routing
  setPage(1);
  modifyRegister(0x23, 0xC0, 0x40);
  modifyRegister(0x23, 0x0C, 0x04);

  // DAC Volume Control
  setPage(0);
  modifyRegister(0x40, 0x0C, 0x00);
  writeRegister(0x41, 0x28); // Left DAC Vol
  writeRegister(0x42, 0x28); // Right DAC Vol

  // ADC Setup
  modifyRegister(0x51, 0x80, 0x80);
  modifyRegister(0x52, 0x80, 0x00);
  writeRegister(0x53, 0x68); // ADC Volume

  // Headphone and Speaker Setup
  setPage(1);
  modifyRegister(0x1F, 0xC0, 0xC0); // HP Driver
  modifyRegister(0x28, 0x04, 0x04); // HP Left Gain
  modifyRegister(0x29, 0x04, 0x04); // HP Right Gain
  writeRegister(0x24, 0x0A);  // Left Analog HP
  writeRegister(0x25, 0x0A);  // Right Analog HP
  
  modifyRegister(0x28, 0x78, 0x40); // HP Left Gain
  modifyRegister(0x29, 0x78, 0x40); // HP Right Gain

  // Speaker Amp
  modifyRegister(0x20, 0x80, 0x80);
  modifyRegister(0x2A, 0x04, 0x04);
  modifyRegister(0x2A, 0x18, 0x08);
  writeRegister(0x26, 0x0A);

  // Return to page 0
  setPage(0);

  if(DEBUG_I2C)
    printf("Initialization complete!\n");


  // Read all registers for verification
  if(DEBUG_I2C) {
    printf("Reading all registers for verification:\n");
    
    setPage(0);
    readRegister(0x00);  // AIC31XX_PAGECTL
    readRegister(0x01);  // AIC31XX_RESET
    readRegister(0x03);  // AIC31XX_OT_FLAG
    readRegister(0x04);  // AIC31XX_CLKMUX
    readRegister(0x05);  // AIC31XX_PLLPR
    readRegister(0x06);  // AIC31XX_PLLJ
    readRegister(0x07);  // AIC31XX_PLLDMSB
    readRegister(0x08);  // AIC31XX_PLLDLSB
    readRegister(0x0B);  // AIC31XX_NDAC
    readRegister(0x0C);  // AIC31XX_MDAC
    readRegister(0x0D);  // AIC31XX_DOSRMSB
    readRegister(0x0E);  // AIC31XX_DOSRLSB
    readRegister(0x10);  // AIC31XX_MINI_DSP_INPOL
    readRegister(0x12);  // AIC31XX_NADC
    readRegister(0x13);  // AIC31XX_MADC
    readRegister(0x14);  // AIC31XX_AOSR
    readRegister(0x19);  // AIC31XX_CLKOUTMUX
    readRegister(0x1A);  // AIC31XX_CLKOUTMVAL
    readRegister(0x1B);  // AIC31XX_IFACE1
    readRegister(0x1C);  // AIC31XX_DATA_OFFSET
    readRegister(0x1D);  // AIC31XX_IFACE2
    readRegister(0x1E);  // AIC31XX_BCLKN
    readRegister(0x1F);  // AIC31XX_IFACESEC1
    readRegister(0x20);  // AIC31XX_IFACESEC2
    readRegister(0x21);  // AIC31XX_IFACESEC3
    readRegister(0x22);  // AIC31XX_I2C
    readRegister(0x24);  // AIC31XX_ADCFLAG
    readRegister(0x25);  // AIC31XX_DACFLAG1
    readRegister(0x26);  // AIC31XX_DACFLAG2
    readRegister(0x27);  // AIC31XX_OFFLAG
    readRegister(0x2C);  // AIC31XX_INTRDACFLAG
    readRegister(0x2D);  // AIC31XX_INTRADCFLAG
    readRegister(0x2E);  // AIC31XX_INTRDACFLAG2
    readRegister(0x2F);  // AIC31XX_INTRADCFLAG2
    readRegister(0x30);  // AIC31XX_INT1CTRL
    readRegister(0x31);  // AIC31XX_INT2CTRL
    readRegister(0x33);  // AIC31XX_GPIO1
    readRegister(0x3C);  // AIC31XX_DACPRB
    readRegister(0x3D);  // AIC31XX_ADCPRB
    readRegister(0x3F);  // AIC31XX_DACSETUP
    readRegister(0x40);  // AIC31XX_DACMUTE
    readRegister(0x41);  // AIC31XX_LDACVOL
    readRegister(0x42);  // AIC31XX_RDACVOL
    readRegister(0x43);  // AIC31XX_HSDETECT
    readRegister(0x51);  // AIC31XX_ADCSETUP
    readRegister(0x52);  // AIC31XX_ADCFGA
    readRegister(0x53);  // AIC31XX_ADCVOL

    setPage(1);
    readRegister(0x1F);  // AIC31XX_HPDRIVER
    readRegister(0x20);  // AIC31XX_SPKAMP
    readRegister(0x21);  // AIC31XX_HPPOP
    readRegister(0x22);  // AIC31XX_SPPGARAMP
    readRegister(0x23);  // AIC31XX_DACMIXERROUTE
    readRegister(0x24);  // AIC31XX_LANALOGHPL
    readRegister(0x25);  // AIC31XX_RANALOGHPR
    readRegister(0x26);  // AIC31XX_LANALOGSPL
    readRegister(0x27);  // AIC31XX_RANALOGSPR
    readRegister(0x28);  // AIC31XX_HPLGAIN
    readRegister(0x29);  // AIC31XX_HPRGAIN
    readRegister(0x2A);  // AIC31XX_SPLGAIN
    readRegister(0x2B);  // AIC31XX_SPRGAIN
    readRegister(0x2C);  // AIC31XX_HPCONTROL
    readRegister(0x2E);  // AIC31XX_MICBIAS
    readRegister(0x2F);  // AIC31XX_MICPGA
    readRegister(0x30);  // AIC31XX_MICPGAPI
    readRegister(0x31);  // AIC31XX_MICPGAMI
    readRegister(0x32);  // AIC31XX_MICPGACM

    setPage(3);
    readRegister(0x10);  // AIC31XX_TIMERDIVIDER
   }
}
#endif
#if PICO_ON_DEVICE
#include "pico/binary_info.h"
// Boards without an I2S DAC set the I2S pins to -1, which a pin mask cannot
// hold; the Olimex RP2040-PICO-PC lists its PWM audio jack instead, and the
// PicoPocket its one PWM speaker (PWM_AUDIO_PIN_R -1).
#if PICO_AUDIO_I2S_DATA_PIN >= 0
bi_decl(bi_3pins_with_names(PICO_AUDIO_I2S_DATA_PIN, "I2S DIN", PICO_AUDIO_I2S_CLOCK_PIN_BASE, "I2S BCK", PICO_AUDIO_I2S_CLOCK_PIN_BASE+1, "I2S LRCK"));
#elif defined(PWM_AUDIO_PIN_L) && PWM_AUDIO_PIN_L >= 0 && PWM_AUDIO_PIN_R >= 0
bi_decl(bi_2pins_with_names(PWM_AUDIO_PIN_L, "PWM audio L", PWM_AUDIO_PIN_R, "PWM audio R"));
#elif defined(PWM_AUDIO_PIN_L) && PWM_AUDIO_PIN_L >= 0
bi_decl(bi_1pin_with_name(PWM_AUDIO_PIN_L, "PWM speaker"));
#endif
#endif


int NO_MUSIC, NO_SFX;
#if PICO_ON_DEVICE
// DOOM_CPU_KHZ picks the source of clk_hstx (126 MHz: the 25.2 MHz pixel
// clock), by the same rule as pico_shared's setClocksAndStartStdio():
// - a multiple of 48 MHz, such as 384000 (the default): USB and ADC are
//   divided from PLL_SYS, which leaves PLL_USB free to be a dedicated
//   126 MHz clk_hstx source;
// - 126000, 252000 or 504000: clk_hstx is clk_sys / 1, 2 or 4, and PLL_USB
//   keeps its 48 MHz for USB.
// Any other clock is refused. 378 MHz (clk_sys / 3) gives the TMDS bits an
// uneven duty cycle, because clk_hstx has no duty-cycle correction for odd
// divisors: some displays show that as dots.
#ifndef DOOM_CPU_KHZ
#define DOOM_CPU_KHZ 384000
#endif
#define DOOM_USB_ON_PLL_SYS (DOOM_CPU_KHZ % 48000 == 0 && DOOM_CPU_KHZ / 48000 <= 16)
#if !DOOM_USB_ON_PLL_SYS && DOOM_CPU_KHZ != 126000 && DOOM_CPU_KHZ != 252000 && DOOM_CPU_KHZ != 504000
#error DOOM_CPU_KHZ must be a multiple of 48000 (at most 768000), or 126000, 252000 or 504000
#endif
#endif

int main(int argc, char **argv)
{
#if defined(ADAFRUIT_FRUIT_JAM)
  // let's poll the hard buttons... (Fruit Jam buttons 2/3 on GPIO 4/5 —
  // other boards use those GPIOs for SD/controller wiring, so keep this
  // strictly Fruit Jam: a low-driven pin would silently disable sound.)
  gpio_init_mask((1<<4) | (1<<5));
  gpio_pull_up(4);
  gpio_pull_up(5);
#endif
    // save arguments
#if !NO_USE_ARGS
    myargc = argc;
    myargv = argv;
#endif
#if PICO_ON_DEVICE
#if PICO_RP2350
#if defined(ADAFRUIT_FRUIT_JAM)
    fruitjam_init_i2s();
#endif
#endif
#if 1
    // 384 MHz @ 1.50 V. Sequence ported from pico_shared's FrensHelpers.cpp
    // setClocksAndStartStdio(); keep it in step with that helper.
    vreg_disable_voltage_limit();
    vreg_set_voltage(VREG_VOLTAGE_1_50);
    // Relax XIP timing BEFORE raising clk_sys: flash at most 96 MHz
    // (384 / 4), with the read sample delay scaled to stay at about the same
    // time in ns. Same formula as FrensHelpers.cpp: 0x60007304 at 384 MHz.
    // Without it, XIP fetches fault at this frequency.
    {
        const uint32_t flash_div = (DOOM_CPU_KHZ + 95999) / 96000 < 4 ? 4 : (DOOM_CPU_KHZ + 95999) / 96000;
        const uint32_t rxdelay = (3 * DOOM_CPU_KHZ + 189000) / 378000;
        qmi_hw->m[0].timing = 0x60000000u | (14u << 11) | ((rxdelay > 7 ? 7 : rxdelay) << 8) | flash_div;
    }
    sleep_ms(100);
    // (384 is a multiple of 12 MHz, so Pico-PIO-USB runs on integer dividers.)
    set_sys_clock_khz(DOOM_CPU_KHZ, true);
    sleep_ms(100);
#if DOOM_USB_ON_PLL_SYS
    // Move USB and ADC to PLL_SYS (an exact integer divider) before PLL_USB
    // is retuned, so neither ever sees it change: the native USB host
    // (adafruitdvisd, murmulatorm2, olimexpicopc) keeps its 48 MHz. PLL_USB
    // then becomes a dedicated 126 MHz HSTX source with no divider at all,
    // which keeps the TMDS bits clean on strict HDMI sinks.
    clock_configure(clk_usb,
                    0,
                    CLOCKS_CLK_USB_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,
                    DOOM_CPU_KHZ * 1000u,
                    USB_CLK_HZ);
    clock_configure(clk_adc,
                    0,
                    CLOCKS_CLK_ADC_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,
                    DOOM_CPU_KHZ * 1000u,
                    USB_CLK_HZ);
    pll_deinit(pll_usb);
    pll_init(pll_usb, 1, 756000000, 6, 1); // 756 / (6*1) = 126 MHz
    clock_configure(clk_hstx,
                    0,
                    CLOCKS_CLK_HSTX_CTRL_AUXSRC_VALUE_CLKSRC_PLL_USB,
                    126000000u,
                    126000000u);
#else
    // clk_sys / 1, 2 or 4 (126, 252 or 504 MHz): no divider or an even one,
    // so the TMDS bits keep an even duty cycle. PLL_USB keeps its 48 MHz.
    clock_configure(clk_hstx,
                    0,
                    CLOCKS_CLK_HSTX_CTRL_AUXSRC_VALUE_CLK_SYS,
                    DOOM_CPU_KHZ * 1000u,
                    126000000u);
#endif
    // set_sys_clock_khz parked clk_peri on PLL_USB@48 MHz (which the path
    // above may just have retuned to 126) — put clk_peri on PLL_SYS at full
    // speed (helper-proven order; stdio_init_all below derives UART
    // dividers from whatever clk_peri reads then).
    clock_configure(clk_peri,
                    0,
                    CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLKSRC_PLL_SYS,
                    DOOM_CPU_KHZ * 1000u,
                    DOOM_CPU_KHZ * 1000u);
#endif
#if !USE_PICO_NET
    // debug ?
//    gpio_debug_pins_init();
#endif
#ifdef PICO_SMPS_MODE_PIN
    gpio_init(PICO_SMPS_MODE_PIN);
    gpio_set_dir(PICO_SMPS_MODE_PIN, GPIO_OUT);
    gpio_put(PICO_SMPS_MODE_PIN, 1);
#endif
#endif
#if DOOM_USB_CDC_STDIO
    // The console is USB CDC on the RP2350's own USB port (tusb_config.h). The
    // device must be up before stdio_init_all(): stdio_usb then pumps it from a
    // low-priority interrupt for the rest of the run. clk_usb is 48 MHz from
    // PLL_SYS here (DOOM_USB_ON_PLL_SYS).
    {
        tusb_rhport_init_t dev_init = {
            .role = TUSB_ROLE_DEVICE,
            .speed = TUSB_SPEED_AUTO,
        };
        tusb_init(0, &dev_init);
    }
#endif
#if LIB_PICO_STDIO
    stdio_init_all();
#endif
#if PICO_ON_DEVICE
    // Both of these need the final clk_sys/clk_peri from above: PSRAM timing
    // and the SD SPI baudrate derive from them.
#if WHD_LOAD_FROM_SD
    // Mounts the card itself, and must precede D_DoomMain's W_AddFile, which
    // reads the WHD directly from the PSRAM window.
    whd_sdload();
#else
    // Save games and settings live on the card here too, but nothing about
    // booting depends on it: if there is no card, the game runs and only
    // persistence is lost. doom_sd_ready() retries later, so a card inserted
    // after power-on still works.
    doom_sd_mount();
#endif
#endif
#if PICO_BUILD
    I_Init();
#endif
#if USE_PICO_NET
    // do init early to set pulls
    piconet_init();
#endif
//!
    // Print the program version and exit.
    //
    if (M_ParmExists("-version") || M_ParmExists("--version")) {
        puts(PACKAGE_STRING);
        exit(0);
    }
#if defined(ADAFRUIT_FRUIT_JAM)
        printf("About to poll buttons %d %d\n", gpio_get(4), gpio_get(5));

  if (!gpio_get(4)) {
        NO_MUSIC = 1;
        NO_SFX = 1;
  } else if (!gpio_get(5)) {
        NO_MUSIC = 1;
    }
#endif

#if !NO_USE_ARGS
    M_FindResponseFile();
#endif

    #ifdef SDL_HINT_NO_SIGNAL_HANDLERS
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    #endif

    // start doom

    D_DoomMain ();

    return 0;
}

