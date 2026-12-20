#!/usr/bin/env python3
"""Bebux v2, all screens (Spanish build): flat colour cards, black ink, selector B (fixed centre, list slides,
clamped at the ends), selected row larger and brighter / bolder, the rest fading with distance.
Sound and effect terms stay in English in both language builds. Drawn at 2x the FM-1's 240x240."""
import math
import os
import gen3 as g

OUT = g.OUT
K = '#000000'
GRAYS = [255, 166, 122, 86, 60]
INK_A = [1, 0.62, 0.46, 0.34, 0.24]


def clamp_scroll(sel, n, slots):
    return max(0, min(n - slots, sel - slots // 2))


def listb(items, sel, slots=5, pitch=53, mode='dark', lsize=(40, 46), vsize=(24, 28), pad='16px 26px 0', extra=None):
    """items: (label, value); resting state of selector B"""
    n = len(items)
    sc = clamp_scroll(sel, n, slots) if n > slots else 0
    out = []
    for i, (lab, val) in enumerate(items):
        pos = i - sc
        if pos < 0 or pos >= slots:
            continue
        d = abs(i - sel)
        if mode == 'dark':
            gr = GRAYS[min(d, 4)]
            col = f'rgb({gr},{gr},{gr})'
        else:
            col = f'rgba(0,0,0,{INK_A[min(d, 4)]})'
        on = d == 0
        w_on = 400 if mode == 'dark' else 700
        w_off = 300 if mode == 'dark' else 400
        ex = extra(i) if extra else ''
        out.append(
            f'<div style="position: absolute; left: 0; right: 0; top: {pos * pitch}px; height: {pitch}px; display: flex; align-items: center; '
            f'justify-content: space-between; gap: 12px; color: {col}">'
            f'<span style="display: flex; align-items: center; gap: 12px; min-width: 0">{ex}'
            f'<span style="font-size: {lsize[1] if on else lsize[0]}px; font-weight: {w_on if on else w_off}; letter-spacing: -0.02em; white-space: nowrap">{lab}</span></span>'
            f'<span style="font-size: {vsize[1] if on else vsize[0]}px; font-weight: {600 if (on and mode != "dark") else 400}; white-space: nowrap">{val}</span></div>')
    return f'<div style="position: relative; height: {slots * pitch}px; margin: {pad}; overflow: hidden">{"".join(out)}</div>'


def hints(left, right):
    return (f'<div style="position: absolute; left: 26px; right: 26px; bottom: 12px; display: flex; justify-content: space-between; '
            f'font-size: 20px; font-weight: 600; color: #A6A6A6"><span>{left}</span><span>{right}</span></div>')


def head_card(fam, l1, r1, l2='', r2='', h=108, extra=''):
    rows = [g.row(l1, r1)]
    if l2 or r2:
        rows.append(g.row(l2, r2))
    if extra:
        rows.append(extra)
    return g.card(fam, '\n'.join(rows), h=h, pad='14px 20px')


def big(text, size=100):
    return f'<span style="font-size: {size}px; font-weight: 300; line-height: 0.9; letter-spacing: -0.04em">{text}</span>'


def plot(points, w=424, h=110, extra=''):
    pts = ' '.join(f'{x},{y}' for x, y in points)
    return (f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}" aria-hidden="true" style="display: block">'
            f'<line x1="0" y1="{h - 1}" x2="{w}" y2="{h - 1}" stroke="rgba(0,0,0,0.35)" stroke-width="2"></line>'
            f'<polyline points="{pts}" fill="none" stroke="#000" stroke-width="3" stroke-linejoin="round"></polyline>{extra}</svg>')


def ink_rows(items, sel, size=(24, 28), h=40):
    """rows on a colour card with the selector style: selected larger and bold, the rest fading"""
    out = []
    for i, (a, b) in enumerate(items):
        d = abs(i - sel)
        on = d == 0
        out.append(f'<div style="display: flex; align-items: center; justify-content: space-between; height: {h}px; color: rgba(0,0,0,{INK_A[min(d, 4)]})">'
                   f'<span style="font-size: {size[1] if on else size[0]}px; font-weight: {700 if on else 400}; white-space: nowrap">{a}</span>'
                   f'<span style="font-size: {size[1] if on else size[0]}px; font-weight: {700 if on else 400}; white-space: nowrap">{b}</span></div>')
    return f'<div style="display: flex; flex-direction: column">{"".join(out)}</div>'


SCREENS = []


def add(fname, fam, label, h1, desc, screen, notes, group):
    g.write(fname, g.page(f'{h1} v2', label, h1, desc, fam, screen, notes))
    SCREENS.append((fname, h1, group))


ST = g.status

# ============================== CANCIÓN =======================================
# Tema
secs = [('A  Intro', 4), ('B  Estrofa', 8), ('C  Estribillo', 8), ('D  Puente', 4)]
sel = 1
left = ''
for i, (n, b) in enumerate(secs):
    d = abs(i - sel)
    on = d == 0
    left += (f'<div style="display: flex; flex-direction: column; gap: 6px; opacity: {INK_A[min(d, 4)]}">'
             + g.row(g.t(n, 28 if on else 24, 700 if on else 400), g.t(str(b), 28 if on else 24, 700 if on else 400))
             + g.bar(b / 8 * 100, K, thick=6 if on else 4) + '</div>')
blocks = [('A', 4), ('B', 8), ('B', 8), ('C', 8), ('B', 8), ('C', 8), ('C', 8), ('D', 4), ('C', 8), ('C', 8)]
seg = ''.join(
    f'<span style="flex: {b} 1 0px; display: flex; flex-direction: column; gap: 4px; align-items: center">'
    f'<span style="font-size: 20px; font-weight: {700 if i == 4 else 500}">{l}</span>'
    f'<span style="align-self: stretch; height: {6 if i <= 4 else 2}px; margin-top: {0 if i <= 4 else 2}px; background: {K}"></span></span>'
    for i, (l, b) in enumerate(blocks))
inner = '\n'.join([
    g.row(g.pill('Boceto 01'), g.t('LUGAR 1', 20)),
    f'<div style="display: grid; grid-template-columns: 210px 1fr; gap: 16px; height: 186px">'
    f'<div style="display: flex; flex-direction: column; justify-content: space-between">{left}</div>'
    f'<div style="display: flex; flex-direction: column; align-items: flex-end; justify-content: center">{big("92", 116)}{g.t("BPM · 4/4", 24, 500)}</div></div>',
    g.row(g.t('ARREGLO', 20), g.t('29 / 72 · 1:15', 20)),
    f'<div style="display: flex; gap: 3px; margin-top: -6px">{seg}</div>',
    g.knobs([('SECCIÓN', 'B', 40), ('COMPÁS', '29', 40), ('VOLUMEN', '80', 80), ('SWING', '54%', 54)]),
])
add('V2-Tema.dc.html', 'tema', 'CANCIÓN · HOME', 'Tema', 'El tema de un vistazo: las 4 secciones, el tempo y el arreglo con la posición.',
    ST('TEMA') + g.card('tema', inner), ['K1 elige la sección: crece y pasa a negrita; las otras se aclaran según la distancia.',
                                          'SEQ edita la sección elegida; HOME + OP1 abre el arreglo.'], 'Canción')

# Sección
pats = [('1', 'ANALOG', '1000001010000010'), ('2', 'FM6', '1000000010000000'), ('3', 'SAMPLE', '0010010000100100'),
        ('4', 'DRUM', '1010101110101010'), ('5', 'GRAIN', '1000000000001000')]
tr = []
sel = 1
for i, (n, eng, p) in enumerate(pats):
    d = abs(i - sel)
    on = d == 0
    lines = ''.join(
        f'<span style="width: {4 if j == 6 else 2}px; height: {32 if ch == "1" else 8}px; background: {K}"></span>'
        for j, ch in enumerate(p))
    tr.append(f'<div style="display: flex; align-items: flex-end; gap: 12px; height: 42px; opacity: {INK_A[min(d, 4)]}">'
              f'<span style="width: 34px; text-align: center; align-self: center; font-size: {30 if on else 24}px; font-weight: {700 if on else 400}">{n}</span>'
              f'<span style="width: 96px; align-self: center; font-size: {22 if on else 20}px; font-weight: {700 if on else 500}">{eng}</span>'
              f'<span style="flex: 1; display: flex; justify-content: space-between; align-items: flex-end; height: 32px">{lines}</span></div>')
inner = '\n'.join([
    g.row(g.pill('B · Estrofa'), g.toggle(['1', '2', '3', '4'], 1, K, g.FAM['seccion'][0])),
    f'<div style="display: flex; flex-direction: column; gap: 6px; margin-top: 2px">{"".join(tr)}</div>',
    g.knobs([('PISTA', '2', 40), ('LARGO', '8 c', 50), ('PASO', '1/16', 60), ('SWING', '54%', 54)]),
])
add('V2-Seccion.dc.html', 'seccion', 'CANCIÓN · SEQ', 'Sección', 'Las 5 pistas como líneas: alta es nota, corta es paso vacío.',
    ST('SECCIÓN') + g.card('seccion', inner), ['K1 / ALGORITHM eligen la pista con el mismo selector: crece, negrita, las demás se aclaran.',
                                                'OCT– / OCT+ cambian la página de 16 pasos.'], 'Canción')

# Arreglo
N = {'A': 'Intro', 'B': 'Estrofa', 'C': 'Estribillo', 'D': 'Puente'}
L = {'A': 4, 'B': 8, 'C': 8, 'D': 4}
plan = [('A', 1), ('B', 2), ('C', 1), ('B', 1), ('C', 2), ('D', 1), ('C', 2)]
sel, slots = 4, 5
sc = clamp_scroll(sel, len(plan), slots)
rws = []
for i, (l, r) in enumerate(plan):
    if not sc <= i < sc + slots:
        continue
    d = abs(i - sel)
    on = d == 0
    rws.append(f'<div style="display: flex; align-items: center; gap: 10px; height: 34px; opacity: {INK_A[min(d, 4)]}">'
               f'{g.t(f"{i + 1:02d}", 20, 500)}{g.t(l + "  " + N[l], 28 if on else 24, 700 if on else 400, "width: 168px")}'
               f'<span style="flex: 1"><span style="display: block; height: {12 if on else 8}px; width: {L[l] * r * 10}px; background: {K}"></span></span>'
               f'{g.t("×" + str(r), 28 if on else 24, 700 if on else 400)}</div>')
inner = '\n'.join([
    g.row(g.pill('Arreglo'), g.t('7 / 16 BLOQUES', 20)),
    g.row(big('3:08', 80), f'<span style="display: flex; flex-direction: column; align-items: flex-end">{g.t("72", 46, 400)}{g.t("COMPASES", 20)}</span>'),
    f'<div style="display: flex; flex-direction: column; gap: 2px">{"".join(rws)}</div>',
    g.knobs([('BLOQUE', '05', 60), ('SECCIÓN', 'C', 75), ('REPETIR', '×2', 50), ('PISTAS', '5', 100)]),
])
add('V2-Arreglo.dc.html', 'arreglo', 'CANCIÓN · HOME + OP1', 'Arreglo', 'El largo total y los bloques como barras proporcionales.',
    ST('ARREGLO') + g.card('arreglo', inner), ['K1 recorre los bloques con el selector fijo en el centro; la lista se desliza.',
                                                'OCT+ inserta un bloque, OCT– lo borra con confirmación.'], 'Canción')

# Grabar (piano roll on an orange card)
lanes = []
clips = {0: [(0, 1)], 1: [(0, .47), (.52, 1)], 2: [(0, .41)], 3: [(0, 1)], 4: [(.25, .75)]}
for tnum in range(5):
    on = tnum == 2
    segs = ''.join(f'<span style="position: absolute; left: {a * 100:.0f}%; width: {(b - a) * 100:.0f}%; top: {3 if on else 4}px; height: {6 if on else 3}px; background: {K}"></span>' for a, b in clips[tnum])
    lanes.append(f'<div style="display: flex; align-items: center; gap: 10px; height: 13px; opacity: {1 if on else 0.5}">'
                 f'<span style="width: 20px; font-size: 16px; font-weight: 700">{tnum + 1}</span><span style="position: relative; flex: 1; height: 12px">{segs}</span></div>')
black = {1, 3, 6, 8}
keys = ''.join(f'<span style="display: block; width: 10px; height: 13px; background: {"#000" if r in black else "rgba(0,0,0,0.25)"}"></span>' for r in range(10))
notes = [(6, 0, 46), (5, 50, 46), (4, 100, 90), (2, 200, 46), (3, 250, 30), (1, 290, 60)]
nd = ''.join(f'<span style="position: absolute; left: {22 + s}px; top: {r * 15 + 2}px; width: {ln}px; height: 11px; background: {K}"></span>' for r, s, ln in notes)
ticks = ''.join(
    (f'<span style="position: absolute; left: {22 + x}px; top: 0; height: 150px; width: 1px; background: rgba(0,0,0,0.35)"></span>' if x % 100 == 0 else
     f'<span style="position: absolute; left: {22 + x}px; top: 0; height: 5px; width: 1px; background: rgba(0,0,0,0.5)"></span>')
    for x in range(0, 400, 25))
roll = (f'<div style="position: relative; height: 150px">{ticks}<span style="position: absolute; left: 0; top: 0; display: flex; flex-direction: column; gap: 2px">{keys}</span>'
        f'{nd}<span style="position: absolute; left: 352px; top: -4px; height: 158px; width: 3px; background: #FFFFFF"></span></div>')
inner = '\n'.join([
    g.row(g.pill('● Grabando'), g.t('P3 · SAMPLE', 20)),
    f'<div style="display: flex; flex-direction: column; gap: 3px">{"".join(lanes)}</div>',
    roll,
    g.knobs([('CUANT.', '1/16', 60), ('ZOOM', '4 c', 40), ('VELOCITY', '96', 75), ('PISTA', '3', 60)]),
])
add('V2-Grabar.dc.html', 'grabar', 'CANCIÓN · REC', 'Grabar', 'Las 5 pistas arriba y el piano roll de la que grabás, en tinta negra.',
    ST('GRABAR', 'P3', '● 29.1') + g.card('grabar', inner), ['REC empieza o para la toma (cuenta 1 compás); mantener REC la deshace.',
                                                               'Se redibuja solo la franja de la línea de reproducción.'], 'Canción')

# Guardar
name = (f'<span style="font-size: 34px; font-weight: 400">Boceto 0<span style="border-bottom: 3px solid #000">1</span></span>')
hdr = head_card('guardar', g.pill('Guardar tema'), g.t('MEMORIA OK', 20), name, g.t('K2 NOMBRE', 20))
lst = listb([('Lugar 1', 'Boceto 01'), ('Lugar 2', 'Riff stoner'), ('Lugar 3', 'vacío'), ('Lugar 4', 'vacío')], 0, slots=4)
add('V2-Guardar.dc.html', 'guardar', 'CANCIÓN · SAVE', 'Guardar', 'Un solo guardado para todo el tema; después lo relee y confirma.',
    ST('GUARDAR', 'P2', '■ 1.1') + hdr + lst + hints('✓ VERIFICADO', 'OCT+ GUARDAR'),
    ['K1 elige el lugar; K2 y las teclas cambian el nombre.', 'Si el lugar está ocupado, pide confirmar.'], 'Canción')

# Capas: loop overdubs, each with its own sound (after h1's LAYERS)
hdr = head_card('grabar', g.pill('Capas'), g.t('HOME + OP2', 20), g.t('Loop · 4 compases', 30, 400), g.t('5 / 16 CAPAS', 20))
lst = listb([('1  Batería', 'BONK'), ('2  Bajo', 'LAVA'), ('3  Acordes', 'COZY'), ('4  Melodía', 'KOI'), ('5  Ruido', 'MUTE')], 2, slots=5)
add('V2-Capas.dc.html', 'grabar', 'CANCIÓN · HOME + OP2', 'Capas', 'Cada pasada de REC sobre el loop queda como capa, con su propio sonido.',
    ST('CAPAS', 'P3', '▶ 3.2') + hdr + lst + hints('BLANCAS MUTE', 'MANT = SOLO'),
    ['Una tecla blanca por capa: tocarla la mutea, mantenerla la deja sola.', 'Mantener OCT– borra la capa elegida; OCT+ la pasa a una pista.'], 'Canción')

# Atajos: what shows while HOME is held. The black keys come in groups of 3 · 2 · 3 · 2 · 1, one group per family.
SC = [[('OP1', 'Arreglo', 'arreglo'), ('OP2', 'Capas', 'grabar'), ('OP3', 'Automatización', 'grabar')],
      [('OP4', 'Instrumento', 'sonido'), ('OP5', 'Pedales', 'sonido')],
      [('OP6', 'Performance', 'mezcla'), ('7.ª', 'Escenario', 'mezcla'), ('8.ª', 'Mezcla', 'mezcla')],
      [('MONO', 'Ajustes', 'sistema'), ('POLY', 'Colores', 'sistema')],
      [('ÚLTIMA', 'Pánico', None)]]
def kdot(fam, sz):
    return (f'<span style="width: {sz}px; height: {sz}px; border-radius: 50%; flex: none; box-sizing: border-box; '
            + (f'background: {g.FAM[fam][0]}' if fam else 'border: 2px solid #FFFFFF') + '"></span>')
strip = '<span style="width: 18px"></span>'.join(
    '<span style="display: flex; gap: 6px">' + ''.join(
        f'<span style="width: 28px; height: 30px; border-radius: 8px; box-sizing: border-box; '
        + (f'background: {g.FAM[f][0]}' if f else 'border: 2px solid #FFFFFF') + '"></span>' for _, _, f in grp) + '</span>'
    for grp in SC)
rows = '<span style="height: 8px"></span>'.join(
    ''.join(f'<div style="display: flex; align-items: center; gap: 14px; height: 30px">{kdot(f, 14)}'
            f'{g.t(k, 18, 600, "width: 76px; color: #8A8A8A")}{g.t(n, 24, 400, "color: #FFFFFF")}</div>' for k, n, f in grp)
    for grp in SC)
scr = (ST('ATAJOS', 'P2', '▶ 29.3') + f'<div style="padding: 14px 26px 0; display: flex; flex-direction: column; gap: 14px">'
       f'<div style="display: flex; justify-content: center">{strip}</div><div style="display: flex; flex-direction: column">{rows}</div></div>')
add('V2-Atajos.dc.html', 'tema', 'CANCIÓN · MANTENER HOME', 'Atajos', 'Con HOME apretado, cada tecla negra abre una pantalla. Los grupos de teclas son las familias.',
    scr, ['Tocar HOME y soltar: Tema. Mantenerlo 0,4 s muestra este mapa; HOME + negra abre la pantalla al instante, sin tocar nota.',
          'Si el mapa ya apareció y soltás HOME sin tocar una negra, volvés a donde estabas (no va a Tema).'], 'Canción')

# ============================== NOTAS ==========================================
notes12 = ['Do', 'Do#', 'Re', 'Re#', 'Mi', 'Fa', 'Fa#', 'Sol', 'Sol#', 'La', 'La#', 'Si']
dor = {0, 2, 3, 5, 7, 9, 10}
nh = ''.join(
    f'<span style="display: flex; flex-direction: column; align-items: center; gap: 6px; font-size: 16px; font-weight: {700 if i in dor else 400}; color: rgba(0,0,0,{1 if i in dor else 0.45})">{n}'
    f'<span style="width: 10px; height: 10px; box-sizing: border-box; border-radius: 50%; {"background: #000" if i in dor else "border: 2px solid rgba(0,0,0,0.45)"}"></span></span>'
    for i, n in enumerate(notes12))
hdr = head_card('seccion', g.pill('Escala'), g.t('TÓNICA DO', 20), h=150, extra=f'<div style="display: flex; justify-content: space-between; margin-top: 6px">{nh}</div>')
lst = listb([('Tónica', 'Do'), ('Escala', 'Dórica'), ('Acordes', 'Séptimas'), ('Fuera de escala', 'Ocultar'), ('Para', 'Todas')], 1, slots=4)
add('V2-Escala.dc.html', 'seccion', 'NOTAS · SCL', 'Escala y acordes', 'Las teclas tocan solo notas de la escala, o acordes con un dedo.',
    ST('ESCALA') + hdr + lst + hints('K1 ELEGIR', 'MANT SCL + TECLA = TÓNICA'),
    ['Escalas: mayor, menor, dórica, lidia, blues…', 'Acordes: tríadas, séptimas o apagado.'], 'Notas')

stairs = ''.join(
    f'<span style="position: absolute; left: {i * 26}px; top: {y}px; width: 16px; height: 16px; border-radius: 50%; background: #000; opacity: {1 if i == 5 else 0.85 if i < 5 else 0.3}"></span>'
    for i, y in enumerate([42, 28, 14, 0, 14, 28, 42, 28, 14, 0, 14, 28, 42, 28, 14, 0]))
hdr = head_card('seccion', g.pill('Arpegio'), g.toggle(['ON', 'OFF'], 0, K, g.FAM['seccion'][0]), h=150,
                extra=f'<div style="position: relative; height: 60px; margin-top: 4px">{stairs}</div>')
lst = listb([('Modo', 'Arriba y abajo'), ('Rate', '1/16'), ('Octavas', '2'), ('Gate', '60%'), ('Hold', 'Sí')], 0, slots=4, vsize=(24, 28))
add('V2-Arpegio.dc.html', 'seccion', 'NOTAS · ARP', 'Arpegiador', 'Convierte un acorde en una secuencia; el botón ARP titila con el pulso.',
    ST('ARPEGIO') + hdr + lst + hints('ARP ON / OFF', 'MANT ARP HOLD'),
    ['Modos: arriba, abajo, ambos, al azar, como tocaste.', 'REC graba lo que toca el arpegio.'], 'Notas')

auto = [(6 + i * 27, y) for i, y in enumerate([84, 76, 66, 52, 38, 28, 26, 33, 48, 60, 66, 56, 42, 28, 18, 16])]
adots = ''.join(f'<circle cx="{x}" cy="{y}" r="{6 if i == 6 else 4}" fill="#000"></circle>' for i, (x, y) in enumerate(auto))
inner = '\n'.join([
    g.row(g.pill('Automatización'), g.t('P1 · SECCIÓN B', 20)),
    plot(auto, 424, 96, adots),
    ink_rows([('Cutoff', '11'), ('Resonance', '4'), ('Delay send', '2')], 0, h=38),
    g.knobs([('PARÁM.', 'Cut', 30), ('PASO', '7', 44), ('VALOR', '62', 62), ('SUAVIZAR', '20%', 20)]),
])
add('V2-Automatizacion.dc.html', 'grabar', 'NOTAS · HOME + OP3 (O GRABAR → OCT+)', 'Automatización', 'Los movimientos de perilla grabados, paso por paso.',
    ST('AUTOMATIZACIÓN', 'P1', '▶ 29.3') + g.card('grabar', inner),
    ['REC + girar una perilla graba el movimiento.', 'Mantener OCT– borra la automatización elegida.'], 'Notas')

# Paso: one step up close (after Felucca's acid steps, probability and conditions)
steps = '1010001110100010'
sel = 6
sdots = ''.join(
    f'<span style="display: flex; flex-direction: column; align-items: center; gap: 6px; width: 20px">'
    f'<span style="width: {22 if i == sel else 14}px; height: {22 if i == sel else 14}px; border-radius: 50%; box-sizing: border-box; '
    + (f'border: 3px solid {K}' if i == sel else (f'background: {K}' if ch == '1' else f'border: 2px solid {K}; opacity: 0.4')) + '"></span>'
    f'<span style="font-size: 16px; font-weight: {700 if i == sel else 400}; opacity: {1 if i == sel else 0.5}">{i + 1}</span></span>'
    for i, ch in enumerate(steps))
flags = f'<div style="display: flex; flex-direction: column; gap: 10px; align-items: flex-end">{g.pill("ACCENT", K, 20, 600, K)}{g.pill("SLIDE", K, 20, 600)}{g.pill("TIE", K, 20, 600)}</div>'
inner = '\n'.join([
    g.row(g.pill('Paso 7'), g.toggle(['NOTA', 'AZAR', 'COND'], 0, K, g.FAM['seccion'][0])),
    f'<div style="display: flex; justify-content: space-between; align-items: flex-start; height: 48px; margin-top: 2px">{sdots}</div>',
    f'<div style="display: flex; justify-content: space-between; align-items: center; height: 196px">'
    f'<div style="display: flex; flex-direction: column">{big("D3", 128)}{g.t("P1 · ANALOG · RATCH ×2", 20, 500)}</div>{flags}</div>',
    g.knobs([('NOTE', 'D3', 50), ('VELOCITY', '96', 76), ('CHANCE', '75%', 75), ('RATCH', '×2', 25)]),
])
add('V2-Paso.dc.html', 'seccion', 'NOTAS · SEQ + TECLA DEL PASO', 'Paso', 'Un paso de cerca: nota, accent, slide, tie, chance y ratchet.',
    ST('PASO', 'P1') + g.card('seccion', inner),
    ['AZAR: chance por paso. COND: toca 1:2, 3:4… o solo en FILL (tecla G5 en Performance).', 'OCT+ marca accent; OCT– slide.'], 'Notas')

# ============================== SONIDO =========================================
hdr = head_card('sonido', g.pill('Instrumento'), g.toggle(['CIRCUITOS', 'PEDALES'], 0, K, g.FAM['sonido'][0]), g.t('Pista 2', 30, 400), g.t('12 CIRCUITOS', 20))
lst = listb([('Sinte', 'ANALOG'), ('FM', 'FM6'), ('Batería', 'DRUM'), ('Sampler', 'SAMPLE'), ('Textura', 'GRAIN'), ('Físico', 'PHYS'), ('Voces', 'VOICE'), ('Lo-fi', 'LOFI'), ('Ruido', 'NOISE'), ('Rebanadas', 'SLICE'), ('Rueda', 'WHEEL'), ('Fase', 'PHASE')], 1)
add('V2-Instrumento.dc.html', 'sonido', 'SONIDO · HOME + OP4', 'Instrumento', 'Primero Circuitos o Pedales; después el sonido de la pista. Las teclas lo prueban.',
    ST('INSTRUMENTO') + hdr + lst + hints('TECLAS PROBAR', 'EDIT LISTO'),
    ['OCT± cambia entre Circuitos y Pedales; K1 recorre la lista entera.', 'HOME vuelve sin cambiar nada.'], 'Sonido')

saw = [(0, 96)] + sum([[(x + 100, 12), (x + 100, 96), (x + 106, 96)] for x in range(0, 424, 106)], [])
inner = '\n'.join([
    g.row(g.pill('Circuito'), g.toggle(['OSC', 'TONE', 'MIX'], 0, K, g.FAM['sonido'][0])),
    g.row(g.t('P1 · ANALOG', 30, 400), g.t('SAW → SQUARE', 20)),
    plot(saw, 424, 100),
    g.knobs([('SHAPE', '62', 62), ('DETUNE', '12', 12), ('SUB', '40', 40), ('NOISE', '8', 8)]),
])
add('V2-Motor.dc.html', 'sonido', 'SONIDO · EDIT', 'Circuito', 'El sonido por dentro: todos sus parámetros, en páginas de 4 perillas.',
    ST('CIRCUITO', 'P1') + g.card('sonido', inner), ['EDIT recorre Circuito → Filtro → Voz; OCT± cambia de página.',
                                                  'Con FM6 o DRUM, el Circuito es el editor FM6 o el Kit.'], 'Sonido')

# Pedales: a finished instrument with 4 macro knobs (after h1's instruments, MIT)
hdr = head_card('sonido', g.pill('Pedales'), g.toggle(['1', '2', '3', '4', '5', '6', '7', '8'], 2, K, g.FAM['sonido'][0]), g.t('Pista 2', 30, 400), g.t('VARIANTE 3 · KALIMBA', 20))
lst = listb([('COZY', 'lo-fi keys'), ('ORBIT', 'space'), ('KOI', 'mallets'), ('TWANG', 'strings'), ('LAVA', 'bass'), ('TURBO', '80s'), ('PIP', 'chip')], 2, slots=3, vsize=(20, 22))
kn = f'<div style="position: absolute; left: 26px; right: 26px; bottom: 12px; color: #FFFFFF">{g.knobs([("MALLET", "64", 64), ("RIPPLE", "30", 30), ("LINGER", "72", 72), ("SINK", "18", 18)], "#FFFFFF", "rgba(255,255,255,0.3)")}</div>'
add('V2-Pedales.dc.html', 'sonido', 'SONIDO · HOME + OP5', 'Pedales', 'Instrumentos terminados: 4 perillas con nombre musical y 8 variantes. Para sonar rápido.',
    ST('PEDALES', 'P2') + hdr + lst + kn, ['K2 o OCT± eligen la variante (1–8).', 'EDIT abre el Circuito que lleva adentro, para afinarlo a fondo.'], 'Sonido')

ops = [('OP1', '×1.00', 99), ('OP2', '×2.00', 72), ('OP3', '×3.50', 58), ('OP4', '×1.00', 85), ('OP5', '×7.00', 30), ('OP6', '×0.50', 64)]
sel = 2
orow = ''.join(
    f'<div style="display: flex; align-items: center; gap: 12px; height: 30px; opacity: {INK_A[min(abs(i - sel), 4)]}">'
    f'{g.t(o, 26 if i == sel else 22, 700 if i == sel else 400, "width: 60px")}{g.t(r, 26 if i == sel else 22, 700 if i == sel else 400, "width: 84px")}'
    f'<span style="flex: 1">{g.bar(lv, K, thick=8 if i == sel else 4)}</span>{g.t(str(lv), 26 if i == sel else 22, 700 if i == sel else 400, "width: 36px; text-align: right")}</div>'
    for i, (o, r, lv) in enumerate(ops))
inner = '\n'.join([
    g.row(g.pill('FM6'), g.toggle(['OPS', 'ALG', 'ENV'], 0, K, g.FAM['sonido'][0])),
    g.row(g.t('P2 · FM6', 24, 400), g.t('ALGORITMO 5 · FEEDBACK 3', 20)),
    f'<div style="display: flex; flex-direction: column; margin-top: -4px">{orow}</div>',
    g.knobs([('RATIO', '×3.50', 40), ('LEVEL', '58', 58), ('ATTACK', '12', 12), ('DECAY', '64', 64)]),
])
add('V2-FM6.dc.html', 'sonido', 'SONIDO · EDIT CON FM6', 'Editor FM6', 'Los 6 operadores: ratio y level. Acepta bancos .syx de 32 voces.',
    ST('FM6') + g.card('sonido', inner), ['K1 elige el operador con el selector; teclas negras lo apagan.', 'PRESETS recorre las voces del banco.'], 'Sonido')

hdr = head_card('sonido', g.pill('Kit'), g.toggle(['GOLPES', 'SAMPLE', 'MIX'], 0, K, g.FAM['sonido'][0]), g.t('Kit lo-fi', 30, 400), g.t('P4 · DRUM', 20))
lst = listb([('Bombo', 'F3'), ('Caja', 'G3'), ('Aplauso', 'A3'), ('HH cerrado', 'B3'), ('HH abierto', 'C4'), ('Tom', 'D4'), ('Percusión', 'E4')], 1, slots=3)
kn = f'<div style="position: absolute; left: 26px; right: 26px; bottom: 12px; color: #FFFFFF">{g.knobs([("TUNE", "+3", 56), ("DECAY", "180", 40), ("LEVEL", "82", 82), ("TONE", "45", 45)], "#FFFFFF", "rgba(255,255,255,0.3)")}</div>'
add('V2-Kit.dc.html', 'sonido', 'SONIDO · EDIT CON DRUM', 'Kit de batería', 'Cada golpe con su tecla; tocar una tecla elige ese golpe.',
    ST('KIT', 'P4') + hdr + lst + kn, ['Las perillas sobre negro van en blanco, con el mismo orden de siempre.', 'PRESETS cambia el kit entero.'], 'Sonido')

lp = [(0, 50), (180, 50), (215, 40), (235, 20), (250, 40), (280, 76), (330, 100), (424, 106)]
inner = '\n'.join([
    g.row(g.pill('Filtro'), g.toggle(['LP', 'HP', 'BP'], 0, K, g.FAM['sonido'][0])),
    g.row(g.t('P1 · ANALOG', 30, 400), g.t('24 dB · KEY 50%', 20)),
    plot(lp, 424, 110, '<line x1="235" y1="0" x2="235" y2="110" stroke="#000" stroke-width="1" stroke-dasharray="3 4"></line>'),
    g.knobs([('CUTOFF', '1.2k', 55), ('RES', '35', 35), ('DRIVE', '20', 20), ('ENV 2', '+40', 70)]),
])
add('V2-Filtro.dc.html', 'sonido', 'SONIDO · EDIT (PÁG. 2)', 'Filtro', 'Tipo, cutoff, resonance y drive, con la curva a la vista.',
    ST('FILTRO', 'P1') + g.card('sonido', inner), ['OCT± cambia el tipo: LP, HP o BP.', 'K4: cuánto lo mueve la envolvente 2.'], 'Sonido')

hdr = head_card('sonido', g.pill('Voz'), g.t('EDIT', 20), g.t('P2 · FM6', 30, 400), g.t('POLI 6', 20))
lst = listb([('Modo', 'Poli 6'), ('Asignación', 'Rotar'), ('Legato', 'No'), ('Glide', '40 ms'), ('Detune', '8'), ('Estéreo', '30'), ('Bend', '±2')], 3)
add('V2-Voz.dc.html', 'sonido', 'SONIDO · EDIT (PÁG. 3)', 'Voz', 'Mono o poli, legato, glide y cuánto se abre en estéreo.',
    ST('VOZ') + hdr + lst + hints('K1 ELEGIR', 'K2 CAMBIAR'), ['Glide se oye en mono y legato.', 'EDIT vuelve al Circuito.'], 'Sonido')

adsr = [(0, 106), (24, 8), (110, 40), (320, 40), (424, 106)]
dd = ''.join(f'<circle cx="{x}" cy="{y}" r="5" fill="#000"></circle>' for x, y in adsr[1:4])
inner = '\n'.join([
    g.row(g.pill('Envolventes'), g.toggle(['AMP', 'ENV 2'], 0, K, g.FAM['sonido'][0])),
    g.row(g.t('P1 · ANALOG', 30, 400), g.t('ENV 2 → CUTOFF', 20)),
    plot(adsr, 424, 110, dd),
    g.knobs([('ATTACK', '4ms', 5), ('DECAY', '220', 35), ('SUSTAIN', '70', 70), ('RELEASE', '400', 45)]),
])
add('V2-Envolventes.dc.html', 'sonido', 'SONIDO · ENV', 'Envolventes', 'La de volumen y una segunda que se asigna a un destino.',
    ST('ENVOLVENTES', 'P1') + g.card('sonido', inner), ['ENV otra vez pasa a ENV 2; OCT+ elige su destino.', 'Valores en ms.'], 'Sonido')

sine = [(x, int(52 - 40 * math.sin(x / 424 * 4 * math.pi))) for x in range(0, 425, 12)]
inner = '\n'.join([
    g.row(g.pill('LFO'), g.toggle(['1', '2', 'MOD'], 0, K, g.FAM['sonido'][0])),
    g.row(g.t('P1 · ANALOG', 30, 400), g.t('→ CUTOFF · SYNC', 20)),
    plot(sine, 424, 104),
    g.knobs([('RATE', '1/8', 50), ('DEPTH', '30', 30), ('SHAPE', 'Sine', 25), ('PHASE', '0°', 0)]),
])
add('V2-LFO.dc.html', 'sonido', 'SONIDO · LFO', 'LFO y modulación', 'Dos LFO con destino propio; MOD asigna la rueda, el aftertouch y la expresión.',
    ST('LFO', 'P1') + g.card('sonido', inner), ['LFO recorre 1 → 2 → MOD.', 'Mantener K1: sincronizado al tempo o libre.'], 'Sonido')

hdr = head_card('sonido', g.pill('Presets'), g.toggle(['TODOS', 'MÍOS', '★'], 0, K, g.FAM['sonido'][0]), g.t('P2 · FM6', 30, 400), g.t('24 SONIDOS', 20))
lst = listb([('Pad nube', 'FÁB'), ('Pad nube B', 'MÍO ★'), ('Bajo goma', 'MÍO'), ('Lead vidrio', 'FÁB'), ('Campana rota', 'MÍO ★'), ('Órgano sucio', 'FÁB')], 1, vsize=(20, 22))
add('V2-Presets.dc.html', 'sonido', 'SONIDO · PERILLA PRESETS', 'Presets', 'Los sonidos de la pista y tus variantes.',
    ST('PRESETS') + hdr + lst + hints('OCT+ CARGAR', 'MANT SAVE VARIANTE'), ['SEQ marca favorito.', 'Mantener OCT– vuelve al sonido inicial.'], 'Sonido')

# ============================== MEZCLA =========================================
ch = [('1', 80, ''), ('2', 65, ''), ('3', 72, 'M'), ('4', 90, ''), ('5', 40, 'S'), ('M', 85, '')]
sel = 1
cols = ''.join(
    f'<div style="display: flex; flex-direction: column; align-items: center; gap: 6px; opacity: {INK_A[min(abs(i - sel), 4)] if i != sel else 1}">'
    f'<span style="height: 24px; font-size: 20px; font-weight: 700">{f or "&nbsp;"}</span>'
    f'<span style="position: relative; width: 12px; height: 140px">'
    f'<span style="position: absolute; left: 5px; top: 0; bottom: 0; width: 2px; background: rgba(0,0,0,0.35)"></span>'
    f'<span style="position: absolute; left: {2 if i == sel else 3}px; bottom: 0; width: {8 if i == sel else 6}px; height: {lv * 1.4:.0f}px; background: #000; opacity: {0.35 if f == "M" else 1}"></span></span>'
    f'<span style="height: 36px; display: flex; align-items: center; font-size: {30 if i == sel else 24}px; font-weight: {700 if i == sel else 400}">{n}</span></div>'
    for i, (n, lv, f) in enumerate(ch))
inner = '\n'.join([
    g.row(g.pill('Mezcla'), g.t('SALIDA −6 dB', 20)),
    f'<div style="display: grid; grid-template-columns: 150px 1fr; gap: 10px; align-items: end">'
    f'<div style="display: flex; flex-direction: column; padding-bottom: 44px">{big("65")}{g.t("PISTA 2 · LEVEL", 20)}</div>'
    f'<div style="display: grid; grid-template-columns: repeat(6, minmax(0, 1fr))">{cols}</div></div>',
    g.knobs([('PISTA', '2', 30), ('LEVEL', '65', 65), ('PAN', 'L20', 40), ('SEND', '30', 30)]),
])
add('V2-Mezcla.dc.html', 'mezcla', 'MEZCLA · GLBL · HOME + 8.ª NEGRA', 'Mezcla', 'El level de la pista elegida en grande y las 6 columnas como barras finas.',
    ST('MEZCLA') + g.card('mezcla', inner), ['Teclas negras: mute; mantener: solo.', 'GLBL recorre Mezcla → MIDI → Ajustes → Samples.'], 'Mezcla y efectos')

hdr = head_card('mezcla', g.pill('Efectos'), g.toggle(['INSERT', 'SEND', 'MASTER'], 0, K, g.FAM['mezcla'][0]), g.t('Un insert por pista', 30, 400), g.t('CPU 58%', 20))
lst = listb([('P1', 'Fuzz'), ('P2', 'Chorus'), ('P3', '—'), ('P4', 'Bitcrush'), ('P5', '—')], 0, slots=3, vsize=(30, 34))
kn = f'<div style="position: absolute; left: 26px; right: 26px; bottom: 12px; color: #FFFFFF">{g.knobs([("TYPE", "Fuzz", 30), ("AMOUNT", "55", 55), ("TONE", "40", 40), ("MIX", "100", 100)], "#FFFFFF", "rgba(255,255,255,0.3)")}</div>'
add('V2-Efectos.dc.html', 'mezcla', 'MEZCLA · FX', 'Efectos', 'Insert por pista, sends (Delay y Reverb) y master, con la CPU a la vista.',
    ST('EFECTOS') + hdr + lst + kn, ['FX recorre INSERT → SEND → MASTER.', 'EDIT abre el efecto elegido con todas sus páginas.'], 'Mezcla y efectos')

# Delay, page 1 and 2; Reverb page 1
taps = ''.join(f'<span style="position: absolute; left: {i * 52}px; bottom: 0; width: 10px; height: {int(96 * 0.72 ** i)}px; background: #000"></span>' for i in range(8))
inner = '\n'.join([
    g.row(g.pill('Delay'), g.toggle(['1', '2'], 0, K, g.FAM['mezcla'][0])),
    g.row(g.t('Send A', 30, 400), g.t('SYNC · 92 BPM', 20)),
    f'<div style="position: relative; height: 110px; border-bottom: 2px solid rgba(0,0,0,0.35)">{taps}</div>',
    g.knobs([('TIME', '1/8D', 45), ('FDBK', '45', 45), ('TONE', '60', 60), ('MIX', '30', 30)]),
])
add('V2-Delay.dc.html', 'mezcla', 'MEZCLA · FX → SEND', 'Delay · página 1', 'Un efecto con más páginas: el interruptor de arriba dice en cuál estás.',
    ST('DELAY') + g.card('mezcla', inner), ['OCT± cambia de página; el interruptor marca la actual.', 'Página 1: los cuatro parámetros principales.'], 'Mezcla y efectos')

pp = ''.join(f'<span style="position: absolute; left: {i * 52}px; {"bottom: 55px" if i % 2 == 0 else "top: 55px"}; width: 10px; height: {int(50 * 0.8 ** i)}px; background: #000"></span>' for i in range(8))
inner = '\n'.join([
    g.row(g.pill('Delay'), g.toggle(['1', '2'], 1, K, g.FAM['mezcla'][0])),
    g.row(g.t('Send A', 30, 400), g.t('L ↔ R', 20)),
    f'<div style="position: relative; height: 110px"><span style="position: absolute; left: 0; right: 0; top: 54px; height: 2px; background: rgba(0,0,0,0.35)"></span>{pp}</div>',
    g.knobs([('MODE', 'Ping', 100), ('WIDTH', '80', 80), ('MOD', '15', 15), ('DUCK', '40', 40)]),
])
add('V2-Delay2.dc.html', 'mezcla', 'MEZCLA · FX → SEND', 'Delay · página 2', 'La segunda página del mismo efecto: cambia el interruptor y las perillas.',
    ST('DELAY') + g.card('mezcla', inner), ['Página 2: modo (normal o ping-pong), width, mod y duck.', 'Las repeticiones alternan izquierda y derecha.'], 'Mezcla y efectos')

rv = [(0, 104), (30, 104), (34, 10)] + [(34 + x, int(104 - 94 * math.exp(-x / 90))) for x in range(0, 391, 15)]
inner = '\n'.join([
    g.row(g.pill('Reverb'), g.toggle(['1', '2'], 0, K, g.FAM['mezcla'][0])),
    g.row(g.t('Send B', 30, 400), g.t('HALL', 20)),
    plot(rv, 424, 106),
    g.knobs([('SIZE', '70', 70), ('DECAY', '2.4s', 55), ('TONE', '50', 50), ('MIX', '25', 25)]),
])
add('V2-Reverb.dc.html', 'mezcla', 'MEZCLA · FX → SEND', 'Reverb · página 1', 'La cola de la reverb dibujada en una línea; la página 2 trae predelay, damp, width y mod.',
    ST('REVERB') + g.card('mezcla', inner), ['OCT+ pasa a la página 2.', 'El tramo plano al inicio es el predelay.'], 'Mezcla y efectos')

hdr = head_card('mezcla', g.pill('Performance'), g.t('MANTENER = ACTIVO', 20), g.t('Teclas blancas', 30, 400), g.t('NEGRAS = MUTES', 20))
lst = listb([('Repeat 1/8', 'F3'), ('Repeat 1/16', 'G3'), ('Repeat 1/32', 'A3'), ('Reverse', 'B3'), ('LPF · HPF', 'C4'), ('Tape stop', 'D4'), ('Freeze', 'E4'),
             ('Oct up', 'F4'), ('Oct down', 'G4'), ('Flanger', 'A4'), ('Phaser', 'B4'), ('Rev throw', 'D5'), ('Echo throw', 'E5'), ('Fill', 'G5')], 5)
add('V2-Performance.dc.html', 'mezcla', 'MEZCLA · HOME + OP6', 'Performance', 'Efectos para tocar en vivo: suenan mientras sostenés la tecla.',
    ST('PERFORMANCE') + hdr + lst + hints('K1 INTENSIDAD', 'OCT+ FIJAR'), ['A la derecha, la tecla que lo dispara; K2 lo pasa a otra tecla.', 'Fill (G5) dispara los pasos con condición FILL. Negras: mute de P1–P5 mientras las sostenés.'], 'Mezcla y efectos')

# Escenario: settings for playing live (after h1's PLAY page)
hdr = head_card('mezcla', g.pill('Escenario'), g.t('EN VIVO', 20), h=68)
lst = listb([('Volumen máx', '90'), ('Velocity', 'Media'), ('Transponer', '+2'), ('FX', 'Por pista'), ('Sustain', 'Pedal TRS'), ('Teclado USB', 'Conectado'), ('Pánico', 'HOME + última')], 2, slots=5, pad='22px 26px 0')
add('V2-Escenario.dc.html', 'mezcla', 'MEZCLA · HOME + 7.ª NEGRA', 'Escenario', 'Lo que necesitás para tocar en vivo: tope de volumen, teclas, transposición.',
    ST('ESCENARIO') + hdr + lst + hints('K1 ELEGIR', 'K2 CAMBIAR'),
    ['FX "Todas": un solo juego de efectos para todo, libera CPU.', 'Teclado USB: mantener OCT– y OCT+ para conectarlo.'], 'Mezcla y efectos')

# ============================== SISTEMA ========================================
hdr = head_card('sistema', g.pill('MIDI'), g.t('USB + TRS', 20), g.t('Clock interno', 30, 400), g.t('GLBL 2 / 4', 20))
lst = listb([('Canal P1', '1'), ('Canal P2', '2'), ('Canal P3', '3'), ('Canal P4', '10'), ('Canal P5', '5'), ('Entrada', 'Omni'), ('Clock', 'Enviar'), ('MIDI learn', '—')], 6)
add('V2-MIDI.dc.html', 'sistema', 'SISTEMA · GLBL (PÁG. 2)', 'MIDI', 'Canal de cada pista, entrada, clock y MIDI learn.',
    ST('MIDI') + hdr + lst + hints('K1 ELEGIR', 'K2 CAMBIAR'), ['MIDI learn: mové una perilla y después la del controlador.', 'Mantener OCT– borra lo aprendido.'], 'Sistema')

hdr = head_card('sistema', g.pill('Ajustes'), g.t('GLBL 3 / 4', 20), h=68)
lst = listb([('Metrónomo', '40'), ('Cuenta', '1 comp'), ('Afinación', '440 Hz'), ('Pantalla', '5 min'), ('Perillas', 'Rápidas'), ('Audio USB', '48 kHz'), ('Acerca de', '→')], 0, slots=5, pad='22px 26px 0')
add('V2-Ajustes.dc.html', 'sistema', 'SISTEMA · GLBL (PÁG. 3) · HOME + MONO', 'Ajustes', 'Metrónomo, afinación, pantalla, perillas y audio por USB. Se guardan solos.',
    ST('AJUSTES', 'P2', '■ 1.1') + hdr + lst + hints('K1 ELEGIR', 'K2 CAMBIAR'),
    ['El idioma lo define la versión del firmware que instalás (ES o EN).', 'La versión y la licencia están dentro de "Acerca de".'], 'Sistema')

mem = (f'<div style="display: flex; flex-direction: column; gap: 6px; margin-top: 2px">{g.row(g.t("MEMORIA", 20), g.t("620 / 1000 KB", 20))}{g.bar(62, K, thick=8)}</div>')
hdr = head_card('sistema', g.pill('Samples'), g.t('BACKUP: HACE 2 DÍAS', 20), h=132, extra=mem)
lst = listb([('bombo_lofi', '24 KB'), ('caja_cinta', '31 KB'), ('voz_ah', '88 KB'), ('cuerda_pulsada', '120 KB'), ('ruido_vinilo', '64 KB')], 2, slots=4)
add('V2-Samples.dc.html', 'sistema', 'SISTEMA · GLBL (PÁG. 4)', 'Samples y respaldo', 'Qué samples hay y cuánta memoria queda. Subir y respaldar: editor web por USB.',
    ST('SAMPLES') + hdr + lst + hints('OCT+ ESCUCHAR', 'MANT OCT– BORRAR'), ['El editor web por USB sube samples y hace el backup.', 'Borrar pide confirmación.'], 'Sistema')

fams = [('Tema', 'tema'), ('Sección y notas', 'seccion'), ('Arreglo', 'arreglo'), ('Grabar', 'grabar'), ('Sonido', 'sonido'),
        ('Mezcla y efectos', 'mezcla'), ('Guardar', 'guardar'), ('Sistema', 'sistema')]
hdr = head_card('sistema', g.pill('Colores'), g.t('BRILLO 80%', 20), h=68)
dot = lambda i: f'<span style="width: 22px; height: 22px; border-radius: 50%; background: {g.FAM[fams[i][1]][0]}; flex: none"></span>'
lst = listb([(a, g.FAM[k][1] if i != 4 else '◀ ' + g.FAM[k][1] + ' ▶') for i, (a, k) in enumerate(fams)], 4, slots=5, pad='22px 26px 0', extra=dot, vsize=(22, 24))
add('V2-Colores.dc.html', 'sistema', 'SISTEMA · HOME + POLY', 'Colores', 'Cada familia tiene su color; acá elegís el de cada una entre 8.',
    ST('COLORES') + hdr + lst + hints('K2 COLOR', 'GLBL LISTO'), ['K3 regula el brillo de la pantalla.', 'OCT– descarta los cambios.'], 'Sistema')

with open(os.path.join(OUT, 'v2_screens.txt'), 'w') as f:
    for fn, h1, grp in SCREENS:
        f.write(f'{fn}\t{h1}\t{grp}\n')
print('ok5', len(SCREENS))
