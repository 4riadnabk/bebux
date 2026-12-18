#!/usr/bin/env python3
"""Two interactive selector prototypes (A: the selector moves; B: fixed selector, the list slides, iPod-like)."""
import os
import gen3 as g

ITEMS = [('Metrónomo', '40'), ('Cuenta', '1 comp'), ('Afinación', '440 Hz'),
         ('Pantalla', '5 min'), ('Perillas', 'Rápidas'), ('Audio USB', '48 kHz'), ('Acerca de', '→'), ('Colores', '→')]


def proto(var):
    lang = ('<span style="display: flex; gap: 6px">'
            '<span style="width: 36px; height: 36px; border-radius: 50%; background: #000; color: #FFF; display: flex; align-items: center; justify-content: center; font-size: 20px; font-weight: 700">ES</span>'
            '<span style="width: 36px; height: 36px; box-sizing: border-box; border-radius: 50%; border: 2px solid #000; display: flex; align-items: center; justify-content: center; font-size: 20px; font-weight: 700">EN</span></span>')
    hdr = g.card('sistema', g.row(g.pill('Ajustes'), g.t('GLBL 3 / 4', 20)), h=68, pad='14px 20px')
    title = 'A · El selector se mueve' if var == 'A' else 'B · Selector fijo (iPod)'
    desc = ('El selector baja por la lista; la lista avanza recién al llegar al borde. Por cuadro se redibujan solo dos filas.'
            if var == 'A' else
            'El elegido queda siempre en el centro y la lista se mueve debajo, como el iPod. Por cuadro se redibuja toda la lista.')
    items_js = ','.join(f"['{a}','{b}']" for a, b in ITEMS)
    return f'''<!doctype html>
<html lang="es">
<head>
<meta charset="utf-8">
<title>Selector {var}</title>
<script src="./support.js"></script>
</head>
<body>
<x-dc>
<helmet>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link href="https://fonts.googleapis.com/css2?family=Inter:wght@300;400;500;600;700&amp;display=swap" rel="stylesheet">
<style>
body{{margin:0}}
a{{color:#E4E4E4}}a:hover{{color:#FFFFFF}}
</style>
</helmet>
<div style="width: 560px; height: 900px; box-sizing: border-box; padding: 40px; background: #111111; color: #EDEDED; font-family: 'Inter', sans-serif; display: flex; flex-direction: column; gap: 18px">
<div style="display: flex; flex-direction: column; gap: 6px">
<p style="margin: 0; font-size: 13px; font-weight: 600; letter-spacing: 0.06em; color: #E4E4E4">PROTOTIPO · SELECTOR</p>
<h1 style="margin: 0; font-size: 32px; font-weight: 600; letter-spacing: -0.02em; color: #FFFFFF">{title}</h1>
<p style="margin: 0; font-size: 15px; line-height: 1.45; color: #A3A3A3">{desc}</p>
</div>
<div style="position: relative; width: 480px; height: 480px; box-sizing: border-box; background: #000000; border-radius: 6px; overflow: hidden; outline: 1px solid #2A2A2A">
{g.status('AJUSTES', 'P2', '■ 1.1')}
{hdr}
<div style="position: relative; height: 266px; margin: 22px 26px 0; overflow: hidden">
<sc-for list="{{{{rows}}}}" as="r" hint-placeholder-count="8">
<div style="position: absolute; left: 0; right: 0; top: {{{{r.y}}}}px; height: 53px; display: flex; align-items: center; justify-content: space-between; color: {{{{r.color}}}}">
<span style="font-size: {{{{r.size}}}}px; font-weight: {{{{r.weight}}}}; letter-spacing: -0.02em; white-space: nowrap">{{{{r.label}}}}</span>
<span style="font-size: {{{{r.vsize}}}}px; font-weight: 400; white-space: nowrap">{{{{r.value}}}}</span>
</div>
</sc-for>
</div>
<div style="position: absolute; left: 26px; right: 26px; bottom: 12px; display: flex; justify-content: space-between; font-size: 20px; font-weight: 600; color: #A6A6A6"><span>K1 ELEGIR</span><span>K2 CAMBIAR</span></div>
</div>
<div style="display: flex; gap: 10px; align-items: center">
<button type="button" onClick="{{{{up}}}}" aria-label="Subir" style="width: 64px; height: 48px; border-radius: 999px; border: 2px solid #E4E4E4; background: transparent; color: #FFFFFF; font-size: 20px; font-family: inherit; cursor: pointer">▲</button>
<button type="button" onClick="{{{{down}}}}" aria-label="Bajar" style="width: 64px; height: 48px; border-radius: 999px; border: 2px solid #E4E4E4; background: transparent; color: #FFFFFF; font-size: 20px; font-family: inherit; cursor: pointer">▼</button>
<button type="button" onClick="{{{{toggleSim}}}}" style="flex: 1; height: 48px; border-radius: 999px; border: 2px solid #E4E4E4; background: {{{{simBg}}}}; color: {{{{simFg}}}}; font-size: 15px; font-weight: 600; font-family: inherit; cursor: pointer">{{{{simLabel}}}}</button>
</div>
<p style="margin: 0; font-size: 14px; line-height: 1.45; color: #C9C9C9">{{{{note}}}}</p>
</div>
</x-dc>
<script type="text/x-dc" data-dc-script data-props='{{"$preview":{{"width":560,"height":900}}}}'>
class Component extends DCLogic {{
  constructor(props) {{
    super(props);
    this.VAR = '{var}';
    this.ITEMS = [{items_js}];
    this.PITCH = 53; this.VIS = 5; this.DUR = {150 if var == 'A' else 180};
    this.state = {{ sel: 0, from: 0, t: 1, top: 0, fromTop: 0, sim: false }};
    this.raf = 0;
  }}
  componentWillUnmount() {{ cancelAnimationFrame(this.raf); }}
  reduced() {{
    try {{ return window.matchMedia('(prefers-reduced-motion: reduce)').matches; }} catch (e) {{ return false; }}
  }}
  move(d) {{
    const n = this.ITEMS.length;
    const s = Math.max(0, Math.min(n - 1, this.state.sel + d));
    if (s === this.state.sel) return;
    let top = this.state.top;
    if (s < top) top = s;
    if (s > top + this.VIS - 1) top = s - this.VIS + 1;
    cancelAnimationFrame(this.raf);
    this.setState({{ from: this.state.sel, sel: s, fromTop: this.state.top, top: top, t: this.reduced() ? 1 : 0 }});
    if (this.reduced()) return;
    const start = performance.now();
    const frameMs = this.state.sim ? (this.VAR === 'A' ? 16 : 66) : 0;
    let last = -1e9;
    const step = (now) => {{
      const t = Math.min(1, (now - start) / this.DUR);
      if (frameMs && t < 1 && now - last < frameMs) {{ this.raf = requestAnimationFrame(step); return; }}
      last = now;
      this.setState({{ t: t }});
      if (t < 1) this.raf = requestAnimationFrame(step);
    }};
    this.raf = requestAnimationFrame(step);
  }}
  renderVals() {{
    const S = this.state;
    const e = 1 - Math.pow(1 - S.t, 3);
    const grays = [255, 166, 122, 86, 60];
    const gray = (d) => grays[Math.min(d, 4)];
    const size = (d) => (d === 0 ? 46 : 40);
    const lerp = (a, b, k) => a + (b - a) * k;
    let scroll;
    if (this.VAR === 'B') {{
      const cl = (x) => Math.max(0, Math.min(this.ITEMS.length - this.VIS, x));
      scroll = lerp(cl(S.from - 2), cl(S.sel - 2), e);
    }} else {{
      scroll = S.sim ? S.top : lerp(S.fromTop, S.top, e);
    }}
    const rows = this.ITEMS.map((it, i) => {{
      const df = Math.abs(i - S.from), dt = Math.abs(i - S.sel);
      const moving = i === S.from || i === S.sel;
      let g;
      if (this.VAR === 'A' && S.sim && !moving) g = S.t < 1 ? gray(df) : gray(dt);
      else g = Math.round(lerp(gray(df), gray(dt), e));
      const sz = lerp(size(df), size(dt), e);
      const c = 'rgb(' + g + ',' + g + ',' + g + ')';
      return {{
        label: it[0], value: it[1], color: c,
        y: Math.round((i - scroll) * this.PITCH),
        size: sz.toFixed(1), vsize: (sz * 0.6).toFixed(1),
        weight: (e > 0.5 ? dt : df) === 0 ? 400 : 300,
      }};
    }});
    const fps = this.VAR === 'A' ? '~60' : '~15';
    return {{
      rows: rows,
      up: () => this.move(-1),
      down: () => this.move(1),
      toggleSim: () => this.setState({{ sim: !S.sim }}),
      simLabel: S.sim ? 'Velocidad del FM-1: ' + fps + ' cuadros/s' : 'Simular la velocidad del FM-1',
      simBg: S.sim ? '#E4E4E4' : 'transparent',
      simFg: S.sim ? '#000000' : '#FFFFFF',
      note: this.VAR === 'A'
        ? 'En el FM-1: dos filas por cuadro (~15 ms), unos 60 cuadros/s. El gris del resto cambia de una vez al final y el avance de la lista en el borde es un salto.'
        : 'En el FM-1: toda la lista por cuadro (~65 ms), unos 15 cuadros/s. Se ve el deslizamiento, pero a saltos.',
    }};
  }}
}}
</script>
</body>
</html>
'''


for v in 'AB':
    g.write(f'V2-Selector{v}.dc.html', proto(v))
print('ok2')
