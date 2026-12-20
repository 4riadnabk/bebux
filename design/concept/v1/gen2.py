# New screens; exec'd at the end of gen.py (shares its helpers and constants).


def tabs(items, cur, c):
    out = ''.join(
        f'<span style="padding-bottom: 3px; {"color: " + c + "; border-bottom: 2px solid " + c if i == cur else "color: " + DIM}">{t}</span>'
        for i, t in enumerate(items))
    return f'<div style="display: flex; gap: 18px; padding: 0 4px; font-size: 14px; font-weight: 800">{out}</div>'


def knobs(items, c):
    cells = ''.join(
        f'<div style="display: flex; flex-direction: column; gap: 3px">'
        f'<span style="font-size: 11px; font-weight: 700; color: {DIM}">K{i + 1} {lbl}</span>'
        f'<span style="font-size: 17px; font-weight: 800; color: #FFFFFF; white-space: nowrap">{val}</span>'
        f'<span style="height: 3px; background: #2E2E2E"><span style="display: block; height: 3px; width: {frac}%; background: {c}"></span></span></div>'
        for i, (lbl, val, frac) in enumerate(items))
    return f'<div style="margin-top: auto; display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 12px; padding: 0 4px">{cells}</div>'


def plot(points, c, h=120, extra=''):
    pts = ' '.join(f'{x},{y}' for x, y in points)
    return (f'<svg width="436" height="{h}" viewBox="0 0 436 {h}" aria-hidden="true" style="display: block; margin: 4px 0">'
            f'<line x1="0" y1="{h - 1}" x2="436" y2="{h - 1}" stroke="#2E2E2E" stroke-width="1"></line>'
            f'<polyline points="{pts}" fill="none" stroke="{c}" stroke-width="2" stroke-linejoin="round"></polyline>{extra}</svg>')


def kv(rows, key, sel):
    return '\n'.join(row(a, b, i == sel, key, 15, 30) for i, (a, b) in enumerate(rows))


SON = 'instrumento'
cs = C[SON][0]

# Motor ----------------------------------------------------------------------
saw = [(0, 100)]
for i in range(4):
    x0 = i * 109
    saw += [(x0 + 100, 20), (x0 + 100, 100), (x0 + 109, 100)] if i < 3 else [(x0 + 100, 20), (x0 + 100, 100), (436, 100)]
screen = '\n'.join([
    head(SON, 'Motor', 'wave', ['P1 · ANALOG', 'Página 1/3']),
    tabs(['OSCILADOR', 'TONO', 'MEZCLA'], 0, cs),
    plot(saw, cs, 110),
    kv([('Forma', 'Sierra → cuadrada'), ('Octava sub', '−1')], SON, 0),
    knobs([('Forma', '62', 62), ('Detune', '12', 12), ('Sub', '40', 40), ('Ruido', '8', 8)], cs),
])
write('Motor.dc.html', page('Pantalla Motor', 'SONIDO · EDIT', 'Motor',
                            'Los parámetros propios del instrumento de la pista, en páginas de 4 perillas. Cambia según el motor elegido.', SON, screen, [
                                ('EDIT', 'Abre el Motor; otra vez, Filtro y Voz'),
                                ('OCT– / OCT+', 'Página anterior o siguiente'),
                                ('K1–K4', 'Los cuatro valores de abajo, en orden'),
                                ('ALGORITHM', 'Cambia de pista sin salir'),
                                ('mantener EDIT', 'Cambia el instrumento'),
                                ('Teclas', 'Tocan la pista para escuchar el cambio'),
                            ]))

# FM6 ------------------------------------------------------------------------
ops = [('OP1', '×1.00', 99), ('OP2', '×2.00', 72), ('OP3', '×3.50', 58), ('OP4', '×1.00', 85), ('OP5', '×7.00', 30), ('OP6', '×0.50', 64)]
op_rows = []
for i, (o, r, lv) in enumerate(ops):
    sel = i == 2
    st = f'background: {cs}; color: {INK}' if sel else f'color: {TXT}'
    op_rows.append(f'<div style="display: flex; align-items: center; gap: 12px; height: 30px; padding: 0 16px; border-radius: 999px; font-size: 15px; font-weight: {800 if sel else 500}; {st}">'
                   f'<span style="width: 40px">{o}</span><span style="width: 62px">{r}</span>'
                   f'<span style="flex: 1; height: 3px; background: {"rgba(0,0,0,0.25)" if sel else "#2E2E2E"}"><span style="display: block; height: 3px; width: {lv}%; background: {INK if sel else cs}"></span></span>'
                   f'<span style="width: 26px; text-align: right">{lv}</span></div>')
