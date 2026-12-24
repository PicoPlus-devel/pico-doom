# Changelog

Add a section per release, headed with the tag. `release-notes.sh` extracts the
section matching the tag being released and puts it in the GitHub release body,
so keep the heading text exactly the tag name.

## v0.9

**v0.9** adds support for the PicoPocket and PicoPocket Royale handhelds, and fixes a
white display on the Fruit Jam Touch Deck.

### Added

- **The [PicoPocket](https://github.com/Megazoids-Hut/PicoPocket) and
  [PicoPocket Royale](https://github.com/Megazoids-Hut/PicoPocket-Royale) handhelds with
  a Raspberry Pi Pico 2** are now supported (`doom_tiny_picopocket.uf2`). The shareware
  episode plays on the handheld's display, with sound on its speaker (on the Royale also
  the headphone jack), and with its own buttons in the four-button NES pad layout. The
  colors follow the *Invert Colors* setting of pico-bootLoader and the emulators. There
  is no full version for these handhelds, as they have no PSRAM. See
  [PicoPocket and PicoPocket Royale](https://github.com/PicoPlus-devel/pico-doom#picopocket-and-picopocket-royale).

### Fixed

- **Fruit Jam Touch Deck:** the display could turn white and stay white, for example when
  a controller was plugged in. The game now notices this and sets the display up again.

## v0.8

### Added

- **Adafruit Fruit Jam with the [Fruit Jam Touch Deck 2.8"](https://www.adafruit.com/product/6562)**
  is now supported (`doom_tiny_fruitjamtd.uf2`, and `doom_tiny_fruitjamtd_full.uf2` for
  the full game from the SD card). The game is shown on the display of the Touch Deck
  instead of over HDMI, and sound plays on the Fruit Jam's speaker or headphones. USB
  devices and the Wii pad work as on the Fruit Jam. See
  [Other supported boards](https://github.com/PicoPlus-devel/pico-doom#other-supported-boards).

## previous changes

See [HISTORY.md](https://github.com/PicoPlus-devel/pico-doom/blob/main/HISTORY.md)
