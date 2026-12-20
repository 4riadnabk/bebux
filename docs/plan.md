# Plan de Bebux

Diseño de referencia: `design/concept/v2/project/` (un archivo por pantalla, generados por `design/concept/v2/gen5.py`). Cada
pantalla mide 240×240 en el FM-1; los archivos la muestran al doble (480×480). La primera versión del diseño
quedó en `design/concept/v1/` solo como historia.

## Idiomas

Hay dos firmwares: **bebux-es** y **bebux-en**. Cada persona instala el de su idioma; no hay selector de idioma
en el aparato.

Los términos de sonido y efectos van **siempre en inglés**, en las dos versiones: Delay, Reverb, Tone, Mix,
Cutoff, RES, Drive, Attack, Decay, Sustain, Release, Rate, Depth, Shape, Phase, Glide, Detune, Level, Pan,
Send, Type, Amount, Velocity, Swing, Repeat, Reverse, Tape stop, Freeze, Fill, etc. El resto de la interfaz
(nombres de pantallas, menús, ayudas) se traduce.

| Español | English |
| --- | --- |
| Circuitos | Circuits |
| Pedales | Pedals |

## Estilo

- Fondo negro plano. Cada pantalla tiene una tarjeta de color plano con tinta negra: el color dice en qué
  familia estás.
- Pastillas con contorno, números grandes y livianos, listas que se aclaran con la distancia.
- Un solo relleno por pantalla.
- Pantallas con más de una página: toggle de segmentos en la tarjeta (como `1 2 MOD` en LFO o `1 2` en
  Delay). OCT± cambia de página y el toggle marca la actual.

## Familias y colores

Se cambian en **Colores** (HOME + POLY).

| Familia | Color | Pantallas |
| --- | --- | --- |
| Tema | Salvia #D6E2CC | Tema, Atajos |
| Sección y notas | Oliva #A3921A | Sección, Escala y acordes, Arpegiador, Paso |
| Arreglo | Cielo #9CC3E4 | Arreglo |
| Grabar | Naranja #FF5B2E | Grabar, Capas, Automatización |
| Sonido | Lavanda #A79BC9 | Instrumento, Circuito, Pedales, Editor FM6, Kit, Filtro, Voz, Envolventes, LFO y modulación, Presets |
| Mezcla y efectos | Rosa #E8A0B4 | Mezcla, Efectos, Delay, Reverb, Performance, Escenario |
| Guardar | Amarillo #E6D24A | Guardar |
| Sistema | Blanco #E4E4E4 | MIDI, Ajustes, Samples y respaldo, Colores |

## Selector

Variante **B**: el renglón elegido queda fijo en el centro y la lista se desliza (se frena en los extremos). El
elegido crece 1–2 pt y se ve más claro (blanco sobre negro) o más oscuro y en negrita (sobre las tarjetas de
color). Los demás se aclaran según la distancia. Animación tipo iPod viejo: ~180 ms, con tamaños de letra
intermedios pre-dibujados al compilar. Prototipo interactivo: `design/concept/v2/project/V2-SelectorB.dc.html`.

## Sonido: Circuitos y Pedales

- **Circuitos**: los motores de sonido con todos sus parámetros, en páginas de 4 perillas (ANALOG, FM6, DRUM,
  SAMPLE, GRAIN, PHYS, VOICE, LOFI, NOISE, SLICE, WHEEL, PHASE).
