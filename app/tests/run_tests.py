#!/usr/bin/env python3
"""Bebux: the test run in the host simulator (build first: python3 base/tools/build.py app --host).

  python3 app/tests/run_tests.py [outdir]

1. every sound: the 8 circuits, the 8 pedals and Felucca's 62 presets, one note each: it sounds, it stays finite,
   it does not clip
2. recording: notes played at known times with REC, on each grid (1/4 .. 1/32): where they land
3. a song: four instruments, three sections, an arrangement of four changes, played through; the sections follow,
   the sound never drops out, the song survives a save and a reboot
4. the tempo: the metronome's clicks, from the audio: how even the steps are
5. the screen: the pixels each action redraws, and what that costs on the FM-1 (240x240, 16 bits, SPI at 12 MHz)
"""
import array, math, os, re, subprocess, sys, wave

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HOST = os.path.join(ROOT, 'app', 'build', 'host', 'bebux_host')
OUT = sys.argv[1] if len(sys.argv) > 1 else '/tmp/bebux-tests'
os.makedirs(OUT, exist_ok=True)
WK = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26]    # white keys: F3 .. G5
BK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25]                       # black keys
SPI_US_PER_PX = 16 / 12.0                                            # 2 bytes a pixel at 12 Mbit/s
report = []
fails = 0


def run(name, lines):
    path = os.path.join(OUT, name + '.txt')
    open(path, 'w').write('\n'.join(lines) + '\n')
    r = subprocess.run([HOST, path, OUT], capture_output=True, text=True, timeout=600)
    return r.stdout + r.stderr


def got(out):
    """the values of 'expect X -999' lines, in order"""
    return [int(m) for m in re.findall(r'FAIL expect \S+ == -999, got (-?\d+)', out)]


def audio(name):
    w = wave.open(os.path.join(OUT, name))
    a = array.array('h')
    a.frombytes(w.readframes(w.getnframes()))
    return a, w.getframerate(), w.getnchannels()


def stats(a):
    if not a:
        return 0.0, 0.0
    pk = max(abs(x) for x in a) / 32767
    rms = math.sqrt(sum(x * x for x in a) / len(a)) / 32767
    return pk, rms


def say(line):
    print(line)
    report.append(line)


def check(ok, what):
    global fails
    if not ok:
        fails += 1
    say(('  ok   ' if ok else '  FAIL ') + what)


def home(key):
    return ['press HOME', 'tapkey %d 100' % BK[key], 'release HOME', 'wait 250']


# ------------------------------------------------------------------ 1. sounds ---
def test_sounds():
    say('1. Every sound: one note each (C4, the drums their kick)')
    lists = [('CIRCUITOS', 8), ('PEDALES', 8), ('FELUCCA', 62)]
    lines = ['wait 500', 'turn ALGO 3'] + home(3)               # P4, Instrumento
    names = []
    for li, (lname, n) in enumerate(lists):
        lines += ['tap OCT-', 'tap OCT-', 'tap OCT-'] + ['tap OCT+'] * li + ['wait 200']
        for i in range(n):
            if i == 0:
                lines += ['turn SELECT 1', 'wait 100', 'turn SELECT -1']
            else:
                lines += ['turn SELECT 1']
            f = 's_%s_%02d.wav' % (lname, i)
            names.append((lname, i, f))
            lines += ['wait 250', 'wav ' + f, 'key 7 down 100', 'wait 500', 'key 7 up', 'wait 900', 'wavstop']
    out = run('t1_sounds', lines)
    silent, clip, bad = [], [], []
    for lname, i, f in names:
        a, sr, ch = audio(f)
        pk, rms = stats(a)
        if pk < 0.003:
            silent.append('%s %d' % (lname, i + 1))
        if pk > 0.995:
            clip.append('%s %d' % (lname, i + 1))
    check(not silent, 'all %d sounds sound%s' % (len(names), '' if not silent else ': silent ' + ', '.join(silent)))
    check(not clip, 'none clips%s' % ('' if not clip else ': ' + ', '.join(clip)))
    m = re.search(r'render ([\d.]+)% of real time', out)
    say('     (host: the render took %s%% of real time)' % (m.group(1) if m else '?'))


