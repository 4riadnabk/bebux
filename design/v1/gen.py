#!/usr/bin/env python3
"""FM-1 mockup artboards: near-black ground, flat solid colours, pills and circles."""
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'mockups')
INK = '#0A0A0A'
TXT = '#EDEDED'
DIM = '#A3A3A3'
LINE = '#3A3A3A'
BG = '#161616'

C = {  # one solid colour per screen
    'tema': ('#F77A0A', 'NARANJA'),
    'seccion': ('#EC8499', 'ROSA'),
    'arreglo': ('#4F8BFF', 'AZUL'),
    'grabar': ('#FF3B2F', 'ROJO'),
    'instrumento': ('#CC66E6', 'VIOLETA'),
    'guardar': ('#00E05A', 'VERDE'),
    'colores': ('#E8C22E', 'AMARILLO'),
    'mezcla': ('#82C4F0', 'CELESTE'),
}
TRACK = ['#F77A0A', '#EC8499', '#4F8BFF', '#3FB8A5', '#CC66E6']

ICON = {
    'play': '<path d="M9 6l10 6-10 6z" fill="{c}"></path>',
    'wave': '<g stroke="{c}" stroke-width="2.6" stroke-linecap="round"><path d="M5 10v4"></path><path d="M9 7v10"></path><path d="M13 4v16"></path><path d="M17 8v8"></path><path d="M21 10v4"></path></g>',
    'up': '<g stroke="{c}" stroke-width="2.6" stroke-linecap="round" fill="none"><path d="M7 17L17 7"></path><path d="M9 7h8v8"></path></g>',
    'rec': '<circle cx="12" cy="12" r="6" fill="{c}"></circle>',
    'down': '<g stroke="{c}" stroke-width="2.6" stroke-linecap="round" fill="none"><path d="M17 7L7 17"></path><path d="M7 9v8h8"></path></g>',
    'ring': '<circle cx="12" cy="12" r="6" fill="none" stroke="{c}" stroke-width="2.6"></circle>',
    'check': '<path d="M6 12.5l4 4 8-9" fill="none" stroke="{c}" stroke-width="2.8" stroke-linecap="round" stroke-linejoin="round"></path>',
}


def icon(name, c, size=24):
    return f'<svg width="{size}" height="{size}" viewBox="0 0 24 24" aria-hidden="true">{ICON[name].format(c=c)}</svg>'


def page(title, label, h1, desc, key, screen, legend):
    c = C[key][0]
    leg = '\n'.join(
        f'<div style="display: flex; gap: 12px; align-items: baseline">'
        f'<span style="flex: 0 0 140px; font-size: 14px; font-weight: 800; color: {c}">{k}</span>'
        f'<span style="font-size: 15px; line-height: 1.4; color: #D4D4D4">{w}</span></div>'
        for k, w in legend)
    return f'''<!doctype html>
<html lang="es">
<head>
<meta charset="utf-8">
<title>{title}</title>
<script src="./support.js"></script>
</head>
<body>
<x-dc>
<helmet>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link href="https://fonts.googleapis.com/css2?family=Inter:wght@500;700;800&display=swap" rel="stylesheet">
<style>
body{{margin:0}}
a{{color:{c}}}a:hover{{color:#FFFFFF}}
</style>
</helmet>
<div style="width: 560px; height: 940px; box-sizing: border-box; padding: 40px; background: {BG}; color: {TXT}; font-family: 'Inter', sans-serif; font-feature-settings: 'tnum' 1; display: flex; flex-direction: column; gap: 22px">
<div style="display: flex; flex-direction: column; gap: 6px">
<p style="margin: 0; font-size: 13px; font-weight: 700; letter-spacing: 0.06em; color: {c}">{label}</p>
<h1 style="margin: 0; font-size: 44px; font-weight: 800; letter-spacing: -0.02em; color: #FFFFFF">{h1}</h1>
<p style="margin: 0; font-size: 16px; line-height: 1.45; color: {DIM}">{desc}</p>
</div>
<div style="width: 480px; height: 480px; box-sizing: border-box; border-radius: 28px; background: #0B0B0B; border: 1px solid #2A2A2A; overflow: hidden; padding: 18px 20px; display: flex; flex-direction: column; gap: 7px">
{screen}
</div>
<div style="display: flex; flex-direction: column; gap: 9px">
{leg}
</div>
</div>
</x-dc>
<script type="text/x-dc" data-dc-script data-props='{{"$preview":{{"width":560,"height":940}}}}'>
class Component extends DCLogic {{
  renderVals() {{
    return {{}};
  }}
}}
</script>
</body>
</html>
'''


