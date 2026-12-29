# 24 Hour Hand

A customizable single-hand 24-hour Pebble watchface targeting **gabbro** (Pebble Round 2, 260×260 64-color circular display).

**RePebble App Store:** https://apps.rePebble.com/a0d6d98271324bd9a8d506cc

## Showcase

| Default (Roman + Ring) | Serif Roman (Ivory) | Radial Roman (Dark) | Ora Italica (Arabic) | Cardinal Roman |
| :---: | :---: | :---: | :---: | :---: |
| ![Default](screenshots/gabbro_01_default.gif) | ![Serif Roman](screenshots/gabbro_02_roman_serif_ivory.gif) | ![Radial Roman](screenshots/gabbro_03_roman_spoke_dark.gif) | ![Ora Italica](screenshots/gabbro_04_ora_italica_arabic.gif) | ![Cardinal Roman](screenshots/gabbro_05_cardinal_roman_green.gif) |

| Cardinal Arabic + Date | Boxed Date (Auto-Flip) | Inverted Roman Date | Calendar Ring | Ring + Date Window |
| :---: | :---: | :---: | :---: | :---: |
| ![Cardinal Arabic](screenshots/gabbro_06_cardinal_arabic_date.gif) | ![Boxed Date](screenshots/gabbro_07_date_boxed_autoflip.gif) | ![Inverted Date](screenshots/gabbro_08_date_inverted_roman.gif) | ![Calendar Ring](screenshots/gabbro_09_calendar_ring.gif) | ![Ring and Window](screenshots/gabbro_10_ring_and_window.gif) |

## Features

- **Dial Modes:** Noon at Top, Midnight at Top, or **Ora Italica** (places local sunset at 3 o'clock using phone location and offline pure-integer NOAA solar math with an 18:00 fallback), plus optional **Avemaria** (+30 min) offset.
- **Dial Markers:** Ticks (cardinal, hour, and half-hour), 24-hour **Roman Numerals (`I–XXIV`)** with curved rim or center-out orientation (default: Large Bold Serif center-out), 24-hour Arabic Numerals (`0–23`), or Cardinal Numerals (Arabic or Roman + ticks), with Sans-Serif, Serif, or Monospace typeface, Small/Medium/Large size, and Bold toggle.
- **Date & Calendar:** Off, Date Window, **Calendar Ring** (default: Small regular Serif with active month badge and elapsed/current day dots), or both together; 7 date formats (`Day Only`, `Month & Day`, `Day & Month`, `M/D`, `D/M`, `Roman Month + Day`, `All Roman`), optional 3-letter weekday, 4 window positions, `Plain`/`Boxed`/`Inverted` style, auto-flip to avoid the hand, and independent typeface, size, bold, and color controls.
- **Hand:** Straight, Tapered, Sword, or Arrow shapes with pure-integer anti-aliasing, configurable width (`1–12 px`), tip length (`40–90%`), and tail length (`0–35%`).
- **Colors:** 6 independent 64-color pickers for Background, Ticks & Numerals, Hand, Center Ring, Date Text, and Date Accent.
- **Updates & Battery:** Configurable 1–60 minute update interval (`MINUTE_UNIT` at 1 min, one-shot `AppTimer` at 2–59 min, `HOUR_UNIT` at 60 min), 6-hour phone location caching with drift threshold, and persisted badge/sunset caches.
- **Live Preview:** Built-in Clay config preview rendered in real time with time scrubber, Play/Pause sweep, update-interval readout, and dynamic visibility rules.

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
src/c/app_state.h        Shared constants, types, settings struct, and scaling/math helpers
src/c/24_hour_hand.c     Watchface rendering, font cache, and tick scheduling
src/c/roman.c/.h         Pure-integer Roman numeral vector renderer
src/c/settings.c/.h      Persistent settings, migrations, and AppMessage inbox handler
src/c/solar.c/.h         Pure-integer NOAA sunset calculation for Ora Italica
src/pkjs/index.js        PebbleKit JS entry point, Clay integration, and location throttling
src/pkjs/config.js       Clay settings schema
src/pkjs/custom-clay.js  Dynamic visibility rules and live ES5 HTML5 canvas preview
resources/fonts/         Bundled Noto Sans, Noto Serif, and Liberation Mono fonts
package.json             Project metadata, UUID, platforms, permissions, messageKeys, and font resources
wscript                  Build rules
```