# --------------------------------------------------------------- 2. recording ---
def test_recording():
    say('2. Recording: REC, then notes at known times, on each grid (120 BPM: a step 125 ms, 1/32 62.5 ms)')
    # times after REC (ms) and where they belong, in 64ths of the bar (a 1/16 step is 4)
    lats = []
    hits = [0, 62, 125, 190, 250, 312, 440, 500, 560, 690, 750, 875, 940, 1000, 1125, 1190]
    for g, gname in enumerate(['1/4', '1/8', '1/16', '1/32']):
        u = [16, 8, 4, 2][g]
        lines = ['wait 500', 'turn ALGO 4']                       # P5
        lines += ['tap REC', 'wait 50', 'turn K1 -9', 'turn K2 -200', 'turn K2 80', 'turn K4 -9', 'turn K4 %d' % g]
        lines += ['tap PLAY', 'tap PLAY']                         # (stopped and started again: the bar from 0)
        lines += ['expect rec -999']
        t = 0
        for h in hits:
            lines += ['wait %d' % max(1, h - t), 'expect pos64 -999', 'key 7 down 100', 'wait 30', 'key 7 up',
                      'expect rec_raw -999', 'expect rec_step -999', 'expect rec_late -999']
            t = h + 30
        out = run('t2_rec_%d' % g, lines)
        vals = got(out)
        rec = vals[0] if vals else 0
        quad = [vals[1 + 4 * i: 5 + 4 * i] for i in range(len(hits))]
        wanted, pairs, lat = [], [], []
        for p, raw, st, lt in quad:       # where the sequencer was as the key went down, rounded to the grid
            q = int(p / 100 / u + 0.5) * u % 64
            wanted.append((q // 4, 1 if q % 4 >= 2 else 0))
            pairs.append((st, lt))
            lat.append(((raw - p) % 6400) / 100 * 31.25)   # 64ths -> ms at 120 BPM
        lats.extend(lat)
        # the firmware is right when the note lands on the grid point nearest to where it was registered; a note
        # played within the input's latency before a grid line may land past it (a hand would hear it there too)
        firm = []
        for p, raw, st, lt in quad:
            q = int(raw / 100 / u + 0.5) * u % 64
            firm.append((q // 4, 1 if q % 4 >= 2 else 0))
        exact = sum(1 for a, b in zip(pairs, wanted) if a == b)
        right = sum(1 for a, b in zip(pairs, firm) if a == b)
        check(rec == 1 and right == len(hits),
              'grid %-4s: %d of %d notes on the grid point nearest to the key; %d where the hand pressed%s' %
              (gname, right, len(hits), exact, '' if exact == len(hits) else
               ' (%d pressed within the latency before a grid line, one grid unit later)' % (len(hits) - exact)))
    say('     from the key going down to the note recorded: %.1f ms on average, %.1f ms at most (in the simulator)' %
        (sum(lats) / len(lats), max(lats)))


# -------------------------------------------------------------------- 3. song ---
def toggle_steps(steps):
    return ['tapkey %d 100' % WK[s] for s in steps]


def test_song():
    say('3. A song: four instruments, three sections, the arrangement A A B B C A')
    L = ['wait 500']
    # P3 Felucca FM6 TINE EP, P4 PHYS MARIMBA, P5 VOICE CHOIR (P1 BONK, P2 LAVA already)
    def felucca(trk, idx):
        return ['turn ALGO -9', 'turn ALGO %d' % trk] + home(3) + ['tap OCT+', 'tap OCT+', 'wait 100',
                'turn SELECT 1', 'turn SELECT -1', 'turn SELECT %d' % idx, 'wait 200']
    L += felucca(2, 37) + felucca(3, 50) + felucca(4, 58)   # FM6 TINE EP, PHYS MARIMBA, VOICE CHOIR AAH
    L += ['tap HOME', 'wait 100', 'turn K1 -200', 'turn K1 78']    # 118 BPM
    # section A: P3 and P4 on top of the drums and the bass
    L += ['tap SEQ', 'wait 100']                                  # Sección A
    L += ['turn ALGO -9', 'turn ALGO 2'] + toggle_steps([0, 6, 10])
    L += ['turn ALGO 1'] + toggle_steps([0, 2, 4, 6, 8, 10, 12, 14])
    # section B: drums, bass, the choir
    L += ['tap SEQ', 'wait 100']                                  # (a press on Sección: the next one, B)
    L += ['turn ALGO -9'] + toggle_steps([0, 4, 8, 12, 2, 6, 10, 14])
    L += ['turn ALGO 1'] + toggle_steps([0, 3, 8, 11])
    L += ['turn ALGO 3'] + toggle_steps([0, 8])
    # section C: a breakdown, marimba and choir
    L += ['tap SEQ', 'wait 100']
    L += ['turn ALGO -9', 'turn ALGO 3'] + toggle_steps([0, 3, 6, 9, 12])
    L += ['turn ALGO 1'] + toggle_steps([0])
    L += ['tap SEQ', 'tap SEQ', 'wait 100']                        # back to A
    # the arrangement: A A B B C A, song mode
    L += home(0)
    prev = 0
    for sec in [0, 0, 1, 1, 2, 0]:
        L += ['turn SELECT 20', 'turn K2 1']                       # "+ add" (the last row): a block like the last
        if (sec - prev) % 4:
            L += ['turn K2 %d' % ((sec - prev) % 4)]
        prev = sec
    L += ['turn K4 1', 'wait 100', 'expect count -999']
    # play it through, the section every half second
    L += ['tap HOME', 'wav song.wav', 'tap PLAY']
    for _ in range(28):
        L += ['wait 500', 'expect sec -999']
    L += ['tap PLAY', 'wait 800', 'wavstop']
    # a performance effect and a mute while it plays, then save, reboot and count again
    L += ['tap PLAY'] + home(5) + ['key %d down 100' % WK[1], 'wait 600', 'key %d up' % WK[1], 'tapkey %d 100' % BK[0], 'wait 400', 'tap PLAY']
    L += ['tap SAVE', 'wait 100', 'tap OCT+', 'wait 300', 'expect dirty -999', 'reboot', 'wait 1500', 'expect count -999']
    out = run('t3_song', L)
    v = got(out)
    count0, secs, dirty, count1 = v[0], v[1:29], v[29], v[30]
    say('     notes in the song: %d; the sections heard, every 0.5 s: %s' % (count0, ''.join('ABCD'[s] for s in secs)))
    seq = []
    for s in secs:
        if not seq or seq[-1] != s:
            seq.append(s)
    check(seq[:5] == [0, 1, 2, 0] or seq[:4] == [0, 1, 2, 0], 'the arrangement plays A, B, C, then A again (%s)' % ''.join('ABCD'[s] for s in seq))
    a, sr, ch = audio('song.wav')
    mono = [(a[i] + a[i + 1]) / 2 for i in range(0, len(a) - 1, 2)]
    win = sr // 10
    rms = [math.sqrt(sum(x * x for x in mono[i:i + win]) / win) / 32767 for i in range(0, len(mono) - win, win)]
    playing = rms[2:-10]
    drop = [i for i, r in enumerate(playing) if r < 0.00003]   # digital silence: a real dropout, not a quiet bar
    pk, _ = stats(a)
    check(not drop, 'no dropout in %.1f s of song (the quietest 0.1 s: %.4f rms)' % (len(playing) / 10, min(playing)))
    check(pk < 0.995, 'no clipping (peak %.2f)' % pk)
    check(dirty == 0 and count1 == count0, 'saved, verified, and back after a reboot (%d notes before, %d after)' % (count0, count1))
    m = re.search(r'render ([\d.]+)% of real time', out)
    say('     (host: the render took %s%% of real time with four instruments and the effects)' % (m.group(1) if m else '?'))


# ------------------------------------------------------------------- 4. tempo ---
def test_tempo():
    say('4. Tempo: the metronome at 120 BPM, its clicks found in the audio')
    # Mezcla: every track muted (the black keys), then Ajustes: Metrónomo ON, then 120 BPM on Tema
    run('t4_tempo', ['wait 300', 'tap GLO', 'wait 100'] + ['tapkey %d 100' % BK[i] for i in range(5)] +
        ['tap GLO', 'tap GLO', 'wait 100', 'turn K1 -9', 'turn K2 1', 'tap HOME', 'turn K1 -200', 'turn K1 80',
         'wait 100', 'wav click.wav', 'tap PLAY', 'wait 8200', 'tap PLAY', 'wavstop'])
    a, sr, ch = audio('click.wav')
    mono = [abs(a[i]) for i in range(0, len(a), ch)]
    onsets, last = [], -sr
    thr = max(mono) * 0.3
    for i, x in enumerate(mono):
        if x > thr and i - last > sr * 0.2:
            onsets.append(i)
            last = i
    iv = [(b - a) / sr * 1000 for a, b in zip(onsets, onsets[1:])]
    if len(iv) >= 4:
        mean = sum(iv) / len(iv)
        jit = max(abs(x - mean) for x in iv)
        check(abs(mean - 500) < 1.0 and jit < 1.0, '%d beats, %.2f ms apart (500 expected), worst %.2f ms off' % (len(iv), mean, jit))
    else:
        check(False, 'the clicks were not found (%d)' % len(onsets))


# ------------------------------------------------------------------ 5. screen ---
def test_screen():
    say('5. The screen: pixels redrawn per action, and the time on the FM-1 (SPI 12 MHz; drawing not counted)')
    acts = [('a knob on Circuito', ['tap EDIT', 'wait 200', 'expect px -999', 'turn K1 1', 'wait 100', 'expect px -999']),
            ('a knob on Filtro (the curve)', ['tap EDIT', 'wait 200', 'expect px -999', 'turn K1 1', 'wait 100', 'expect px -999']),
            ('a list row (Instrumento)', home(3) + ['expect px -999', 'turn SELECT 1', 'wait 400', 'expect px -999']),
            ('a screen change (HOME)', ['tap HOME', 'wait 200', 'expect px -999', 'tap SEQ', 'wait 100', 'expect px -999']),
            ('a note recorded (Grabar)', ['tap REC', 'wait 300', 'expect px -999', 'key 7 down 100', 'wait 30', 'key 7 up', 'wait 60', 'expect px -999']),
            ('a bar playing on Grabar (16 steps)', ['wait 300', 'expect px -999', 'wait 2000', 'expect px -999'])]
    L = ['wait 500']
    for name, a in acts:
        L += a
    out = run('t5_screen', L)
    v = got(out)
    for i, (name, a) in enumerate(acts):
        px = v[2 * i + 1]
        if 'bar playing' in name:
            say('     %-36s %6d px  %5.0f ms a bar (%.0f ms a step)' % (name, px, px * SPI_US_PER_PX / 1000, px * SPI_US_PER_PX / 16000))
        else:
            say('     %-36s %6d px  %5.1f ms' % (name, px, px * SPI_US_PER_PX / 1000))


def test_backup():
    """backup and restore (app/tests/backup.txt): the song to a file and back, refused while playing or damaged"""
    say('6. Backup and restore')
    here = os.path.dirname(os.path.abspath(__file__))
    r = subprocess.run([HOST, os.path.join(here, 'backup.txt'), OUT], capture_output=True, text=True, timeout=600)
    out = r.stdout + r.stderr
    n_ok, n_fail = len(re.findall(r'^\s+ok ', out, re.M)), len(re.findall(r'FAIL', out))
    check(n_fail == 0 and n_ok == 11, 'backup, restore, refused while playing, a damaged file changes nothing '
                                      '(%d of 11 checks)' % n_ok)


if __name__ == '__main__':
    for t in (test_sounds, test_recording, test_song, test_tempo, test_screen, test_backup):
        try:
            t()
        except Exception as e:
            fails += 1
            say('  FAIL %s: %s' % (t.__name__, e))
    say('%s' % ('ALL PASSED' if not fails else '%d FAILED' % fails))
    open(os.path.join(OUT, 'report.txt'), 'w').write('\n'.join(report) + '\n')
    sys.exit(1 if fails else 0)