screen = '\n'.join([
    head(SON, 'FM6', 'wave', ['P2 · Algoritmo 5', 'Feedback 3']),
    *op_rows,
    knobs([('Ratio', '×3.50', 40), ('Nivel', '58', 58), ('Ataque', '12', 12), ('Caída', '64', 64)], cs),
])
write('FM6.dc.html', page('Pantalla FM6', 'SONIDO · EDIT CON FM6', 'Editor FM6',
                          'Los 6 operadores del motor FM: relación de frecuencia y nivel. Acepta bancos .syx de 32 voces.', SON, screen, [
                              ('K1', 'Elige el operador'),
                              ('K2–K4', 'Ratio, nivel y envolvente del operador'),
                              ('OCT– / OCT+', 'Página: operadores, algoritmo, envolventes'),
                              ('Teclas negras', 'Apagan o prenden cada operador'),
                              ('PRESETS', 'Recorre las voces del banco'),
                              ('EDIT', 'Vuelve al Motor'),
                          ]))

# Kit -----------------------------------------------------------------------
hits = [('Bombo', 'F3'), ('Caja', 'G3'), ('Aplauso', 'A3'), ('HH cerrado', 'B3'), ('HH abierto', 'C4'), ('Tom', 'D4'), ('Percusión', 'E4')]
screen = '\n'.join([
    head(SON, 'Kit', 'wave', ['P4 · DRUM', 'Kit lo-fi']),
    kv(hits, SON, 1),
    knobs([('Tono', '+3', 56), ('Caída', '180ms', 40), ('Nivel', '82', 82), ('Color', '45', 45)], cs),
])
write('Kit.dc.html', page('Pantalla Kit', 'SONIDO · EDIT CON DRUM', 'Kit de batería',
                          'Cada golpe del kit con su tecla y su sonido propio. Tocar una tecla elige ese golpe.', SON, screen, [
                              ('Teclas', 'Tocan y eligen el golpe'),
                              ('K1–K4', 'Tono, caída, nivel y color del golpe'),
                              ('OCT– / OCT+', 'Página: golpes, samples, mezcla del kit'),
                              ('PRESETS', 'Cambia el kit entero'),
                              ('EDIT', 'Pasa a Filtro'),
                              ('mantener EDIT', 'Cambia el instrumento'),
                          ]))

# Filtro --------------------------------------------------------------------
lp = [(0, 50), (180, 50), (215, 40), (235, 22), (250, 40), (280, 80), (330, 110), (436, 118)]
screen = '\n'.join([
    head(SON, 'Filtro', 'wave', ['P1 · ANALOG', 'Corte 1.2 kHz']),
    tabs(['PASA BAJOS', 'PASA ALTOS', 'PASA BANDA'], 0, cs),
    plot(lp, cs, 120, f'<line x1="235" y1="0" x2="235" y2="120" stroke="#5A5A5A" stroke-width="1" stroke-dasharray="3 4"></line>'),
    kv([('Pendiente', '24 dB'), ('Sigue al teclado', '50%')], SON, 0),
    knobs([('Corte', '1.2k', 55), ('Reson', '35', 35), ('Drive', '20', 20), ('Env 2', '+40', 70)], cs),
])
write('Filtro.dc.html', page('Pantalla Filtro', 'SONIDO · EDIT (PÁG. 2)', 'Filtro',
                             'Tipo de filtro, corte, resonancia y drive, con la curva a la vista.', SON, screen, [
                                 ('OCT– / OCT+', 'Cambia el tipo de filtro'),
                                 ('K1', 'Corte'),
                                 ('K2 / K3', 'Resonancia y drive'),
                                 ('K4', 'Cuánto lo mueve la envolvente 2'),
                                 ('EDIT', 'Pasa a Voz'),
                                 ('ENV', 'Abre las envolventes'),
                             ]))

