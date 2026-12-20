# Diseño de Bebux

[Read in English](README.md)

Esta carpeta es la parte visual de Bebux: todo lo que hay acá se puede usar, editar y compartir por separado,
sin compilar el firmware. El firmware (`app/`) no lee nada de esta carpeta.

| Carpeta | Qué hay |
| --- | --- |
| [`screens/es/`](screens/es/), [`screens/en/`](screens/en/) | Todas las pantallas tal como están hoy en el aparato, en español y en inglés |
| [`concept/`](concept/) | El concepto con el que se construyó el firmware: `v2/` (32 pantallas a 480×480, en HTML, y los scripts que las generaron) y `v1/`, la primera versión |
| [`export.py`](export.py) | Vuelve a exportar `screens/` desde el firmware |

## Las pantallas

Cada pantalla es un SVG de **240 × 240**, el tamaño de la pantalla del FM-1, hecho con las mismas figuras que
dibuja el firmware: rectángulos redondeados, círculos, líneas y **texto editable**. Las posiciones y los colores
son los del aparato.

- `NN-nombre.svg`: una pantalla. Si arrastrás varias juntas a Figma, cada una queda como un frame aparte;
  también se abren en Illustrator e Inkscape.
- `all.svg`: todas las pantallas en una sola hoja, cada una en un grupo con su nombre.
- `png/`: la captura del simulador de cada pantalla, para comparar.

**Tipografía:** Barlow Semi Condensed ([Google Fonts](https://fonts.google.com/specimen/Barlow+Semi+Condensed),
ya incluida en Figma), de la que salen las fuentes del firmware:

| Estilo | Tamaño | Peso | Para qué |
| --- | --- | --- | --- |
| T | 10 | SemiBold | nombres de perillas, pies (solo mayúsculas) |
| XS | 12 | SemiBold | la barra de estado, píldoras, valores chicos |
| S | 15 | Medium | títulos de tarjeta, valores de listas |
| B | 15 | Bold | el valor elegido |
| M | 23 | SemiBold | valores de perillas, filas de listas |
| L | 31 | Bold | el número grande |

En el SVG, un texto puede quedar un poco más ancho o más angosto que en el aparato: el firmware redondea el
ancho de cada letra a píxeles enteros.

## Cuadrícula

Todas las pantallas usan la misma cuadrícula (en píxeles de la pantalla de 240 × 240):

| | |
| --- | --- |
| Barra de estado | filas 0–22 |
| Tarjeta | x 6–234, desde la fila 24, radio de esquina 14 |
| Contenido | x 18–222 (204 de ancho); cuatro columnas de perillas de 51 |
| Filas | encabezado 36, cuerpo 66, lista 88, perillas 178, ayudas 224 |

## Del diseño al firmware

Las pantallas las dibuja el código, en `app/app.c`; un SVG editado acá no cambia el firmware por sí solo. Para
llevar un cambio al aparato, se describe (o se comparte el SVG editado) y se ajusta el código de dibujo. Después
se exporta de nuevo, así esta carpeta siempre muestra lo que dibuja el aparato:

    git clone --recursive https://github.com/4riadnabk/bebux
    cd bebux
    python3 design/export.py

Compila el simulador en los dos idiomas, recorre las pantallas con `app/tests/screens.txt` y reescribe
`screens/`. Cada pantalla la escribe el comando `svg ARCHIVO` del simulador.

## Licencia

GPL-3.0-only, como el resto del repositorio (ver [`LICENSE`](../LICENSE)). Barlow está bajo la SIL Open Font
License.