- **Pedales**: instrumentos terminados, con 4 perillas de nombre musical y 8 variantes (inspirados en los de
  [h1](https://github.com/jakehandy/h1)). EDIT abre el circuito que llevan adentro.

## Botones

| Botón | Toque |
| --- | --- |
| HOME | Tema (mantener: Atajos, ver abajo) |
| SEQ | Sección (otra vez: sección siguiente). SEQ + tecla blanca: Paso |
| REC | Grabar (empieza / para la toma). Mantener: deshace la última toma |
| SAVE | Guardar tema. Mantener: deshace la última carga |
| PLAY | Play / stop |
| EDIT | Circuito → Filtro → Voz (con FM6 o DRUM, el Circuito es el editor FM6 o el Kit) |
| ENV | Envolventes (otra vez: ENV 2) |
| LFO | LFO 1 → LFO 2 → Modulación |
| SCL | Escala y acordes. SCL + tecla: tónica |
| ARP | Arpegiador on/off. Mantener: hold |
| FX | Efectos: inserts → envíos → master |
| GLBL | Mezcla → MIDI → Ajustes → Samples |
| PRESETS (perilla) | Presets de la pista |
| ALGORITHM (perilla) | Elige la pista P1–P5 |
| MASTER (perilla) | Volumen |
| K1–K4 | Las cuatro columnas de abajo, siempre en el mismo orden |
| OCT– / OCT+ | Página anterior / siguiente, cancelar / confirmar |

Ningún botón abre una pantalla por mantenerlo apretado: esas pantallas van con HOME + tecla negra.

### Atajos: HOME + tecla negra

- Tocar HOME y soltar: Tema.
- Mantener HOME 0,4 s: aparece el mapa de atajos. Soltarlo sin tocar una negra vuelve a donde estabas.
- HOME + negra: abre la pantalla al instante, sin tocar nota.

Las 11 negras vienen en grupos de 3 · 2 · 3 · 2 · 1; cada grupo es una familia.

| Grupo | Tecla | Pantalla |
| --- | --- | --- |
| Canción | OP1 | Arreglo |
| | OP2 | Capas |
| | OP3 | Automatización |
| Sonido | OP4 | Instrumento |
| | OP5 | Pedales |
| En vivo | OP6 | Performance |
| | 7.ª | Escenario |
| | 8.ª | Mezcla |
| Sistema | MONO | Ajustes |
| | POLY | Colores |
| — | última | Pánico: corta todo el sonido |

## Performance

Efectos que suenan mientras sostenés la tecla blanca (lista de Felucca): Repeat 1/8, 1/16, 1/32, Reverse,
LPF · HPF, Tape stop, Freeze, Oct up, Oct down, Flanger, Phaser, Rev throw, Echo throw y **Fill** (G5, dispara
los pasos con condición FILL). K2 pasa un efecto a otra tecla. Negras: mute de P1–P5 mientras las sostenés.

## Reglas de dibujo (prioridad: la música)

1. Fondo plano. Colores planos: sin degradés, sombras ni transparencias.
2. Un solo bloque relleno por pantalla: la opción elegida.
3. Puntas de cápsulas, círculos e íconos pre-dibujados al compilar (bitmaps de 4 bits, como las letras).
4. Pantalla completa solo al entrar (~77 ms por DMA). Después, solo lo que cambia: paso actual, línea de
   reproducción, valor de perilla.
5. Paleta corta: 8 colores + negro, blanco y 2 grises.
6. Sin transiciones, salvo el selector (tamaños intermedios pre-dibujados).
7. Grabar: solo la franja de la línea de reproducción y la nota tocada.
8. La interfaz corre con menos prioridad que el audio; el segundo núcleo queda para sonido.

## Estabilidad (lecciones de h1 y Felucca)

- Modo seguro: si falla dos veces al arrancar, arranca sin sonido con USB activo y sin cargar lo guardado.
- Leer lo guardado byte por byte y acotar cada valor a su rango.
- No leer palabras desde direcciones impares; nada de divisiones de 64 bits; contadores largos en enteros, no
  en float; el watchdog reinicia a los 8 s.
- Guardar cuando no suena nada (borrar la memoria corta el audio ~50 ms) y verificar lo guardado.
- Limitador y soft clip en el master, filtro de continua; cambiar de motor al inicio de un bloque de audio.
- Pruebas automáticas en el simulador, historial de fallas en memoria y lectura de rendimiento por MIDI.

## Hoja de ruta

1. Esqueleto: las 32 pantallas y la navegación (botones y atajos), sin sonido. Probado con capturas del
   simulador. Letras con tilde en las fuentes. Dos builds: bebux-es y bebux-en.
2. Secuenciador de 5 pistas × 64 pasos, secciones A–D, arreglo de 16 bloques, paso con accent / slide / tie,
   chance y condiciones, capas, guardado verificado.
3. Circuitos de Felucca, filtro, envolventes, LFO; después los Pedales.
4. Mezcla, efectos, performance, escenario, MIDI, ajustes, samples y backup por USB.
5. Medir CPU con 5 pistas. Si no alcanza, la pista 5 solo con circuitos livianos (SAMPLE, DRUM).

## Pendientes a confirmar

- `id_prefix = "FM-1_82"` en `app/fm1.toml` es provisorio: tiene que ser único entre los firmwares del FM-1.
- Licencia: GPL-3.0 si usamos los motores GPL de Felucca (FM6, DRUM, GRAIN, SAMPLE, SLICE); con solo partes
  MIT/MPL (h1, motores MIT de Felucca, fm1-base) podría ser otra.
- Nombres propios para los Pedales (por ahora, los de h1).
- Cuántos Pedales entran en la memoria.
