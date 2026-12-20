# Bebux design

[Leer en español](README.es.md)

This folder is Bebux's visual side: everything here can be used, edited and shared on its own, without building
the firmware. The firmware (`app/`) doesn't read anything in this folder.

| Folder | Contents |
| --- | --- |
| [`screens/es/`](screens/es/), [`screens/en/`](screens/en/) | Every screen as it is on the device today, in Spanish and English |
| [`concept/`](concept/) | The concept the firmware was built from: `v2/` (32 screens at 480×480, HTML, and the scripts that made them) and `v1/`, the first version |
| [`export.py`](export.py) | Exports `screens/` again from the firmware |

## The screens

Each screen is an SVG of **240 × 240**, the FM-1's screen size, made of the same shapes the firmware draws:
rounded rectangles, circles, lines and **editable text**. Positions and colors are the device's.

- `NN-name.svg`: one screen. Drag several into Figma at once and each becomes its own frame; Illustrator and
  Inkscape open them too.
- `all.svg`: every screen on one sheet, each in a group named after it.
- `png/`: the simulator's screenshot of each screen, to compare with.

**Type:** Barlow Semi Condensed ([Google Fonts](https://fonts.google.com/specimen/Barlow+Semi+Condensed), built
into Figma), the face the firmware's fonts are made from:

| Style | Size | Weight | Used for |
| --- | --- | --- | --- |
| T | 10 | SemiBold | knob labels, footers (capitals only) |
| XS | 12 | SemiBold | the status bar, pills, small values |
| S | 15 | Medium | card titles, list values |
| B | 15 | Bold | the selected value |
| M | 23 | SemiBold | knob values, list rows |
| L | 31 | Bold | the big readout |

Text in the SVG can come out slightly wider or narrower than on the device: the firmware rounds each letter's
width to whole pixels.

## Grid

Every screen keeps to the same grid (in pixels of the 240 × 240 screen):

| | |
| --- | --- |
| Status bar | rows 0–22 |
| Card | x 6–234, from row 24, corner radius 14 |
| Content | x 18–222 (204 wide); four knob columns of 51 |
| Rows | header 36, body 66, list 88, knobs 178, hints 224 |

## From the design to the firmware

The screens are drawn by code, in `app/app.c`; an SVG edited here doesn't change the firmware by itself. To
bring a change in, describe it (or share the edited SVG) and the drawing code is changed to match. Then export
again, so this folder always shows what the device draws:

    git clone --recursive https://github.com/4riadnabk/bebux
    cd bebux
    python3 design/export.py

It builds the simulator in both languages, walks through the screens with `app/tests/screens.txt` and rewrites
`screens/`. The simulator's `svg FILE` command is what writes each screen.

## Licence

GPL-3.0-only, like the rest of the repository (see [`LICENSE`](../LICENSE)). Barlow is under the SIL Open
Font License.
