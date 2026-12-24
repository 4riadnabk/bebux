# Bebux

Bebux turns the M-VAVE FM-1 into a small studio for sketching whole songs away from the computer: drums and four
instruments on 78 sounds, sections of sixteen steps arranged into a song, and a recorder that keeps your live playing
in time, from 1/4 to 1/32. Every screen was designed for the FM-1, in Spanish or English.

![The FM-1: an off-white body, black knobs, a small screen, two rows of blue buttons and a blue keyboard](img/fm1.png "The M-VAVE FM-1")

This is version {{VERSION}}. You install it at your own risk; the installer can put M-VAVE's own firmware back.

- [Try it in your browser](emu/). The same code as on the FM-1, with sound: click the knobs, buttons and keys, or
  play it from your computer's keyboard or a MIDI keyboard. No FM-1 needed.
- [Install](install/) it from Chrome or Edge, with the FM-1 connected by USB. **Back up first** on the
  [Backup page](backup/): installing can lose what the FM-1 has saved.
- [Back up your song](backup/) to a `.bebux` file on your computer, and put it back on the FM-1.
- [Download {{PKG}}](firmware/{{PKG}}) to install it from a terminal: `python3 tools/fm1_install.py {{PKG}}` in
  fm1-base. The English build and every earlier version are on the
  [releases page](https://github.com/4riadnabk/bebux/releases).
- The [Source](https://github.com/4riadnabk/bebux), under GPL-3.0, with every screen as editable SVG in `design/`.

![Bebux playing a song: the Tema screen with its tempo, five tracks and their steps](img/screen-playing.png "Bebux on the FM-1's screen")

## If something goes wrong

- **Back to M-VAVE's firmware**: the [installer](install/) has a section, "Back to the stock firmware", that puts
  the original FM-1 firmware back over the same USB cable.
- **Report a problem**: if Bebux stops or restarts, connect the FM-1 and open the [installer](install/). "Report a
  problem" reads what the FM-1 recorded about the crash; paste it in a
  [new issue](https://github.com/4riadnabk/bebux/issues/new) with what you were doing.
- **An FM-1 that won't start**: the installer offers m-bootloader after Bebux. With it, holding PLAY while you
  switch the FM-1 on opens a recovery menu, and REC its update mode, even when a firmware won't start. Without it,
  see [recovering an FM-1 that won't start](https://github.com/hugelton/felucca-bsp/tree/main/tools).

## En español

Bebux convierte el M-VAVE FM-1 en un pequeño estudio para bocetar canciones completas lejos de la computadora:
batería y cuatro instrumentos con 78 sonidos, secciones de dieciséis pasos que se ordenan en una canción, y una
grabadora que mantiene en tiempo lo que tocás, de 1/4 a 1/32. Cada pantalla está diseñada para el FM-1, en español o
en inglés.

- [Probalo en el navegador](emu/).
- [Instalalo](install/) desde Chrome o Edge, con el FM-1 conectado por USB. **Primero hacé un respaldo** en la
  [página de respaldo](backup/): instalar puede borrar lo que el FM-1 tiene guardado.
- [Respaldá tu canción](backup/) en un archivo `.bebux` en tu computadora, y volvé a cargarla en el FM-1.
- Para volver al firmware de M-VAVE o informar un problema, usá el [instalador](install/) ("Back to the stock
  firmware" y "Report a problem").

Built on [fm1-base](https://github.com/charlesvestal/fm1-base) (Charles Vestal) and
[felucca-bsp](https://github.com/hugelton/felucca-bsp), with sounds from [Felucca](https://github.com/hugelton/Felucca)
and [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) by Leo Kuroshita, Hügelton Instruments.
M-VAVE and FM-1 are trademarks of their owners. Bebux is not affiliated with M-VAVE.
