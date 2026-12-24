/*
 *  doom_gpiopad.c — buttons wired straight to GPIO pins, see doom_gpiopad.h.
 *
 *  The same buttons and pins as pico_shared's gpio_gamepad (FRENS_GPIO_GAMEPAD,
 *  BoardConfigs.cmake HW_CONFIG 20), returned in nespad's NES order so that
 *  i_usbhid.cpp treats them as one more NES pad.
 */
#include "doom_gpiopad.h"

#if DOOM_GPIO_PAD

#include "hardware/gpio.h"

#include <stdbool.h>

static const struct {
    uint8_t pin;
    uint16_t bit;
} pad_pins[] = {
    {DOOM_PAD_A, 1u << 0},
    {DOOM_PAD_B, 1u << 1},
    {DOOM_PAD_SELECT, 1u << 2},
    {DOOM_PAD_START, 1u << 3},
    {DOOM_PAD_UP, 1u << 4},
    {DOOM_PAD_DOWN, 1u << 5},
    {DOOM_PAD_LEFT, 1u << 6},
    {DOOM_PAD_RIGHT, 1u << 7},
};

uint16_t doom_gpiopad_read(void)
{
    static bool ready;
    if (!ready) {
        for (unsigned i = 0; i < sizeof(pad_pins) / sizeof(pad_pins[0]); i++) {
            gpio_init(pad_pins[i].pin);
            gpio_set_dir(pad_pins[i].pin, GPIO_IN);
            gpio_pull_up(pad_pins[i].pin);
        }
        ready = true;
        // The pull-ups need a moment before a released button reads high:
        // report nothing on the first poll rather than a burst of presses.
        return 0;
    }
    const uint32_t levels = gpio_get_all();
    uint16_t buttons = 0;
    for (unsigned i = 0; i < sizeof(pad_pins) / sizeof(pad_pins[0]); i++) {
        if (!(levels & (1u << pad_pins[i].pin))) {
            buttons |= pad_pins[i].bit;
        }
    }
    return buttons;
}

#endif
