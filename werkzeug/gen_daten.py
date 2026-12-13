# Liest die Regie des Musikvideos „Bevor ich nichts mehr fühle“ (video.html + mv/60-regie.js)
# und schreibt src/gen_daten.h: Schnittliste, Liedzeilen mit Wortzeiten, Hüllkurven, Ereignisse.
import json, math, re, sys
from pathlib import Path

MV = Path(sys.argv[1] if len(sys.argv) > 1 else 'D:/Projekte/musikvideo/bevor-ich-nichts-mehr-fuehle')
OUT = Path(__file__).resolve().parent.parent / 'src' / 'gen_daten.h'

zeilen = (MV / 'video.html').read_text(encoding='utf-8').split('\n')
D = {}
for s in zeilen:
    m = re.match(r'const (MUSIK|LIPPEN|INTRO|EREIGNIS)=(\{.*\});?\s*$', s)
    if m:
        D[m.group(1)] = json.loads(m.group(2))
MUSIK, LIPPEN, INTRO, EV = D['MUSIK'], D['LIPPEN'], D['INTRO'], D['EREIGNIS']
BEAT = 60 / MUSIK['bpm']; BEAT0 = MUSIK['erster']
Z = LIPPEN['zeilen']

def jround(x): return math.floor(x + .5)
def kamBeat(t): return BEAT0 + jround((t - BEAT0) / (BEAT / 2)) * (BEAT / 2)
def kamStotter(a, b, names, step, o=None):
    out = []; t = a; i = 0
    while t < b - step * .5:
        out.append([t, names[i % len(names)], o or {}]); t += step; i += 1
    return out
def kamRefrain(a, b, faces, ins):
    out = []; L = [z for z in Z if z['t0'] >= a - .05 and z['t0'] < b]
    for i, z in enumerate(L):
        f = faces[i % len(faces)]; out.append([z['t0'], f[0], f[1] if len(f) > 1 else {}])
        t1 = L[i + 1]['t0'] if i + 1 < len(L) else b; k = ins[i % len(ins)]
        if not k: continue
        ti = kamBeat(t1 - k[2] * BEAT)
        while ti > t1 - .3: ti -= BEAT / 2
        if ti - z['t0'] < 1.2: continue
        if k[0] == '*': out += kamStotter(ti, t1, k[1], BEAT / k[3])
        else: out.append([ti, k[0], k[1] or {}])
    return out

# --- Schnittliste: aus mv/60-regie.js übernommen (JS-Syntax nach Python umgeschrieben) ---
src = (MV / 'mv' / '60-regie.js').read_text(encoding='utf-8')
cs = src[src.index('const CUTS=[') + len('const CUTS=['):src.index('].sort((a,b)=>a[0]-b[0])')]
cs = re.sub(r'//[^\n]*', '', cs)
cs = cs.replace('...', '*')
cs = re.sub(r'([{,])\s*([a-zA-Z_]\w*)\s*:', r'\1"\2":', cs)
cs = cs.replace('null', 'None').replace('BEAT/4', '(BEAT/4)').replace('BEAT/2', '(BEAT/2)')
CUTS = eval('[' + cs + ']', {'kamRefrain': kamRefrain, 'kamStotter': kamStotter, 'BEAT': BEAT})
CUTS.sort(key=lambda c: c[0])

isrc = (MV / 'mv' / '65-intro.js').read_text(encoding='utf-8')
m = re.search(r'const VS_SCHNITTE=(\[.*?\]\]);', isrc, re.S)
VS = json.loads(m.group(1).replace("'", '"'))

SHOTS = sorted({c[1] for c in CUTS}) + sorted({c[1] for c in VS})
OPT = ['a0', 'w', 'dir', 'u', 'p0', 'fov', 'r', 'roll', 'crash', 'acc', 'whip']

def cstr(s):
    b = s.encode('cp437', 'replace')
    return '"' + ''.join(chr(c) if 32 <= c < 127 and c not in (34, 92) else '\\%03o' % c for c in b) + '"'