# Envolventes ---------------------------------------------------------------
adsr = [(0, 118), (20, 8), (110, 40), (330, 40), (436, 118)]
dots = ''.join(f'<circle cx="{x}" cy="{y}" r="4" fill="#FFFFFF"></circle>' for x, y in adsr[1:4])
screen = '\n'.join([
    head(SON, 'Envolventes', 'wave', ['P1 · ANALOG', 'ENV 2 → Corte']),
    tabs(['VOLUMEN', 'ENV 2'], 0, cs),
    plot(adsr, cs, 120, dots),
    kv([('Velocidad → volumen', '60%')], SON, 0),
    knobs([('Ataque', '4ms', 5), ('Caída', '220ms', 35), ('Sostén', '70', 70), ('Relajo', '400ms', 45)], cs),
])
write('Envolventes.dc.html', page('Pantalla Envolventes', 'SONIDO · ENV', 'Envolventes',
                                  'La envolvente de volumen y una segunda que se asigna a un destino (corte, tono, forma…).', SON, screen, [
                                      ('ENV', 'Abre esta pantalla; otra vez, ENV 2'),
                                      ('K1–K4', 'Ataque, caída, sostén y relajo'),
                                      ('OCT+', 'ENV 2: elige el destino'),
                                      ('K4 en ENV 2', 'Cantidad, positiva o negativa'),
                                      ('Teclas', 'Tocan para escuchar la forma'),
                                      ('HOME', 'Vuelve al Tema'),
                                  ]))

# LFO y modulación ----------------------------------------------------------
import math
sine = [(x, int(60 - 40 * math.sin(x / 436 * 4 * math.pi))) for x in range(0, 437, 12)]
screen = '\n'.join([
    head(SON, 'LFO', 'wave', ['P1 · ANALOG', 'LFO 1 → Corte']),
    tabs(['LFO 1', 'LFO 2', 'MODULACIÓN'], 0, cs),
    plot(sine, cs, 100),
    kv([('Destino', 'Corte'), ('Rueda MOD', 'Vibrato 20'), ('Aftertouch', 'Corte 35')], SON, 0),
    knobs([('Velocidad', '1/8', 50), ('Prof.', '30', 30), ('Forma', 'Seno', 25), ('Fase', '0°', 0)], cs),
])
write('LFO.dc.html', page('Pantalla LFO', 'SONIDO · LFO', 'LFO y modulación',
                          'Dos LFO con destino propio, y qué controla la rueda de modulación, el aftertouch y la expresión.', SON, screen, [
                              ('LFO', 'LFO 1 → LFO 2 → Modulación'),
                              ('K1–K4', 'Velocidad, profundidad, forma y fase'),
                              ('OCT+', 'Elige el destino'),
                              ('mantener K1', 'Sincroniza al tempo o libre'),
                              ('Modulación', 'Rueda, aftertouch y expresión'),
                              ('HOME', 'Vuelve al Tema'),
                          ]))

# Voz -----------------------------------------------------------------------
screen = '\n'.join([
    head(SON, 'Voz', 'wave', ['P2 · FM6', 'Página 3/3']),
    kv([('Modo', 'Poli · 6 voces'), ('Asignación', 'Rotar'), ('Legato', 'No'), ('Glide', '40 ms'), ('Desafinar voces', '8'), ('Abrir estéreo', '30'), ('Bend', '±2')], SON, 0),
    hints([('K1', 'Elegir'), ('K2', 'Cambiar'), ('EDIT', 'Motor'), ('HOME', 'Tema')]),
])
write('Voz.dc.html', page('Pantalla Voz', 'SONIDO · EDIT (PÁG. 3)', 'Voz',
                          'Cómo suena cada nota: mono o poli, legato, glide y cuánto se abre en estéreo.', SON, screen, [
                              ('K1', 'Elige la opción'),
                              ('K2', 'Cambia su valor'),
                              ('Modo', 'Mono, legato o poli (hasta 6)'),
                              ('Glide', 'Se oye en mono y legato'),
                              ('EDIT', 'Vuelve al Motor'),
                              ('HOME', 'Vuelve al Tema'),
                          ]))

