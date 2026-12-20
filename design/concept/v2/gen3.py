#!/usr/bin/env python3
"""Bebux v2 mockups: black ground, one flat colour card per screen, black ink, outline pills, big light numerals.
Drawn at 2x the FM-1's 240x240 with the device's real type sizes (x2): T 20, XS 24, S 30, M 46, L 62, H 88."""
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'project')
K = '#000000'
W = '#FFFFFF'
FAM = {
    'tema': ('#D6E2CC', 'Salvia'), 'seccion': ('#A3921A', 'Oliva'), 'arreglo': ('#9CC3E4', 'Cielo'),
    'grabar': ('#FF5B2E', 'Naranja'), 'sonido': ('#A79BC9', 'Lavanda'), 'mezcla': ('#E8A0B4', 'Rosa'),
    'guardar': ('#E6D24A', 'Amarillo'), 'sistema': ('#E4E4E4', 'Blanco'),
}
FONT = "'Inter', sans-serif"


def page(title, label, h1, desc, fam, screen, notes):
    c = FAM[fam][0]
    nt = '\n'.join(f'<li style="margin: 0 0 6px">{n}</li>' for n in notes)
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
<link href="https://fonts.googleapis.com/css2?family=Inter:wght@300;400;500;600;700&amp;display=swap" rel="stylesheet">
<style>
body{{margin:0}}
a{{color:{c}}}a:hover{{color:#FFFFFF}}
</style>
</helmet>
<div style="width: 560px; height: 820px; box-sizing: border-box; padding: 40px; background: #111111; color: #EDEDED; font-family: {FONT}; display: flex; flex-direction: column; gap: 20px">
<div style="display: flex; flex-direction: column; gap: 6px">
<p style="margin: 0; font-size: 13px; font-weight: 600; letter-spacing: 0.06em; color: {c}">{label}</p>
<h1 style="margin: 0; font-size: 40px; font-weight: 600; letter-spacing: -0.02em; color: #FFFFFF">{h1}</h1>
<p style="margin: 0; font-size: 15px; line-height: 1.45; color: #A3A3A3">{desc}</p>
</div>
<div style="position: relative; width: 480px; height: 480px; box-sizing: border-box; background: #000000; border-radius: 6px; overflow: hidden; outline: 1px solid #2A2A2A">
{screen}
</div>
<ul style="margin: 0; padding-left: 18px; font-size: 14px; line-height: 1.45; color: #C9C9C9">
{nt}
</ul>
</div>
</x-dc>
<script type="text/x-dc" data-dc-script data-props='{{"$preview":{{"width":560,"height":820}}}}'>
class Component extends DCLogic {{
  renderVals() {{
    return {{}};
  }}
}}
</script>
</body>
</html>
'''


def write(name, html):
    with open(os.path.join(OUT, name), 'w') as f:
        f.write(html)


def pill(text, ink=K, size=24, weight=500, fill=None):
    bg = f'background: {fill}; color: {"#FFFFFF" if fill == K else K}' if fill else f'color: {ink}'
    return (f'<span style="display: inline-flex; align-items: center; height: 36px; box-sizing: border-box; padding: 0 14px; '
            f'border: 2px solid {ink}; border-radius: 999px; font-size: {size}px; font-weight: {weight}; white-space: nowrap; {bg}">{text}</span>')


def toggle(items, cur, ink=K, bg=None):
    """a black pill with segments; the current one a light pill inside (the reference's ON / OFF)"""
    light = bg or '#FFFFFF'
    segs = ''.join(
        f'<span style="padding: 0 10px; height: 28px; display: inline-flex; align-items: center; border-radius: 999px; font-size: 20px; font-weight: 600; '
        + (f'background: {light}; color: {K}' if i == cur else 'color: #FFFFFF') + f'">{t}</span>'
        for i, t in enumerate(items))
    return f'<span style="display: inline-flex; align-items: center; gap: 2px; height: 36px; box-sizing: border-box; padding: 0 4px; border-radius: 999px; background: {K}">{segs}</span>'


def status(name, extra='P2', play='▶ 29.3'):
    return (f'<div style="display: flex; align-items: center; justify-content: space-between; height: 48px; padding: 0 16px">'
            f'<span style="font-size: 24px; font-weight: 600; letter-spacing: 0.02em; color: #FFFFFF">{name}</span>'
            f'<span style="display: flex; gap: 8px">{pill(extra, W, 20)}{pill(play, W, 20)}</span></div>')


def card(fam, inner, h=424, pad='16px 18px'):
    return (f'<div style="margin: 0 8px; height: {h}px; box-sizing: border-box; border-radius: 24px; background: {FAM[fam][0]}; color: {K}; '
            f'padding: {pad}; display: flex; flex-direction: column; gap: 12px">{inner}</div>')


def bar(frac, ink=K, track=None, thick=6):
    track = track or 'rgba(0,0,0,0.35)'
    return (f'<span style="position: relative; display: block; height: {thick}px">'
            f'<span style="position: absolute; left: 0; right: 0; top: {thick // 2 - 1}px; height: 2px; background: {track}"></span>'
            f'<span style="position: absolute; left: 0; top: 0; height: {thick}px; width: {frac}%; background: {ink}"></span></span>')


def knobs(items, ink=K, track=None):
    cells = ''.join(
        f'<div style="display: flex; flex-direction: column; gap: 2px; min-width: 0">'
        f'<span style="font-size: 20px; font-weight: 600; white-space: nowrap">{lbl}</span>'
        f'<span style="font-size: 30px; font-weight: 400; white-space: nowrap; margin-bottom: 4px">{val}</span>{bar(frac, ink, track)}</div>'
        for lbl, val, frac in items)
    return f'<div style="margin-top: auto; display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 14px; color: {ink}">{cells}</div>'


def row(*parts, gap=10):
    return f'<div style="display: flex; align-items: center; justify-content: space-between; gap: {gap}px">{"".join(parts)}</div>'


def t(text, size=20, weight=600, extra=''):
    return f'<span style="font-size: {size}px; font-weight: {weight}; white-space: nowrap; {extra}">{text}</span>'


# 1 Tema ----------------------------------------------------------------------
secs = [('A', 'Intro', 4), ('B', 'Estrofa', 8), ('C', 'Estribillo', 8), ('D', 'Puente', 4)]
left = ''.join(
    f'<div style="display: flex; flex-direction: column; gap: 6px">'
    + row(t(f'{l}  {n}', 24, 700 if i == 1 else 400), t(str(b), 24, 700 if i == 1 else 400))
    + bar(b / 8 * 100 if i != 1 else 100, K, thick=6 if i == 1 else 4) + '</div>'
    for i, (l, n, b) in enumerate(secs))
blocks = [('A', 4), ('B', 8), ('B', 8), ('C', 8), ('B', 8), ('C', 8), ('C', 8), ('D', 4), ('C', 8), ('C', 8)]
seg = ''.join(
    f'<span style="flex: {b} 1 0px; display: flex; flex-direction: column; gap: 4px; align-items: center">'
    f'<span style="font-size: 20px; font-weight: {700 if i == 4 else 500}">{l}</span>'
    f'<span style="align-self: stretch; height: {6 if i <= 4 else 2}px; margin-top: {0 if i <= 4 else 2}px; background: {K}"></span></span>'
    for i, (l, b) in enumerate(blocks))
inner = '\n'.join([
    row(pill('Boceto 01'), t('LUGAR 1', 20)),
    f'<div style="display: grid; grid-template-columns: 200px 1fr; gap: 20px; height: 190px">'
    f'<div style="display: flex; flex-direction: column; justify-content: space-between">{left}</div>'
    f'<div style="display: flex; flex-direction: column; align-items: flex-end; justify-content: center">'
    f'<span style="font-size: 120px; font-weight: 300; line-height: 0.9; letter-spacing: -0.04em">92</span>{t("BPM · 4/4", 24, 500)}</div></div>',
    row(t('ARREGLO', 20), t('29 / 72 · 1:15', 20)),
    f'<div style="display: flex; gap: 3px; margin-top: -6px">{seg}</div>',
    knobs([('SECCIÓN', 'B', 40), ('COMPÁS', '29', 40), ('VOLUMEN', '80', 80), ('SWING', '54%', 54)]),
])
write('V2-Tema.dc.html', page('Tema v2', 'CANCIÓN · HOME', 'Tema',
                              'El tema de un vistazo: las 4 secciones con su largo, el tempo en grande y el arreglo con la posición.', 'tema',
                              status('TEMA') + card('tema', inner), [
                                  'Barra de estado fija arriba: pantalla, pista activa y posición.',
                                  'Las barras de las secciones muestran su largo; la elegida va más gruesa.',
                                  'Tempo con números de un solo tamaño grande (solo dígitos: pocos KB).',
                              ]))

# 2 Sección -------------------------------------------------------------------
pats = [('1', 'ANALOG', '1000001010000010'), ('2', 'FM6', '1000000010000000'), ('3', 'SAMPLE', '0010010000100100'),
        ('4', 'DRUM', '1010101110101010'), ('5', 'GRAIN', '1000000000001000')]
tr = []
for i, (n, eng, p) in enumerate(pats):
    sel = i == 1
    lines = ''.join(
        f'<span style="width: {4 if j == 6 else 2}px; height: {32 if ch == "1" else 8}px; background: {K}; '
        f'opacity: {1 if (sel or ch == "1") else 0.55}"></span>'
        for j, ch in enumerate(p))
    lab = pill(n, K, 24, 700, K) if sel else f'<span style="width: 36px; text-align: center; font-size: 24px; font-weight: 500">{n}</span>'
    tr.append(f'<div style="display: flex; align-items: flex-end; gap: 12px; height: 40px">'
              f'<span style="width: 40px; display: flex; justify-content: center; align-self: center">{lab}</span>'
              f'<span style="width: 92px; font-size: 20px; font-weight: {700 if sel else 500}; align-self: center">{eng}</span>'
              f'<span style="flex: 1; display: flex; justify-content: space-between; align-items: flex-end; height: 32px">{lines}</span></div>')
inner = '\n'.join([
    row(pill('B · Estrofa'), toggle(['1', '2', '3', '4'], 1, K, FAM['seccion'][0])),
    f'<div style="display: flex; flex-direction: column; gap: 8px; margin-top: 4px">{"".join(tr)}</div>',
    knobs([('PISTA', '2', 40), ('LARGO', '8 c', 50), ('PASO', '1/16', 60), ('SWING', '54%', 54)]),
])
write('V2-Seccion.dc.html', page('Sección v2', 'CANCIÓN · SEQ', 'Sección',
                                 'Las 5 pistas como columnas de líneas: línea alta es nota, marca corta es paso vacío.', 'seccion',
                                 status('SECCIÓN') + card('seccion', inner), [
                                     'Solo líneas de 1 px: lo más barato de dibujar y de actualizar paso a paso.',
                                     'La pista elegida, en cápsula negra; las demás, más tenues.',
                                     'Las páginas de 16 pasos, en el interruptor de arriba.',
                                 ]))

# 3 Arreglo -------------------------------------------------------------------
N = {'A': 'Intro', 'B': 'Estrofa', 'C': 'Estribillo', 'D': 'Puente'}
L = {'A': 4, 'B': 8, 'C': 8, 'D': 4}
plan = [('A', 1), ('B', 2), ('C', 1), ('B', 1), ('C', 2)]
rws = []
for i, (l, r) in enumerate(plan):
    sel = i == 4
    w = L[l] * r * 11
    rws.append(f'<div style="display: flex; align-items: center; gap: 10px; height: 32px; padding: 0 12px; border-radius: 999px; '
               f'{"border: 2px solid " + K if sel else "border: 2px solid transparent"}; box-sizing: border-box">'
               f'{t(f"{i + 1:02d}", 20, 500)}{t(l + "  " + N[l], 24, 700 if sel else 400, "width: 150px")}'
               f'<span style="flex: 1"><span style="display: block; height: 10px; width: {w}px; background: {K}"></span></span>{t("×" + str(r), 24, 700 if sel else 400)}</div>')
inner = '\n'.join([
    row(pill('Arreglo'), t('7 / 16 BLOQUES', 20)),
    row(f'<span style="font-size: 80px; font-weight: 300; line-height: 0.9; letter-spacing: -0.04em">3:08</span>',
        f'<span style="display: flex; flex-direction: column; align-items: flex-end">{t("72", 46, 400)}{t("COMPASES", 20)}</span>'),
    f'<div style="display: flex; flex-direction: column; gap: 4px">{"".join(rws)}</div>',
    knobs([('BLOQUE', '05', 30), ('SECCIÓN', 'C', 75), ('REPETIR', '×2', 50), ('PISTAS', '5', 100)]),
])
write('V2-Arreglo.dc.html', page('Arreglo v2', 'CANCIÓN · MANTENER SEQ', 'Arreglo',
                                 'El largo total en grande y los bloques como barras negras proporcionales a lo que duran.', 'arreglo',
                                 status('ARREGLO') + card('arreglo', inner), [
                                     'El bloque elegido va en cápsula de contorno, sin relleno.',
                                     'Se ven 5 bloques; con K1 la lista se desplaza.',
                                     'El largo de la barra = compases × repeticiones.',
                                 ]))

# 4 Presets: header card + fading list on black -------------------------------
pre = [('Pad nube', 'FÁB'), ('Pad nube B', 'MÍO ★'), ('Bajo goma', 'MÍO'), ('Lead vidrio', 'FÁB'), ('Campana rota', 'MÍO ★')]
fade = ['#8C8C8C', '#FFFFFF', '#A6A6A6', '#6E6E6E', '#5A5A5A']
lst = ''.join(
    f'<div style="display: flex; align-items: baseline; justify-content: space-between; height: 48px; color: {fade[i]}">'
    f'<span style="font-size: 46px; font-weight: {400 if i == 1 else 300}; letter-spacing: -0.02em; white-space: nowrap">{n}</span>{t(tag, 20, 600)}</div>'
    for i, (n, tag) in enumerate(pre))
hdr = card('sonido', '\n'.join([
    row(pill('Presets'), toggle(['TODOS', 'MÍOS', '★'], 0, K, FAM['sonido'][0])),
    row(t('P2 · FM6', 30, 400), t('24 SONIDOS', 20)),
]), h=124)
screen = status('PRESETS') + hdr + (f'<div style="padding: 10px 20px 0; display: flex; flex-direction: column">{lst}</div>'
                                     f'<div style="position: absolute; left: 20px; right: 20px; bottom: 12px; display: flex; justify-content: space-between; font-size: 20px; font-weight: 600; color: #A6A6A6">'
                                     f'<span>OCT+ CARGAR</span><span>MANT SAVE VARIANTE</span></div>')
write('V2-Presets.dc.html', page('Presets v2', 'SONIDO · PERILLA PRESETS', 'Presets',
                                 'Las listas van sobre negro, con letra grande y liviana que se apaga hacia abajo: el blanco es lo elegido.', 'sonido',
                                 screen, [
                                     'Ninguna fila rellena: la selección es el texto más claro.',
                                     'Las filas que se apagan avisan que la lista sigue.',
                                     'La tarjeta de color queda arriba, chica: dice dónde estás.',
                                 ]))

# 5 Mezcla --------------------------------------------------------------------
ch = [('1', 80, ''), ('2', 65, ''), ('3', 72, 'M'), ('4', 90, ''), ('5', 40, 'S'), ('M', 85, '')]
cols = ''.join(
    f'<div style="display: flex; flex-direction: column; align-items: center; gap: 6px">'
    f'<span style="height: 24px; font-size: 20px; font-weight: 700">{f or "&nbsp;"}</span>'
    f'<span style="position: relative; width: 12px; height: 150px">'
    f'<span style="position: absolute; left: 5px; top: 0; bottom: 0; width: 2px; background: rgba(0,0,0,{0.2 if f == "M" else 0.35})"></span>'
    f'<span style="position: absolute; left: 3px; bottom: 0; width: 6px; height: {lv * 1.5:.0f}px; background: {K}; opacity: {0.35 if f == "M" else 1}"></span></span>'
    + (pill(n, K, 24, 700, K) if i == 1 else f'<span style="height: 36px; display: flex; align-items: center; font-size: 24px; font-weight: 500">{n}</span>')
    + '</div>' for i, (n, lv, f) in enumerate(ch))
inner = '\n'.join([
    row(pill('Mezcla'), t('SALIDA −6 dB', 20)),
    f'<div style="display: grid; grid-template-columns: 150px 1fr; gap: 10px; align-items: end">'
    f'<div style="display: flex; flex-direction: column; padding-bottom: 46px"><span style="font-size: 100px; font-weight: 300; line-height: 0.9; letter-spacing: -0.04em">65</span>{t("PISTA 2 · NIVEL", 20)}</div>'
    f'<div style="display: grid; grid-template-columns: repeat(6, minmax(0, 1fr))">{cols}</div></div>',
    knobs([('PISTA', '2', 30), ('NIVEL', '65', 65), ('PANEO', 'L20', 40), ('ENVÍO', '30', 30)]),
])
write('V2-Mezcla.dc.html', page('Mezcla v2', 'MEZCLA · GLBL', 'Mezcla',
                                'El nivel de la pista elegida en grande y las 6 columnas como barras finas, como el gráfico de la referencia.', 'mezcla',
                                status('MEZCLA') + card('mezcla', inner), [
                                    'M = mute (la barra se apaga), S = solo.',
                                    'Al mover un nivel se redibuja solo esa columna y el número.',
                                    'La M de la última columna es el master.',
                                ]))

# 6 Ajustes con idioma --------------------------------------------------------
aj = [('Idioma', 'Español'), ('Metrónomo', '40'), ('Cuenta', '1 comp'), ('Afinación', '440 Hz'), ('Pantalla', '5 min')]
fade2 = ['#FFFFFF', '#A6A6A6', '#8C8C8C', '#6E6E6E', '#5A5A5A']
lst = ''.join(
    f'<div style="display: flex; align-items: baseline; justify-content: space-between; height: 48px; color: {fade2[i]}">'
    f'<span style="font-size: 46px; font-weight: {400 if i == 0 else 300}; letter-spacing: -0.02em">{n}</span>{t(v, 30, 400)}</div>'
    for i, (n, v) in enumerate(aj))
lang = (f'<span style="display: flex; gap: 6px">'
        f'<span style="width: 36px; height: 36px; border-radius: 50%; background: {K}; color: #FFFFFF; display: flex; align-items: center; justify-content: center; font-size: 20px; font-weight: 700">ES</span>'
        f'<span style="width: 36px; height: 36px; box-sizing: border-box; border-radius: 50%; border: 2px solid {K}; display: flex; align-items: center; justify-content: center; font-size: 20px; font-weight: 700">EN</span></span>')
hdr = card('sistema', '\n'.join([row(pill('Ajustes'), lang), row(t('BEBUX 0.1', 30, 400), t('GPL-3', 20))]), h=124)
screen = status('AJUSTES', 'P2', '■ 1.1') + hdr + (f'<div style="padding: 10px 20px 0; display: flex; flex-direction: column">{lst}</div>'
                                                   f'<div style="position: absolute; left: 20px; right: 20px; bottom: 12px; display: flex; justify-content: space-between; font-size: 20px; font-weight: 600; color: #A6A6A6">'
                                                   f'<span>K1 ELEGIR</span><span>K2 CAMBIAR</span></div>')
write('V2-Ajustes.dc.html', page('Ajustes v2', 'SISTEMA · GLBL', 'Ajustes',
                                 'El idioma arriba, como en la referencia: ES y EN en círculos. Cambia toda la interfaz al instante.', 'sistema',
                                 screen, [
                                     'Idioma también se elige al encender por primera vez.',
                                     'Los textos salen de una tabla con las dos lenguas.',
                                     'Español con tildes, ñ y ¿¡ (se agregan a las fuentes).',
                                 ]))
print('ok')
