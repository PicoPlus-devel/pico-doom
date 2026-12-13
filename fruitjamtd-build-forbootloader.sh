#!/bin/sh
# HW_CONFIG 19: the Adafruit Fruit Jam with the Fruit Jam Touch Deck 2.8" LCD
# in place of HDMI (see fruitjamtd_cflags.h).
cd "$(dirname "$0")" || exit 1
TAG=fruitjamtd
# USB host runs on PIO: PICO_PIO_USB_PATH is required (matches HAS_USBPIO).
NEED_PIO_USB=1
. ./pico-env.sh
BUILD=build_bl_${TAG}
export CFLAGS="-include $(pwd)/${TAG}_cflags.h -g3 -ggdb"
export CXXFLAGS="-include $(pwd)/${TAG}_cflags.h -g3 -ggdb"
cmake -S . -B $BUILD \
    -DCMAKE_BUILD_TYPE=MinSizeRel \
    -DPICO_SDK_PATH="$PICO_SDK_PATH" \
    -DPICO_EXTRAS_PATH="$PICO_EXTRAS_PATH" \
    -DPICOTOOL_FETCH_FROM_GIT_PATH="$(pwd)/picotool" \
    -DBOARD=adafruit_fruit_jam -DPICO_BOARD=adafruit_fruit_jam \
    -DUSE_HSTX=1 -DUSE_LCD=1 -DDOOM_USB_CDC_STDIO=1 \
    -DBUILD_FOR_BOOTLOADER=ON \
    -DDOOM_APP_SIZE=0x180000 \
    ${CMAKE_ARGS} "$@" || exit 1

make -C $BUILD -j$(nproc) || exit 1

PICOTOOL=./picotool/picotool-build/picotool
if [ ! -x "$PICOTOOL" ]; then
    PICOTOOL=$(command -v picotool)
fi
if [ -z "$PICOTOOL" ]; then
    echo "picotool not found (looked at ./picotool/picotool-build/picotool and PATH)" >&2
    exit 1
fi
# pico-bootLoader flash map: WHX lives at 0x10200000 (past the 1.5 MB slot
# reserved for the doom_tiny image at 0x10080000), as on every board. Must
# match TINY_WAD_ADDR in fruitjamtd_cflags.h (the BUILD_FOR_BOOTLOADER branch), and
# the address the pico-bootLoader's updateAll converts doom1.whx at.
"$PICOTOOL" uf2 convert doom1.whx -t bin $BUILD/src/doom1-whx-bootloader.uf2 -o 0x10200000 --family data
