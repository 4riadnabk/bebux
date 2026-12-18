# Plan de Bebux

Diseño de referencia: `design/mockups/` (un archivo por pantalla). Cada pantalla mide 240×240 en el FM-1; los
mockups la muestran al doble (480×480).

## Familias y colores

Cada familia de pantallas tiene un color. El color aparece solo en el título, la línea bajo el título, la opción
elegida y las teclas de ayuda. Se cambia en **Colores** (mantener GLBL).

| Familia | Color | Pantallas |
| --- | --- | --- |
| Canción | uno por pantalla | Tema (naranja), Sección (rosa), Arreglo (azul), Grabar (rojo), Guardar (verde) |
| Notas | rosa / rojo | Escala y acordes, Arpegiador, Automatización |
| Sonido | violeta | Instrumento, Motor, Editor FM6, Kit de batería, Filtro, Voz, Envolventes, LFO y modulación, Presets |
| Mezcla y efectos | celeste | Mezcla, Efectos, Performance |
| Sistema | amarillo | MIDI, Ajustes, Samples y respaldo, Colores |

## Botones

| Botón | Toque | Mantener |
| --- | --- | --- |
| HOME | Tema | — |
| SEQ | Sección (otra vez: sección siguiente) | Arreglo |
| REC | Grabar (empieza / para la toma) | Deshace la última toma |
| SAVE | Guardar tema | Deshace la última carga / guarda variante (en Presets) |
| EDIT | Motor → Filtro → Voz (Motor es FM6 o Kit según el instrumento) | Instrumento |
| ENV | Envolventes (otra vez: ENV 2) | — |
| LFO | LFO 1 → LFO 2 → Modulación | — |
| SCL | Escala y acordes | Tecla = tónica |
| ARP | Arpegiador on/off | Hold |
| FX | Efectos: inserts → envíos → master | Performance |
| GLBL | Mezcla → MIDI → Ajustes → Samples | Colores |
| PRESETS (perilla) | Presets de la pista | — |
| ALGORITHM (perilla) | Elige la pista P1–P5 | — |
| K1–K4 | Las cuatro columnas de abajo, siempre en el mismo orden | — |
| OCT– / OCT+ | Página anterior / siguiente, cancelar / confirmar | — |

## Reglas de dibujo (prioridad: la música)

1. Fondo negro plano. Sin degradés, sombras ni transparencias.
2. El color de la pantalla solo en: título, línea bajo el título, selección y teclas de ayuda.
3. Un solo bloque relleno por pantalla: la opción elegida. El resto es texto, puntos o líneas finas.
4. Puntas de cápsulas, círculos e íconos pre-dibujados al compilar (bitmaps de 4 bits, como las letras).
5. Pantalla completa solo al entrar (~77 ms por DMA). Después, solo lo que cambia: paso actual, línea de
   reproducción, valor de perilla.
6. Paleta corta: 8 colores + negro, blanco y 2 grises.
7. Sin animaciones de transición. Solo se mueve lo que da información musical.
8. Tres tamaños de letra: título, texto, ayuda.
9. Grabar: solo la franja de la línea de reproducción y la nota tocada; grilla con marcas por tiempo.
10. La interfaz corre con menos prioridad que el audio; el segundo núcleo queda para sonido.

## Hoja de ruta

1. Esqueleto: las 24 pantallas y la navegación por botones, sin sonido. Probado con capturas del simulador.
2. Secuenciador de 5 pistas × 64 pasos, secciones A–D, arreglo de 16 bloques, guardado verificado.
3. Motores de sonido de Felucca (ANALOG, FM6, DRUM, SAMPLE…), filtro, envolventes, LFO.
4. Mezcla, efectos, performance, MIDI, ajustes, samples y backup por USB.
5. Medir CPU con 5 pistas. Si no alcanza, la pista 5 solo con motores livianos (SAMPLE, DRUM).

## Pendientes a confirmar

- `id_prefix = "FM-1_82"` en `app/fm1.toml` es provisorio: tiene que ser único entre los firmwares del FM-1.
- Qué efectos de Performance ya existen en Felucca y cuáles hay que programar.