# Presets -------------------------------------------------------------------
pre = [('Pad nube', 'fábrica'), ('Pad nube B', 'variante ★'), ('Bajo goma', 'mío'), ('Lead vidrio', 'fábrica'), ('Campana rota', 'mío ★'), ('Órgano sucio', 'fábrica')]
screen = '\n'.join([
    head(SON, 'Presets', 'down', ['P2 · FM6', '24 sonidos']),
    tabs(['TODOS', 'MÍOS', 'FAVORITOS'], 0, cs),
    kv(pre, SON, 1),
    hints([('PRESETS', 'Recorrer'), ('OCT+', 'Cargar'), ('MANT SAVE', 'Guardar variante'), ('SEQ', '★')]),
])
write('Presets.dc.html', page('Pantalla Presets', 'SONIDO · PERILLA PRESETS', 'Presets',
                              'Los sonidos de la pista y sus variantes. Una variante es tu versión de un preset, guardada con nombre propio.', SON, screen, [
                                  ('PRESETS', 'Recorre la lista y la abre'),
                                  ('OCT+', 'Carga el sonido en la pista'),
                                  ('mantener SAVE', 'Guarda el sonido actual como variante'),
                                  ('SEQ', 'Marca o desmarca favorito'),
                                  ('mantener OCT–', 'Vuelve al sonido inicial'),
                                  ('OCT– / OCT+', 'Cambia de pestaña (con K4)'),
                              ]))

# Escala --------------------------------------------------------------------
k = 'seccion'
c = C[k][0]
notes = ['Do', 'Do#', 'Re', 'Re#', 'Mi', 'Fa', 'Fa#', 'Sol', 'Sol#', 'La', 'La#', 'Si']
dor = {0, 2, 3, 5, 7, 9, 10}
nh = ''.join(
    f'<span style="display: flex; flex-direction: column; align-items: center; gap: 4px; font-size: 11px; font-weight: 700; color: {"#FFFFFF" if i in dor else "#8A8A8A"}">{n}'
    f'<span style="width: 10px; height: 10px; border-radius: 50%; {("background: " + c) if i == 0 else ("background: #FFFFFF" if i in dor else "border: 2px solid #3A3A3A; box-sizing: border-box")}"></span></span>'
    for i, n in enumerate(notes))
screen = '\n'.join([
    head(k, 'Escala', 'wave', ['Tónica Do', '7 notas']),
    f'<div style="display: flex; justify-content: space-between; padding: 4px 4px 8px">{nh}</div>',
    kv([('Tónica', 'Do'), ('Escala', 'Dórica'), ('Acordes en teclas', 'Séptimas'), ('Fuera de escala', 'Ocultar'), ('Para', 'Todas las pistas')], k, 1),
    hints([('SCL', 'Abrir'), ('K1', 'Elegir'), ('K2', 'Cambiar'), ('MANT SCL', 'Tecla = tónica')]),
])
write('Escala.dc.html', page('Pantalla Escala', 'NOTAS · SCL', 'Escala y acordes',
                             'Las teclas tocan solo notas de la escala, o acordes completos con un dedo.', k, screen, [
                                 ('SCL', 'Abre esta pantalla'),
                                 ('mantener SCL + tecla', 'Esa tecla pasa a ser la tónica'),
                                 ('K1 / K2', 'Elige la opción y cambia su valor'),
                                 ('Escala', 'Mayor, menor, dórica, lidia, blues…'),
                                 ('Acordes', 'Tríadas, séptimas o apagado'),
                                 ('HOME', 'Vuelve al Tema'),
                             ]))

# Arpegio -------------------------------------------------------------------
stairs = ''.join(
    f'<span style="position: absolute; left: {i * 27}px; top: {y}px; width: 18px; height: 18px; border-radius: 50%; background: {c if i == 5 else "#FFFFFF" if i < 5 else "#3A3A3A"}"></span>'
    for i, y in enumerate([60, 40, 20, 0, 20, 40, 60, 40, 20, 0, 20, 40, 60, 40, 20, 0]))