o = ['/* erzeugt von werkzeug/gen_daten.py – nicht von Hand ändern */']
o.append('#define BEAT %.6ff\n#define BEAT0 %.6ff\n#define IV %.2ff' % (BEAT, BEAT0, INTRO['vor']))
o.append('enum { ' + ', '.join('K_' + s for s in SHOTS) + ', K_ANZAHL };')
o.append('typedef struct { float t; int k; float o[%d]; unsigned short hat; } Schnitt;' % len(OPT))
o.append('/* Optionen: ' + ' '.join(OPT) + '; hat = Bitmaske gesetzter Optionen */')
def schnitt(t, n, op):
    v = []; hat = 0
    for i, k in enumerate(OPT):
        if k in op: v.append('%.4ff' % float(op[k])); hat |= 1 << i
        else: v.append('0')
    return '{%.4ff,K_%s,{%s},%d}' % (t, n, ','.join(v), hat)
o.append('static const Schnitt CUTS[] = {')
o += ['  ' + schnitt(c[0], c[1], c[2] if len(c) > 2 and c[2] else {}) + ',' for c in CUTS]
o.append('};\n#define N_CUTS %d' % len(CUTS))
o.append('static const Schnitt VSCUTS[] = {')
o += ['  ' + schnitt(c[0], c[1], {}) + ',' for c in VS]
o.append('};\n#define N_VSCUTS %d' % len(VS))
o.append('static const char *const KNAME[] = {' + ','.join('"%s"' % s for s in SHOTS) + '};')

# --- Liedzeilen mit Wortzeiten (Hundertstel) ---
o.append('typedef struct { const char *w; short s, e; } Wort;')
o.append('typedef struct { short t0, t1, n, w0; } Zeile;')
W = []; ZL = []
for z in Z:
    ZL.append((jround(z['t0'] * 100), jround(z['t1'] * 100), len(z['woerter']), len(W)))
    for w in z['woerter']: W.append((w['w'], jround(w['s'] * 100), jround(w['e'] * 100)))
o.append('static const Wort WOERTER[] = {' + ','.join('{%s,%d,%d}' % (cstr(w), s, e) for w, s, e in W) + '};')
o.append('static const Zeile ZEILEN[] = {' + ','.join('{%d,%d,%d,%d}' % z for z in ZL) + '};')
o.append('#define N_ZEILEN %d' % len(ZL))
# Liedtext fuer Anleitung/Dave Box: Leerzeile bei Pausen ueber 3 s
_lt, _ende = [], None
for z in Z:
    if _ende is not None and z['t0'] - _ende > 3: _lt.append('')
    _lt.append(' '.join(w['w'] for w in z['woerter'])); _ende = z['t1']
(Path(__file__).resolve().parent.parent / 'daten' / 'liedtext.txt').write_text('\n'.join(_lt) + '\n', encoding='utf-8')

# --- Hüllkurven, 30 je Sekunde, 0..255 ---
def kurve(name, L):
    L = [max(0, min(255, jround(v * 255))) for v in L]
    o.append('static const unsigned char %s[%d] = {' % (name, len(L)))
    for i in range(0, len(L), 40): o.append(','.join(map(str, L[i:i + 40])) + ',')
    o.append('};')
kurve('K_LAUT', MUSIK['laut']); kurve('K_KICK', MUSIK['kick']); kurve('K_STIMME', MUSIK['stimme'])
for k in ('sub', 'wobble', 'chip', 'energie'): kurve('E_' + k.upper(), EV['kurven'][k])
o.append('#define N_KURVE %d' % len(MUSIK['laut']))

def paare(name, L):
    o.append('static const float %s[][2] = {%s};\n#define N_%s %d' % (name, ','.join('{%.3ff,%.3ff}' % (a, b) for a, b, *_ in L), name, len(L)))
paare('STUTTER', EV['stutter']); paare('RISER', EV['riser']); paare('CHIP', EV['chip']); paare('WOBBLE', EV['wobble'])
paare('VOLL', [a for a in EV['abschnitte'] if a[2] == 'voll'])
paare('RUHIG', [a for a in EV['abschnitte'] if a[2] == 'ruhig'])
o.append('static const float DROPS[] = {%s};\n#define N_DROPS %d' % (','.join('%.3ff' % d for d in EV['drops']), len(EV['drops'])))

OUT.write_text('\n'.join(o) + '\n', encoding='utf-8')
print('Schnitte', len(CUTS), 'Intro', len(VS), 'Einstellungen', len(SHOTS), 'Zeilen', len(ZL), 'Wörter', len(W))
print(' '.join(SHOTS))