def head(key, title, ic, status):
    c = C[key][0]
    return (f'<div style="display: flex; align-items: center; justify-content: space-between; padding: 0 4px">'
            f'<span style="font-size: 28px; font-weight: 800; letter-spacing: -0.01em; color: {c}">{title}</span>'
            f'<span style="width: 34px; height: 34px; box-sizing: border-box; border-radius: 50%; border: 2px solid {c}; display: flex; align-items: center; justify-content: center">{icon(ic, c, 18)}</span></div>\n'
            f'<div style="height: 2px; margin: 0 4px; background: {c}"></div>\n'
            f'<div style="display: flex; justify-content: space-between; padding: 0 4px; margin-bottom: 4px; font-size: 13px; font-weight: 700; color: {DIM}">{"".join(f"<span>{s}</span>" for s in status)}</div>')


def row(left, right, sel, key, size=16, h=34):
    c = C[key][0]
    st = (f'background: {c}; color: {INK}; font-weight: 800' if sel
          else f'color: {TXT}; font-weight: 500')
    return (f'<div style="display: flex; align-items: center; justify-content: space-between; gap: 8px; height: {h}px; box-sizing: border-box; padding: 0 16px; border-radius: 999px; font-size: {size}px; {st}">'
            f'<span style="white-space: nowrap">{left}</span><span style="white-space: nowrap">{right}</span></div>')


def hints(pairs):
    cells = ''.join(
        f'<span style="display: flex; align-items: center; gap: 6px; white-space: nowrap"><span style="color: #FFFFFF; font-weight: 800">{a}</span>{b}</span>'
        for a, b in pairs)
    return f'<div style="margin-top: auto; display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 6px 10px; font-size: 12px; font-weight: 700; color: #C4C4C4">{cells}</div>'


def write(name, html):
    with open(os.path.join(OUT, name), 'w') as f:
        f.write(html)


# 1 Tema --------------------------------------------------------------------
k = 'tema'
c = C[k][0]
secs = [('A  Intro', '4 comp'), ('B  Estrofa', '8 comp'), ('C  Estribillo', '8 comp'), ('D  Puente', '4 comp')]
order = ['A', 'B', 'B', 'C', 'B', 'C', 'C', 'D', 'C', 'C']
bars = {'A': 4, 'B': 8, 'C': 8, 'D': 4}
strip = ''.join(
    f'<span style="flex: {bars[l]} 1 0px; display: flex; flex-direction: column; align-items: center; gap: 4px">'
    f'<span style="font-size: 12px; font-weight: 800; color: {"#FFFFFF" if i == 4 else (c if i < 4 else DIM)}">{l}</span>'
    f'<span style="align-self: stretch; height: 4px; background: {"#FFFFFF" if i == 4 else (c if i < 4 else "#3A3A3A")}"></span></span>'
    for i, l in enumerate(order))
screen = '\n'.join([
    head(k, 'Boceto 01', 'play', ['92 BPM · 4/4', 'Lugar 1']),
    *[row(a, b, i == 1, k) for i, (a, b) in enumerate(secs)],
    f'<div style="display: flex; justify-content: space-between; padding: 0 6px; margin-top: 6px; font-size: 13px; font-weight: 700; color: {DIM}"><span>Arreglo</span><span>Compás 29/72 · 1:15</span></div>',
    f'<div style="display: flex; gap: 3px">{strip}</div>',
    hints([('K1', 'Elegir'), ('SEQ', 'Editar'), ('MANT SEQ', 'Arreglo'), ('REC', 'Grabar')]),
])
write('Main.dc.html', page('Pantalla Tema', 'PANTALLA 1 · HOME', 'Tema',
                           'El tema de un vistazo: sus 4 secciones, el arreglo y dónde estás parado.', k, screen, [
                               ('HOME', 'Vuelve acá desde cualquier pantalla'),
                               ('K1', 'Elige una sección (la que está rellena)'),
                               ('SEQ', 'Edita la sección elegida'),
                               ('mantener SEQ', 'Abre el arreglo del tema'),
                               ('REC', 'Abre la pantalla de grabación'),
                               ('mantener GLBL', 'Cambia el color de cada pantalla'),
                           ]))

