# 24 Hour Hand

A customizable 24-hour analog Pebble watchface targeting **gabbro** (Pebble Round 2, 260×260 color).

**RePebble App Store:** https://apps.rePebble.com/a0d6d98271324bd9a8d506cc

## Showcase

| Classic Ticks | Serif Roman (Ivory) | Radial Roman (Dark) | Ora Italica (Arabic) | Cardinal Roman |
| :---: | :---: | :---: | :---: | :---: |
| ![Classic Ticks](screenshots/gabbro_01_classic_ticks.gif) | ![Serif Roman](screenshots/gabbro_02_roman_serif_ivory.gif) | ![Radial Roman](screenshots/gabbro_03_roman_spoke_dark.gif) | ![Ora Italica](screenshots/gabbro_04_ora_italica_arabic.gif) | ![Cardinal Roman](screenshots/gabbro_05_cardinal_roman_green.gif) |

| Cardinal Arabic + Date | Boxed Date (Auto-Flip) | Inverted Roman Date | Calendar Ring | Ring + Date Window |
| :---: | :---: | :---: | :---: | :---: |
| ![Cardinal Arabic](screenshots/gabbro_06_cardinal_arabic_date.gif) | ![Boxed Date](screenshots/gabbro_07_date_boxed_autoflip.gif) | ![Inverted Date](screenshots/gabbro_08_date_inverted_roman.gif) | ![Calendar Ring](screenshots/gabbro_09_calendar_ring.gif) | ![Ring and Window](screenshots/gabbro_10_ring_and_window.gif) |

## Features

- **Dial Modes:** Noon at top, Midnight at top, or **Ora Italica** (sunset-anchored using phone location and pure-integer NOAA solar math), with optional Ave Maria (+30 min) offset.
- **Dial Markers:** Ticks, full Roman numerals (radial or center-out), full Arabic numerals, or Cardinal numerals (Arabic or Roman), with configurable typeface, size, and bold weight.
- **Date & Calendar:** Optional Date Window (4 positions, Plain/Boxed/Inverted, auto-flip away from the hand, 7 formats, optional weekday) and/or Calendar Ring (month initials + 31-day progress dots), with independent font and color controls.
- **Hand:** Line, Tapered, Sword, or Arrow shapes with configurable width, length, and tail length (subpixel anti-aliased rendering for polygon shapes).
- **Colors:** Independent background, tick/numeral, hand, center ring, date, and date accent colors.
- **Updates & Battery:** Configurable 1–60 minute update interval (`MINUTE_UNIT` at 1 min, one-shot `AppTimer` at 2–59 min, `HOUR_UNIT` at 60 min), 6-hour phone location caching with drift threshold, and persisted badge/sunset caches.
- **Live Preview:** Built-in Clay config preview rendered in real time.

## Building & Running

Activate the Pebble virtualenv first:

```sh
source <path-to-pebble-venv>/bin/activate
pebble build
pebble doctor
pebble install --emulator gabbro
```

To install on a paired phone:

```sh
pebble install --phone <ip>
```

## Project Layout

```
src/c/24_hour_hand.c     Watchface implementation (integer rendering, solar math, settings)
src/pkjs/index.js        PebbleKit JS entry point, Clay integration, location throttling
src/pkjs/config.js       Clay settings schema
src/pkjs/custom-clay.js  Clay live watchface preview
resources/fonts/         Bundled Noto Sans, Noto Serif, and Liberation Mono fonts
package.json             Project metadata, UUID, messageKeys, font resources
```
