/*
 *  doom_gpiopad.h — buttons wired straight to GPIO pins (the PicoPocket
 *  handhelds, HW_CONFIG 20), read as one NES pad.
 *
 *  A board turns it on with DOOM_GPIO_PAD 1 and the DOOM_PAD_* pins in its
 *  cflags header. The buttons connect the pin to ground; the pins get their
 *  internal pull-ups. Without DOOM_GPIO_PAD, doom_gpiopad_read() is an inline 0.
 */
#ifndef DOOM_GPIOPAD_H
#define DOOM_GPIOPAD_H

#include <stdint.h>

#ifndef DOOM_GPIO_PAD
#define DOOM_GPIO_PAD 0
#endif

#ifdef __cplusplus
extern "C" {
#endif

#if DOOM_GPIO_PAD
// The buttons held, in the bit order of a NES pad on nespad (i_usbhid.cpp):
// bit 0 A, 1 B, 2 Select, 3 Start, 4 Up, 5 Down, 6 Left, 7 Right. Sets the pins
// up on the first call.
uint16_t doom_gpiopad_read(void);
#else
static inline uint16_t doom_gpiopad_read(void) { return 0; }
#endif

#ifdef __cplusplus
}
#endif

#endif