# 2 Sección -----------------------------------------------------------------
k = 'seccion'
c = C[k][0]
pats = [('P1', 'ANALOG', '1000001010000010'), ('P2', 'FM6', '1000000010000000'),
        ('P3', 'SAMPLE', '0010010000100100'), ('P4', 'DRUM', '1010101110101010'),
        ('P5', 'GRAIN', '1000000000001000')]
rows = []
for i, (pid, eng, p) in enumerate(pats):
    sel = i == 1
    dots = []
    for j, ch in enumerate(p):
        on = ch == '1'
        col = INK if sel else TRACK[i]
        ring = INK if sel else '#4A4A4A'
        style = (f'background: {col}' if on else f'border: 2px solid {ring}')
        if j == 6:
            style += f'; box-shadow: 0 0 0 2px {"#0B0B0B" if sel else c}, 0 0 0 4px {INK if sel else "#FFFFFF"}'
        dots.append(f'<span style="width: 13px; height: 13px; box-sizing: border-box; border-radius: 50%; {style}; margin-right: {"7px" if j % 4 == 3 else "2px"}"></span>')
    st = f'background: {c}; color: {INK}' if sel else f'color: {TXT}'
    rows.append(f'<div style="display: flex; align-items: center; gap: 8px; height: 38px; box-sizing: border-box; padding: 0 14px; border-radius: 999px; {st}">'
                f'<span style="width: 24px; font-size: 15px; font-weight: 800">{pid}</span><span style="width: 58px; font-size: 11px; font-weight: 700">{eng}</span>'
                f'<span style="display: flex; align-items: center">{"".join(dots)}</span></div>')
screen = '\n'.join([
    head(k, 'B · Estrofa', 'wave', ['Pasos 17–32', 'Página 2/4']),
    *rows,
    hints([('K1', 'Pista P2'), ('K2', 'Largo 8c'), ('K3', 'Paso 1/16'), ('K4', 'Swing 54%')]),
])
write('Seccion.dc.html', page('Pantalla Sección', 'PANTALLA 2 · SEQ', 'Sección',
                              'Las 5 pistas de una sección, 16 pasos por página. Círculo lleno: nota. Anillo: paso vacío.', k, screen, [
                                  ('K1 / ALGORITHM', 'Elige la pista, de P1 a P5'),
                                  ('EDIT', 'Sonido de la pista (motor, filtro, voz)'),
                                  ('Teclas', 'Ponen notas en el paso; en DRUM, golpes'),
                                  ('OCT– / OCT+', 'Página anterior o siguiente'),
                                  ('SEQ otra vez', 'Pasa a la sección siguiente'),
                                  ('mantener SEQ', 'Abre el arreglo del tema'),
                              ]))

# 3 Arreglo -----------------------------------------------------------------
k = 'arreglo'
c = C[k][0]
N = {'A': 'Intro', 'B': 'Estrofa', 'C': 'Estribillo', 'D': 'Puente'}
plan = [('A', 1, '10011'), ('B', 2, '11111'), ('C', 1, '11111'), ('B', 1, '11101'),
        ('C', 2, '11111'), ('D', 1, '01110'), ('C', 2, '11111')]
rows = []
for i, (l, r, lanes) in enumerate(plan):
    sel = i == 4
    dots = ''.join(
        f'<span style="width: 11px; height: 11px; box-sizing: border-box; border-radius: 50%; '
        + ((f'background: {INK}' if sel else f'background: {TRACK[t]}') if on == '1' else f'border: 2px solid {INK if sel else "#5A5A5A"}')
        + '"></span>' for t, on in enumerate(lanes))
    st = f'background: {c}; color: {INK}; font-weight: 800' if sel else f'color: {TXT}; font-weight: 500'
    rows.append(f'<div style="display: flex; align-items: center; gap: 10px; height: 30px; box-sizing: border-box; padding: 0 14px; border-radius: 999px; font-size: 15px; {st}">'
                f'<span style="width: 22px; font-size: 12px; font-weight: 700">{i + 1:02d}</span><span style="flex: 1">{l}  {N[l]}</span>'
                f'<span style="width: 30px">×{r}</span><span style="display: flex; gap: 4px">{dots}</span></div>')