screen = '\n'.join([
    head(k, 'Arpegio', 'up', ['P2 · FM6', 'Encendido']),
    f'<div style="position: relative; height: 80px; margin: 4px 4px 6px">{stairs}</div>',
    kv([('Modo', 'Arriba y abajo'), ('Velocidad', '1/16'), ('Octavas', '2'), ('Largo de nota', '60%'), ('Hold', 'Sí')], k, 0),
    hints([('ARP', 'On/off'), ('K1', 'Elegir'), ('K2', 'Cambiar'), ('MANT ARP', 'Hold')]),
])
write('Arpegio.dc.html', page('Pantalla Arpegio', 'NOTAS · ARP', 'Arpegiador',
                              'Convierte un acorde en una secuencia. El botón ARP titila con el pulso.', k, screen, [
                                  ('ARP', 'Prende o apaga, y abre la pantalla'),
                                  ('mantener ARP', 'Hold: sigue sonando al soltar'),
                                  ('K1 / K2', 'Elige la opción y cambia su valor'),
                                  ('Modo', 'Arriba, abajo, ambos, al azar, como tocaste'),
                                  ('REC', 'Graba lo que toca el arpegio'),
                                  ('HOME', 'Vuelve al Tema'),
                              ]))

# Automatización ------------------------------------------------------------
k = 'grabar'
c = C[k][0]
auto = [(6 + i * 28, y) for i, y in enumerate([90, 80, 70, 55, 40, 30, 28, 35, 50, 62, 70, 60, 45, 30, 20, 18])]
adots = ''.join(f'<circle cx="{x}" cy="{y}" r="4" fill="{c if i == 6 else "#FFFFFF"}"></circle>' for i, (x, y) in enumerate(auto))
screen = '\n'.join([
    head(k, 'Automatización', 'rec', ['P1 · Sección B', '16 pasos']),
    plot(auto, '#5A5A5A', 110, adots),
    kv([('Corte', '11 movimientos'), ('Resonancia', '4 movimientos'), ('Envío delay', '2 movimientos')], k, 0),
    hints([('REC+PERILLA', 'Grabar'), ('K1', 'Parámetro'), ('K2', 'Paso'), ('MANT OCT–', 'Borrar')]),
])
write('Automatizacion.dc.html', page('Pantalla Automatización', 'NOTAS · GRABAR → OCT+', 'Automatización',
                                     'Los movimientos de perilla grabados en la sección, paso por paso.', k, screen, [
                                         ('REC + perilla', 'Graba el movimiento mientras suena'),
                                         ('OCT+ en Grabar', 'Abre esta vista'),
                                         ('K1', 'Elige el parámetro grabado'),
                                         ('K2 / K3', 'Elige un paso y cambia su valor'),
                                         ('mantener OCT–', 'Borra la automatización elegida'),
                                         ('REC', 'Vuelve a Grabar'),
                                     ]))

# Mezcla --------------------------------------------------------------------
k = 'mezcla'
c = C[k][0]
chans = [('P1', 80, 'C', ''), ('P2', 65, 'L20', ''), ('P3', 72, 'R15', 'M'), ('P4', 90, 'C', ''), ('P5', 40, 'R30', 'S'), ('MAS', 85, '', '')]
ch = []
for i, (n, lv, pan, flag) in enumerate(chans):
    sel = i == 1
    col = TRACK[i] if i < 5 else '#FFFFFF'
    ch.append(f'<div style="display: flex; flex-direction: column; align-items: center; gap: 6px">'
              f'<span style="display: block; height: 18px; line-height: 18px; font-size: 13px; font-weight: 800; color: {"#FFFFFF" if not flag else (c if flag == "S" else DIM)}">{flag or "&nbsp;"}</span>'
              f'<span style="position: relative; width: 2px; height: 170px; background: #2E2E2E">'
              f'<span style="position: absolute; left: 0; bottom: 0; width: 2px; height: {lv * 1.7:.0f}px; background: {col}"></span>'
              f'<span style="position: absolute; left: -7px; bottom: {lv * 1.7 - 8:.0f}px; width: 16px; height: 16px; border-radius: 50%; background: {col}"></span></span>'
              f'<span style="display: block; height: 20px; line-height: 20px; font-size: 15px; font-weight: 800; color: #FFFFFF">{lv}</span>'
              f'<span style="display: block; height: 14px; line-height: 14px; font-size: 11px; font-weight: 700; color: {DIM}">{pan or "—"}</span>'
              f'<span style="display: block; height: 22px; line-height: 22px; padding: 0 10px; border-radius: 999px; font-size: 13px; font-weight: 800; {("background: " + c + "; color: " + INK) if sel else "color: " + TXT}">{n}</span></div>')
