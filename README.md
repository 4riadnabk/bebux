# Bebux

Custom firmware for the **M-VAVE FM-1** pocket synth, built to write whole songs on the device, without a
computer: 5 tracks, sections, an arrangement, recording, and a lightweight flat-color interface that leaves most
of the chip for sound.

[Leer en español](README.es.md)

<p align="center">
  <a href="https://4riadnabk.github.io/bebux/emu/"><img src="docs/img/fm1.png" width="392" alt="The M-VAVE FM-1: an off-white body with black knobs, a small screen, two rows of blue buttons and a blue keyboard"></a>
</p>

**[Try Bebux in your browser →](https://4riadnabk.github.io/bebux/emu/)** The emulator shows this same panel: click
the knobs, buttons and keys, or play it from your computer's keyboard or a MIDI keyboard.

**[Install it on your FM-1 →](https://4riadnabk.github.io/bebux/install/)** from Chrome or Edge, over USB. Everything else (backing up your
song, going back to M-VAVE's firmware, reporting a problem) is on [Bebux's site](https://4riadnabk.github.io/bebux/).

**Status: in progress.** The screens, navigation, sequencer, recorder and sound engines run on the simulator
and in the [browser emulator](https://4riadnabk.github.io/bebux/emu/); testing on the device is next. The plan is in
[`docs/plan.md`](docs/plan.md) (in Spanish).

## What it is for

Most FM-1 firmwares are built around playing one sound or one pattern. Bebux is built around **a song**:

- **5 tracks** (P1–P5), each with its own sound, 64 steps per pattern.
- **Sections** A–D (intro, verse, chorus, bridge…) and an **arrangement** of up to 16 blocks.
- **Recording** like a small DAW: takes over the loop become **layers**, each with its own sound.
- **Step editing** with accent, slide, tie, chance, ratchet and conditions (1:2, 3:4, FILL).
- **Two ways to pick a sound:** *Circuits* (the sound engines, every parameter) and *Pedals* (finished
  instruments with 4 musical knobs and 8 variants, to sound good fast).
- **Live tools:** performance effects on the white keys (Repeat, Reverse, Tape stop, Freeze, Fill…), a stage
  page (volume limit, velocity, transpose, USB keyboard) and a panic key.

## How it works on the device

Every screen belongs to a **family**, and every family has a color (configurable). The screen is black with one
flat color card, so you always know where you are at a glance.

- **Page buttons** open the main screens: HOME (song), SEQ (section, then a step), REC, SAVE, EDIT (circuit →
  filter → voice), ENV, LFO, SCL, ARP, FX, GLBL (mix → MIDI → settings → samples).
- **K1–K4** are always the four columns at the bottom of the screen. **OCT– / OCT+** turn pages, cancel and
  confirm. **ALGORITHM** picks the track, **PRESETS** its sound.
- **HOME + a black key** opens everything else, with no waiting on long presses. The 11 black keys come in
  groups of 3 · 2 · 3 · 2 · 1 and each group is a family:

| Group | Keys | Screens |
| --- | --- | --- |
| Song | OP1 OP2 OP3 | Arrangement, Layers, Automation |
| Sound | OP4 OP5 | Instrument (Circuits), Pedals |
| Live | OP6, 7th, 8th | Performance, Stage, Mix |
| System | MONO POLY | Settings, Colors |
| — | last | Panic |

Holding HOME for 0.4 s shows this map on screen.

Lists use one selector everywhere: the chosen row stays fixed in the middle, grows slightly and turns bold,
the list slides under it like an old iPod, and the other rows fade with distance.

## Design

The visual side has its own folder, [`design/`](design/), and can be used without the firmware:
[`design/screens/`](design/screens/) has every screen as the device draws it, as editable SVG (240×240, text
in Barlow Semi Condensed) ready for Figma, in Spanish and English; `python3 design/export.py` exports them again
from the firmware. The concept the firmware was built from is in [`design/concept/`](design/concept/).

The rules come from one priority, **the music first**:

- Flat colors only: no gradients, shadows or transparency; one filled shape per screen.
- A short palette: 8 colors plus black, white and two greys.
- Shapes and type sizes pre-rendered at build time as 4-bit bitmaps.
- The full screen is drawn only when it opens (about 77 ms over SPI); after that, only what changes.
- No transitions except the selector. The interface runs below the audio in priority.

**Languages:** there are two builds, **bebux-es** and **bebux-en**; you install the one in your language.
Sound and effect terms (Cutoff, Attack, Delay, Reverb, Mix…) are in English in both.

## The base system

| Layer | What it gives Bebux |
| --- | --- |
| [fm1-base](https://github.com/charlesvestal/fm1-base) (MPL-2.0), as the `base/` submodule | The platform above the hardware: screen, drawing and fonts, panel and LEDs, audio, MIDI over USB and TRS, storage, updates. Also a host simulator and a browser emulator that run the same app, and the tools to build, package and install it. |
| [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0) | The board support underneath fm1-base: the FM-1's JieLi AC791N chip, its 240×240 ST7789 screen and its flash. |
| [Felucca](https://github.com/hugelton/Felucca) (GPL-3.0) | The sound engines and sequencer ideas Bebux builds on (ANALOG, FM6, DRUM, SAMPLE, GRAIN…), and the performance effects list. |
| [h1](https://github.com/jakehandy/h1) (MIT) | A reference for stability (safe mode, defensive loading of saved data, crash log, fuzz tests) and for the Pedals. |

## Repository

| Folder | Contents |
| --- | --- |
| `app/` | The Bebux firmware: `app.c`, `app.h`, `fm1.toml` (name, identity, options) |
| `base/` | fm1-base, as a submodule |
| `design/` | The visual side, on its own: `screens/` (every screen as editable SVG, for Figma), `export.py`, `concept/` (the original concept) |
| `docs/` | The plan: languages, screens, buttons and shortcuts, drawing rules, stability, roadmap |

## Build

Every push builds and tests on GitHub Actions (`.github/workflows/build.yml`), and `site.yml` publishes the
emulator and the site. A release is a tag: `git tag v0.1.0 && git push origin v0.1.0` builds both languages on
GitHub with the shared FM-1 builder (`release.yml`, [zvenson/fm1-build](https://github.com/zvenson/fm1-build)),
runs the tests, signs where every package came from, and publishes them on the
[releases page](https://github.com/4riadnabk/bebux/releases); the site's installer then installs that version.
To check a package: `gh attestation verify bebux-0.1.0.fwsc --repo 4riadnabk/bebux`.

On Linux or macOS:

    git clone --recursive https://github.com/4riadnabk/bebux
    cd bebux
    ./build.sh --host                                   # simulator: app/build/host/bebux_host
    base/tools/setup_toolchain.sh --only jieli,ac79-sdk  # JieLi compiler (once)
    ./build.sh                                          # firmware: app/build/*.fwsc

The simulator runs the same app as the device. A command script (`app/tests/*.txt`: `press SEQ`,
`turn K1 3`, `shot screen.png`…) drives it and saves 240×240 screenshots.

## Install

Use the [installer](https://4riadnabk.github.io/bebux/install/) on Bebux's site, from Chrome or Edge on a computer, over a USB data cable. Back
up first on the [Backup page](https://4riadnabk.github.io/bebux/backup/): it saves the song to a `.bebux` file and puts it back. The installer
also puts M-VAVE's firmware back, and reads the FM-1's crash records to report a problem. Every version, in Spanish
(`bebux-X.Y.fwsc`) and English (`bebux-en-X.Y.fwsc`), is on the [releases page](https://github.com/4riadnabk/bebux/releases).

## Roadmap

1. Skeleton: all 32 screens and the navigation, no sound, checked with simulator screenshots; accented
   characters in the fonts; Spanish and English builds.
2. Sequencer: 5 tracks × 64 steps, sections, arrangement, step editing, layers, verified saving.
3. Circuits from Felucca, filter, envelopes, LFO; then the Pedals.
4. Mix, effects, performance, stage, MIDI, settings, samples and USB backup.
5. Measure the CPU with 5 tracks.

## Licence

GPL-3.0-only (see `LICENSE`), because Bebux plans to use Felucca's GPL sound engines and sequencer.
fm1-base and felucca-bsp are MPL-2.0; h1 is MIT.

## Credits

- [fm1-base](https://github.com/charlesvestal/fm1-base), by Charles Vestal.
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) and [Felucca](https://github.com/hugelton/Felucca), by Hügelton Instruments.
- [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT), by Leo Kuroshita / Hügelton Instruments: the ANALOG, LOFI, TRIO, WHEEL, NOISE and PHASE circuits and their presets, as the `app/fe` submodule.
- [h1](https://github.com/jakehandy/h1), by Jake Handy.