screen = '\n'.join([
    head(k, 'Arreglo', 'up', ['7/16 bloques', '72 comp · 3:08']),
    *rows,
    f'<div style="height: 30px; box-sizing: border-box; padding: 0 14px; display: flex; align-items: center; font-size: 13px; font-weight: 700; color: {DIM}">+  OCT+ agrega un bloque</div>',
    hints([('K1', 'Bloque'), ('K2', 'Sección'), ('K3', 'Repetir'), ('K4', 'Pistas')]),
])
write('Arreglo.dc.html', page('Pantalla Arreglo', 'PANTALLA 3 · MANTENER SEQ', 'Arreglo',
                              'El tema como lista de bloques. Los 5 puntos son las pistas: lleno suena, anillo está callada.', k, screen, [
                                  ('K1', 'Se mueve entre bloques'),
                                  ('K2 / K3', 'Qué sección suena y cuántas veces'),
                                  ('K4 + teclas negras', 'Calla o suelta pistas en ese bloque'),
                                  ('OCT+', 'Inserta un bloque (copia del elegido)'),
                                  ('OCT–', 'Borra el bloque, con confirmación'),
                                  ('PLAY', 'Toca desde el bloque elegido'),
                              ]))

# 4 Grabar ------------------------------------------------------------------
k = 'grabar'
c = C[k][0]
W = 400
clips = {0: [(0, 400)], 1: [(0, 190), (206, 400)], 2: [(0, 165)], 3: [(0, 400)], 4: [(100, 300)]}
lanes = []
for t in range(5):
    sel = t == 2
    blocks = ''.join(
        f'<span style="position: absolute; left: {a}px; width: {b - a}px; top: 4px; height: 4px; '
        + (f'background: {TRACK[t]}' if not sel else f'background: {c}') + '"></span>' for a, b in clips[t])
    lanes.append(f'<div style="display: flex; align-items: center; gap: 8px; height: 14px">'
                 f'<span style="width: 16px; font-size: 11px; font-weight: 800; color: {"#FFFFFF" if sel else DIM}">P{t + 1}</span>'
                 f'<span style="position: relative; width: {W}px; height: 12px">{blocks}</span></div>')
black = {1, 3, 6, 8}
keys = ''.join(
    f'<span style="display: block; width: 10px; height: 14px; background: {"#3A3A3A" if r in black else "#E6E6E6"}"></span>' for r in range(10))
notes = [(6, 0, 46), (5, 50, 46), (4, 100, 90), (2, 200, 46), (3, 250, 30), (1, 290, 60)]
nd = ''.join(
    f'<span style="position: absolute; left: {24 + s}px; top: {r * 17 + 1}px; width: {ln}px; height: 12px; border-radius: 2px; background: {c}"></span>'
    for r, s, ln in notes)
grid = ''.join(
    (f'<span style="position: absolute; left: {24 + x}px; top: 0; height: 170px; width: 1px; background: #2E2E2E"></span>' if x % 100 == 0 else
     f'<span style="position: absolute; left: {24 + x}px; top: 0; height: 5px; width: 1px; background: #4A4A4A"></span>'
     f'<span style="position: absolute; left: {24 + x}px; top: 165px; height: 5px; width: 1px; background: #4A4A4A"></span>')
    for x in range(0, 400, 25))
playhead = '<span style="position: absolute; left: 330px; top: -2px; height: 174px; width: 3px; border-radius: 2px; background: #FFFFFF"></span>'
roll = (f'<div style="position: relative; height: 170px; margin-top: 4px">{grid}'
        f'<span style="position: absolute; left: 0; top: 0; width: 16px; display: flex; flex-direction: column; gap: 3px">{keys}</span>{nd}{playhead}</div>')
