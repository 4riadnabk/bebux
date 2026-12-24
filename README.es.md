# Bebux

Firmware para el **M-VAVE FM-1**, pensado para armar temas enteros en el aparato, sin compu: 5 pistas,
secciones, arreglo, grabación y una interfaz liviana para que la mayor parte del chip quede para la música.

[Read in English](README.md)

<p align="center">
  <a href="https://4riadnabk.github.io/bebux/emu/"><img src="docs/img/fm1.png" width="392" alt="El M-VAVE FM-1: cuerpo blanco con perillas negras, una pantalla chica, dos filas de botones azules y un teclado azul"></a>
</p>

**[Probá Bebux en el navegador →](https://4riadnabk.github.io/bebux/emu/)** El emulador muestra este mismo panel: hacé
clic en las perillas, los botones y las teclas, o tocalo con el teclado de la compu o con un teclado MIDI.

**[Instalalo en tu FM-1 →](https://4riadnabk.github.io/bebux/install/)** desde Chrome o Edge, por USB. Todo lo demás (respaldar tu canción,
volver al firmware de M-VAVE, informar un problema) está en el [sitio de Bebux](https://4riadnabk.github.io/bebux/).

**Estado:** en desarrollo. Las pantallas, la navegación, el secuenciador, la grabación y los motores de sonido
funcionan en el simulador y en el [emulador del navegador](https://4riadnabk.github.io/bebux/emu/); lo próximo es
probarlo en el aparato. Hay dos versiones: **bebux-es** (español) y **bebux-en** (inglés).

## Cómo está armado

| Carpeta | Qué hay |
| --- | --- |
| `app/` | El firmware de Bebux: `app.c`, `app.h`, `fm1.toml` (nombre, identidad, opciones) |
| `base/` | [fm1-base](https://github.com/charlesvestal/fm1-base) como submódulo: la plataforma del FM-1 (pantalla, teclas, audio, MIDI, memoria, actualización), el simulador y las herramientas de compilación |
| `design/` | La parte visual, independiente del firmware: `screens/` (todas las pantallas en SVG editable, para Figma, en español e inglés), `export.py` (las vuelve a exportar desde el firmware) y `concept/` (el concepto original). Ver [`design/README.es.md`](design/README.es.md) |
| `docs/` | Plan del firmware: idiomas, pantallas, botones y atajos, reglas de dibujo, estabilidad |

## Compilar

Cada push a GitHub compila y corre las pruebas solo (`.github/workflows/build.yml`), y `site.yml` publica el
emulador y el sitio. Una versión es un tag: `git tag v0.1.0 && git push origin v0.1.0` compila los dos idiomas en
GitHub con el compilador compartido del FM-1 (`release.yml`, [zvenson/fm1-build](https://github.com/zvenson/fm1-build)),
corre las pruebas, firma de dónde sale cada paquete y los publica en
[releases](https://github.com/4riadnabk/bebux/releases); el instalador del sitio pasa a instalar esa versión.

En una compu con Linux o macOS:

    git clone --recursive https://github.com/4riadnabk/bebux
    cd bebux
    ./build.sh --host                                   # simulador: app/build/host/bebux_host
    base/tools/setup_toolchain.sh --only jieli,ac79-sdk  # compilador de JieLi (una vez)
    ./build.sh                                          # firmware: app/build/*.fwsc

El simulador corre la misma app que el aparato. Un script de comandos (`app/tests/*.txt`: `press SEQ`,
`turn K1 3`, `shot pantalla.png`…) la maneja y guarda capturas de 240×240.

## Instalar

Usá el [instalador](https://4riadnabk.github.io/bebux/install/) del sitio de Bebux, desde Chrome o Edge en una compu, con un cable USB de
datos. Antes, hacé un respaldo en la [página de respaldo](https://4riadnabk.github.io/bebux/backup/): guarda la canción en un archivo `.bebux` y
la vuelve a cargar. El instalador también vuelve al firmware de M-VAVE y lee los registros de fallas del FM-1 para
informar un problema. Cada versión, en español (`bebux-X.Y.fwsc`) y en inglés (`bebux-en-X.Y.fwsc`), está en
[releases](https://github.com/4riadnabk/bebux/releases).

## Licencia

GPL-3.0-only (ver `LICENSE`), porque Bebux va a usar motores de sonido y el secuenciador de
[Felucca](https://github.com/hugelton/Felucca) (GPL-3.0). fm1-base y felucca-bsp son MPL-2.0.

## Créditos

- [fm1-base](https://github.com/charlesvestal/fm1-base), de Charles Vestal.
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) y [Felucca](https://github.com/hugelton/Felucca), de Hügelton Instruments.
- [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT), de Leo Kuroshita / Hügelton Instruments: los circuitos ANALOG, LOFI, TRIO, WHEEL, NOISE y PHASE con sus presets, en el submódulo `app/fe`.
- [h1](https://github.com/jakehandy/h1), de Jake Handy (MIT): referencia de estabilidad y de los Pedales.