screen = '\n'.join([
    head(k, 'Mezcla', 'wave', ['M = mute · S = solo', 'Salida −6 dB']),
    f'<div style="display: grid; grid-template-columns: repeat(6, minmax(0, 1fr)); padding: 6px 0">{"".join(ch)}</div>',
    knobs([('Pista', 'P2', 20), ('Nivel', '65', 65), ('Paneo', 'L20', 40), ('Envío', '30', 30)], c),
])
write('Mezcla.dc.html', page('Pantalla Mezcla', 'MEZCLA · GLBL', 'Mezcla',
                             'Nivel, paneo, mute y solo de las 5 pistas y el master.', k, screen, [
                                 ('GLBL', 'Mezcla → MIDI → Ajustes → Samples'),
                                 ('K1', 'Elige la pista'),
                                 ('K2–K4', 'Nivel, paneo y envío a efectos'),
                                 ('Teclas negras', 'Mute de P1 a P5'),
                                 ('mantener tecla negra', 'Solo de esa pista'),
                                 ('MASTER', 'Volumen general'),
                             ]))

# Efectos -------------------------------------------------------------------
screen = '\n'.join([
    head(k, 'Efectos', 'wave', ['2 envíos · 1 master', 'CPU 58%']),
    tabs(['INSERTS', 'ENVÍOS', 'MASTER'], 0, c),
    kv([('P1', 'Fuzz'), ('P2', 'Chorus'), ('P3', '—'), ('P4', 'Bitcrush'), ('P5', '—')], k, 0),
    knobs([('Tipo', 'Fuzz', 30), ('Cantidad', '55', 55), ('Tono', '40', 40), ('Mezcla', '100', 100)], c),
])
write('Efectos.dc.html', page('Pantalla Efectos', 'MEZCLA · FX', 'Efectos',
                              'Un insert por pista, dos envíos (delay y reverb) y el master, con el uso de CPU a la vista.', k, screen, [
                                  ('FX', 'Inserts → Envíos → Master'),
                                  ('K1', 'Tipo: distorsión, fuzz, bitcrush, chorus…'),
                                  ('K2–K4', 'Cantidad, tono y mezcla'),
                                  ('Envíos', 'Delay (sincronizado) y reverb'),
                                  ('Master', 'Compresor y corte de graves'),
                                  ('CPU', 'Avisa antes de que el audio se corte'),
                              ]))

# Performance ---------------------------------------------------------------
pf = [('F', 'Repetir 1/8'), ('G', 'Repetir 1/16'), ('A', 'Barrido de filtro'), ('B', 'Bitcrush'), ('C', 'Freno de cinta'), ('D', 'Eco dub'), ('E', 'Corte de graves')]
screen = '\n'.join([
    head(k, 'Performance', 'up', ['Teclas = efectos', 'Negras = mutes']),
    kv([(f'{a}   {b}', 'sostener') for a, b in pf], k, 2),
    hints([('BLANCAS', 'Efecto'), ('NEGRAS', 'Mute'), ('K1', 'Intensidad'), ('OCT+', 'Fijar')]),
])
write('Performance.dc.html', page('Pantalla Performance', 'MEZCLA · MANTENER FX', 'Performance',
                                  'Efectos para tocar en vivo: suenan mientras sostenés la tecla y se sueltan al levantarla.', k, screen, [
                                      ('mantener FX', 'Abre esta pantalla'),
                                      ('Teclas blancas', 'Efectos mientras las sostenés'),
                                      ('Teclas negras', 'Mute de P1 a P5'),
                                      ('K1', 'Intensidad del efecto activo'),
                                      ('OCT+', 'Deja fijo el efecto activo'),
                                      ('FX', 'Vuelve a Efectos'),
                                  ]))