vel = [(0, 30), (50, 22), (100, 40), (200, 28), (250, 18), (290, 44)]
vbars = ''.join(
    f'<span style="position: absolute; left: {24 + s + 4}px; bottom: 0; width: 2px; height: {h}px; background: {"#FFFFFF" if i == 5 else "#5A5A5A"}"></span>'
    f'<span style="position: absolute; left: {24 + s + 1}px; bottom: {h - 4}px; width: 8px; height: 8px; border-radius: 50%; background: {"#FFFFFF" if i == 5 else "#5A5A5A"}"></span>'
    for i, (s, h) in enumerate(vel))
velrow = (f'<div style="position: relative; height: 50px; border-top: 1px solid #2E2E2E; padding-top: 4px">'
          f'<span style="position: absolute; left: 0; bottom: 2px; font-size: 10px; font-weight: 800; color: {DIM}">VEL</span>{vbars}</div>')
screen = '\n'.join([
    head(k, 'Grabando', 'rec', ['P3 · SAMPLE', 'Compás 29 · 1/16']),
    '<div style="display: flex; flex-direction: column; gap: 4px">' + ''.join(lanes) + '</div>',
    roll, velrow,
])
write('Grabar.dc.html', page('Pantalla Grabar', 'PANTALLA 4 · REC', 'Grabar',
                             'Arriba, las 5 pistas del tema; abajo, el piano roll de la pista que estás grabando y la fuerza de cada nota.', k, screen, [
                                 ('REC', 'Empieza o para la toma (cuenta 1 compás)'),
                                 ('ALGORITHM', 'Elige la pista que se graba'),
                                 ('Teclas', 'Tocás y queda grabado'),
                                 ('K1 / K2', 'Cuantizar y zoom'),
                                 ('K3', 'Fuerza de la nota elegida'),
                                 ('mantener REC', 'Deshace la última toma'),
                             ]))

# 5 Instrumento -------------------------------------------------------------
k = 'instrumento'
c = C[k][0]
tiles = [('Sinte', 'ANALOG', '#F77A0A'), ('FM', 'FM6', '#CC66E6'), ('Batería', 'DRUM', '#FF3B2F'),
         ('Sampler', 'SAMPLE', '#00E05A'), ('Textura', 'GRAIN', '#82C4F0'), ('Físico', 'PHYS', '#EC8499')]
th = []
for i, (n, e, col) in enumerate(tiles):
    sel = i == 1
    st = f'background: {col}; color: {INK}' if sel else f'color: {TXT}'
    th.append(f'<div style="height: 48px; box-sizing: border-box; border-radius: 999px; padding: 0 16px; display: flex; align-items: center; gap: 12px; {st}">'
              f'<span style="width: 12px; height: 12px; border-radius: 50%; background: {INK if sel else col}"></span>'
              f'<span style="display: flex; flex-direction: column"><span style="font-size: 19px; font-weight: 800">{n}</span>'
              f'<span style="font-size: 11px; font-weight: 700; color: {INK if sel else DIM}">{e}</span></span></div>')
screen = '\n'.join([
    head(k, 'Instrumento', 'wave', ['Pista P2', 'Página 1/2']),
    f'<div style="display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 10px">{"".join(th)}</div>',
    hints([('K1', 'Elegir'), ('TECLAS', 'Probar'), ('EDIT', 'Listo'), ('HOME', 'Volver')]),
])
write('Instrumento.dc.html', page('Pantalla Instrumento', 'SONIDO · MANTENER EDIT', 'Instrumento',
                                  'Lista para elegir el tipo de instrumento de cada pista. La página 2 trae VOICE, LOFI, NOISE, SLICE, WHEEL y PHASE.', k, screen, [
                                      ('mantener EDIT', 'Abre los instrumentos de la pista elegida'),
                                      ('K1', 'Recorre la lista'),
                                      ('Teclas', 'Prueban el sonido antes de elegirlo'),
                                      ('OCT– / OCT+', 'Página anterior o siguiente'),
                                      ('EDIT', 'Confirma y abre su Motor'),
                                      ('HOME', 'Vuelve sin cambiar nada'),
                                  ]))

# 6 Guardar -----------------------------------------------------------------
k = 'guardar'
c = C[k][0]
screen = '\n'.join([
    head(k, 'Guardar tema', 'down', ['Nombre y lugar', 'Memoria OK']),
    f'<div style="display: flex; align-items: center; height: 46px; box-sizing: border-box; padding: 0 18px; border-bottom: 2px solid {c}; font-size: 22px; font-weight: 800; color: #FFFFFF">Boceto 0<span style="margin-left: 1px; padding: 0 3px; border-radius: 4px; background: {c}; color: {INK}">1</span></div>',
    row('1  Boceto 01', '72 comp', True, k),
    row('2  Riff stoner', '48 comp', False, k),
    row('3  —', 'vacío', False, k),
    row('4  —', 'vacío', False, k),
    f'<div style="display: flex; align-items: center; gap: 10px; margin-top: 4px">{icon("check", c, 22)}'
    f'<span style="font-size: 15px; font-weight: 800; color: {c}">Guardado y verificado</span></div>',
    hints([('K1', 'Lugar'), ('K2', 'Nombre'), ('OCT+', 'Guardar'), ('OCT–', 'Salir')]),
])
write('Guardar.dc.html', page('Pantalla Guardar', 'PANTALLA 6 · SAVE', 'Guardar',
                              'Un solo guardado para todo el tema. Después de escribir, el aparato lo relee y confirma que quedó.', k, screen, [
                                  ('K1', 'Elige el lugar'),
                                  ('K2 + teclas', 'Cambia la letra marcada del nombre'),
                                  ('OCT+', 'Guarda (si está ocupado, pide confirmar)'),
                                  ('OCT–', 'Cancela y vuelve'),
                                  ('mantener SAVE', 'Deshace la última carga'),
                                  ('Si falla', 'Lo avisa y no se pierde lo que tenías'),
                              ]))

# 7 Colores -----------------------------------------------------------------
k = 'colores'
c = C[k][0]
items = [('Tema', 'tema'), ('Sección y notas', 'seccion'), ('Arreglo', 'arreglo'), ('Grabar', 'grabar'),
         ('Sonido', 'instrumento'), ('Mezcla y efectos', 'mezcla'), ('Guardar', 'guardar'), ('Sistema', 'colores')]
rows = []
for i, (lbl, key) in enumerate(items):
    col, name = C[key]
    sel = i == 4
    st = f'background: {c}; color: {INK}; font-weight: 800' if sel else f'color: {TXT}; font-weight: 500'
    val = f'◀ {name} ▶' if sel else name
    rows.append(f'<div style="display: flex; align-items: center; gap: 10px; height: 30px; box-sizing: border-box; padding: 0 6px 0 16px; border-radius: 999px; font-size: 15px; {st}">'
                f'<span style="flex: 1; white-space: nowrap">{lbl}</span><span style="font-size: 12px; font-weight: 700; white-space: nowrap">{val}</span>'
                f'<span style="width: 16px; height: 16px; border-radius: 50%; background: {col}; box-shadow: {"0 0 0 2px " + INK if sel else "none"}; margin-right: 8px"></span></div>')
sw = ''.join(f'<span style="width: 20px; height: 20px; box-sizing: border-box; border-radius: 50%; {"background: " + col if j != 2 else "border: 3px solid " + col}"></span>'
             for j, col in enumerate(['#F77A0A', '#EC8499', '#4F8BFF', '#FF3B2F', '#CC66E6', '#00E05A', '#E8C22E', '#82C4F0']))
screen = '\n'.join([
    head(k, 'Colores', 'ring', ['GLBL', 'Brillo 80%']),
    *rows,
    hints([('K1', 'Familia'), ('K2', 'Color'), ('K3', 'Brillo'), ('GLBL', 'Listo')]),
])
write('Colores.dc.html', page('Pantalla Colores', 'SISTEMA · MANTENER GLBL', 'Colores',
                              'Cada familia de pantallas tiene su color para que sepas dónde estás. Acá elegís el de cada una, entre 8.', k, screen, [
                                  ('mantener GLBL', 'Abre esta pantalla desde cualquier lado'),
                                  ('K1', 'Elige la familia de pantallas'),
                                  ('K2', 'Cambia su color (el anillo marca el actual)'),
                                  ('K3', 'Brillo general de la pantalla'),
                                  ('GLBL', 'Guarda y vuelve adonde estabas'),
                                  ('OCT–', 'Descarta los cambios'),
                              ]))
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'gen2.py')).read())
print('ok')