# MIDI ----------------------------------------------------------------------
k = 'colores'
c = C[k][0]
screen = '\n'.join([
    head(k, 'MIDI', 'ring', ['USB + TRS', 'Clock interno']),
    kv([('Canal P1', '1'), ('Canal P2', '2'), ('Canal P3', '3'), ('Canal P4', '10'), ('Canal P5', '5'), ('Entrada', 'Omni'), ('Clock', 'Enviar'), ('MIDI learn', 'Mover perilla')], k, 6),
    hints([('K1', 'Elegir'), ('K2', 'Cambiar'), ('GLBL', 'Siguiente'), ('HOME', 'Tema')]),
])
write('MIDI.dc.html', page('Pantalla MIDI', 'SISTEMA · GLBL (PÁG. 2)', 'MIDI',
                           'Canal de cada pista, entrada, clock y MIDI learn, por USB y por el jack TRS.', k, screen, [
                               ('K1 / K2', 'Elige la opción y cambia su valor'),
                               ('Clock', 'Interno, enviar o seguir a otro equipo'),
                               ('MIDI learn', 'Mové una perilla y después la del controlador'),
                               ('mantener OCT–', 'Borra lo aprendido'),
                               ('GLBL', 'Pasa a Ajustes'),
                               ('HOME', 'Vuelve al Tema'),
                           ]))

# Ajustes -------------------------------------------------------------------
screen = '\n'.join([
    head(k, 'Ajustes', 'ring', ['Firmware v0.1', '']),
    kv([('Metrónomo', 'Nivel 40'), ('Cuenta antes de grabar', '1 compás'), ('Afinación', '440 Hz'), ('Apagar pantalla', '5 min'), ('Perillas', 'Aceleradas'), ('Audio por USB', '48 kHz'), ('Acerca de', 'v0.1')], k, 0),
    hints([('K1', 'Elegir'), ('K2', 'Cambiar'), ('GLBL', 'Siguiente'), ('HOME', 'Tema')]),
])
write('Ajustes.dc.html', page('Pantalla Ajustes', 'SISTEMA · GLBL (PÁG. 3)', 'Ajustes',
                              'Metrónomo, afinación, pantalla, perillas y audio por USB. Se guardan solos.', k, screen, [
                                  ('K1 / K2', 'Elige la opción y cambia su valor'),
                                  ('Metrónomo', 'Nivel y si suena solo al grabar'),
                                  ('Audio por USB', 'Para grabar en la compu'),
                                  ('Acerca de', 'Versión y licencias (GPL-3)'),
                                  ('GLBL', 'Pasa a Samples'),
                                  ('HOME', 'Vuelve al Tema'),
                              ]))

# Samples -------------------------------------------------------------------
smp = [('bombo_lofi', '24 KB'), ('caja_cinta', '31 KB'), ('voz_ah', '88 KB'), ('cuerda_pulsada', '120 KB'), ('ruido_vinilo', '64 KB')]
screen = '\n'.join([
    head(k, 'Samples', 'ring', ['12 samples', 'Backup: hace 2 días']),
    f'<div style="display: flex; flex-direction: column; gap: 6px; padding: 0 4px 6px"><div style="display: flex; justify-content: space-between; font-size: 13px; font-weight: 700; color: {DIM}"><span>Memoria</span><span>620 / 1000 KB</span></div>'
    f'<span style="height: 4px; background: #2E2E2E"><span style="display: block; height: 4px; width: 62%; background: {c}"></span></span></div>',
    kv(smp, k, 2),
    hints([('K1', 'Elegir'), ('OCT+', 'Escuchar'), ('MANT OCT–', 'Borrar'), ('USB', 'Subir')]),
])
write('Samples.dc.html', page('Pantalla Samples', 'SISTEMA · GLBL (PÁG. 4)', 'Samples y respaldo',
                              'Qué samples hay cargados y cuánta memoria queda. Subir samples y hacer backup se hace desde el editor web por USB.', k, screen, [
                                  ('K1', 'Elige un sample'),
                                  ('OCT+', 'Lo escucha'),
                                  ('mantener OCT–', 'Lo borra, con confirmación'),
                                  ('Editor web (USB)', 'Subir samples y hacer backup'),
                                  ('GLBL', 'Vuelve a Mezcla'),
                                  ('HOME', 'Vuelve al Tema'),
                              ]))
