#!/usr/bin/env python3
"""Menschenkoerper fuer AETHERIA: rechnet aus dem Grundnetz hm08 (CC0, siehe LIZENZ.txt) die Datei Source/AetheriaCore/Data/koerper.bin.

Bezug, einmalig in einem leeren Ordner (nie das Quellpaket, nichts daraus ausfuehren, es werden nur Daten gelesen):
  pip download --no-deps --only-binary=:all: anny==0.6.2 -d .
  sha256sum anny-*.whl     bad70bdc2be0dfa9880d60129c3a1339678f08f493184f637dc2825c3e27b8d2
  mkdir x && unzip -q anny-*.whl 'anny/data/mpfb2/*' 'anny/data/faceunits01/*' -d x
Aufruf (braucht numpy und Pillow, rund zwei Minuten):
  python3 -I Tools/koerper/netz.py x/anny/data Source/AetheriaCore/Data/koerper.bin [--merk zwischen.pkl]
Nur mpfb2 und faceunits01 sind CC0. Alles andere im Rad bleibt draussen.

Achsen der Quelle: Dezimeter, x links, y oben, z vorn. Achsen des Spiels: Meter, +X vorn, +Y rechts, +Z oben (Spiegelung, darum drehen sich die Dreiecke um).
Das Netz ist spiegelgleich: Die Datei enthaelt nur Mittellinie und linke Haelfte, der Kern spiegelt.
"""
import sys, os, json, gzip, pickle, time, struct, math, heapq, collections
import numpy as np

Q, ZIEL = sys.argv[1], sys.argv[2]
MERK = sys.argv[sys.argv.index('--merk') + 1] if '--merk' in sys.argv else None
SCHAU = sys.argv[sys.argv.index('--schau') + 1] if '--schau' in sys.argv else None  # legt Zwischenwerte als npz ab
M = Q + '/mpfb2/'
T0 = time.time()
def sage(*a): print('%5.1f s ' % (time.time() - T0), *a, flush=True)

# ------------------------------------------------------------------ Regler: Ziele der Quelle mit Anteil bei vollem Ausschlag. @ steht fuer beide Seiten
STIL = [  # Handschrift des Spiels, steckt fest im Grundnetz: wache Augen, klare Flaechen, kraeftige Haende
    ('eyes/@-eye-scale-incr', .75), ('eyes/@-eye-height2-incr', .10), ('cheek/@-cheek-bones-incr', .22), ('chin/chin-bones-incr', .15),
    ('mouth/mouth-upperlip-volume-incr', .22), ('mouth/mouth-lowerlip-volume-incr', .15), ('hands/@-hand-scale-incr', .10), ('nose/nose-volume-decr', .15)]
STIL_SEX = [  # dazu je Geschlecht: + Mann, - Frau
    ('eyes/@-eye-scale-incr', -.18), ('chin/chin-width-incr', .12), ('eyebrows/eyebrows-trans-forward', .05), ('mouth/mouth-upperlip-volume-incr', -.15), ('torso/torso-vshape-incr', .20)]
IDEAL = .35  # Anteil der gefaelligen Koerperverhaeltnisse
def paar(p, k=1., k2=None): return [(p + '-incr', k)], [(p + '-decr', k if k2 is None else k2)]
REGLER = {
    'Schultern': ([('torso/measure-shoulder-dist-incr', .9), ('torso/torso-vshape-incr', .55)], [('torso/measure-shoulder-dist-decr', .9), ('torso/torso-vshape-decr', .55)]),
    'Brust': ([('torso/measure-bust-circ-incr', .8), ('torso/torso-muscle-pectoral-incr', .5)], [('torso/measure-bust-circ-decr', .8), ('torso/torso-muscle-pectoral-decr', .5)]),
    'Taille': ([('torso/measure-waist-circ-incr', .8)], [('torso/measure-waist-circ-decr', .8)]),
    'Huefte': ([('hip/hip-scale-horiz-incr', .8), ('torso/measure-hips-circ-incr', .4)], [('hip/hip-scale-horiz-decr', .8), ('torso/measure-hips-circ-decr', .4)]),
    'Bauch': ([('stomach/stomach-pregnant-incr', .55), ('stomach/stomach-tone-decr', .4)], [('stomach/stomach-tone-incr', .9), ('stomach/stomach-pregnant-decr', .3)]),
    'Gesaess': paar('buttocks/buttocks-volume'),
    'Arme': ([('arms/measure-upperarm-length-incr', .7), ('arms/measure-lowerarm-length-incr', .7)], [('arms/measure-upperarm-length-decr', .7), ('arms/measure-lowerarm-length-decr', .7)]),
    'Beine': ([('legs/upperlegs-height-incr', .8), ('legs/lowerlegs-height-incr', .8)], [('legs/upperlegs-height-decr', .8), ('legs/lowerlegs-height-decr', .8)]),
    'Haende': paar('hands/@-hand-scale', .8), 'Fuesse': paar('feet/@-foot-scale', .8),
    'Hals': ([('neck/neck-scale-vert-incr', .9)], [('neck/neck-scale-vert-decr', .9)]),
    'Nacken': ([('neck/measure-neck-circ-incr', .8), ('neck/neck-back-scale-depth-incr', .4)], [('neck/measure-neck-circ-decr', .8), ('neck/neck-back-scale-depth-decr', .4)]),
    'Gesicht': ([('head/head-square', .75), ('chin/chin-bones-incr', .5)], [('head/head-round', .8), ('cheek/@-cheek-volume-incr', .35)]),
    'Kopfbreite': paar('head/head-scale-horiz', .6),
    'Stirn': ([('forehead/forehead-scale-vert-incr', .42), ('forehead/forehead-trans-forward', .45)], [('forehead/forehead-scale-vert-decr', .6), ('forehead/forehead-trans-backward', .5)]),
    'Kiefer': ([('chin/chin-bones-incr', 1.), ('head/head-triangular', .35)], [('chin/chin-bones-decr', 1.), ('head/head-invertedtriangular', .6)]),
    'Kinn': paar('chin/chin-width', .55, 1.), 'KinnLaenge': paar('chin/chin-height', .5, .65), 'KinnVor': paar('chin/chin-prominent', .75),
    'Wangen': ([('cheek/@-cheek-volume-incr', .7)], [('cheek/@-cheek-volume-decr', .8), ('cheek/@-cheek-inner-decr', .4)]), 'Wangenknochen': paar('cheek/@-cheek-bones', .55, .9),
    'NaseBreite': paar('nose/nose-scale-horiz', .9), 'NaseLaenge': paar('nose/nose-scale-vert', .75), 'NaseTiefe': paar('nose/nose-scale-depth', .8, .75),
    'NaseHoecker': ([('nose/nose-hump-incr', .9), ('nose/nose-curve-convex', .4)], [('nose/nose-hump-decr', .9), ('nose/nose-curve-concave', .5)]),
    'NaseSpitze': ([('nose/nose-point-up', .8)], [('nose/nose-point-down', .5)]), 'NasenFluegel': ([('nose/nose-nostrils-width-incr', .65), ('nose/nose-flaring-incr', .4)], [('nose/nose-nostrils-width-decr', 1.), ('nose/nose-flaring-decr', .5)]),
    'AugenGroesse': paar('eyes/@-eye-scale', 1.15, 1.), 'AugenAbstand': ([('eyes/@-eye-trans-out', .85)], [('eyes/@-eye-trans-in', .8)]),
    'AugenWinkel': ([('eyes/@-eye-corner2-up', 1.1)], [('eyes/@-eye-corner2-down', 1.)]), 'AugenLage': ([('eyes/@-eye-trans-up', .65)], [('eyes/@-eye-trans-down', .65)]),
    'AugenForm': ([('eyes/@-eye-height2-incr', .5), ('eyes/@-eye-height1-incr', .3), ('eyes/@-eye-height3-incr', .3)], [('eyes/@-eye-height2-decr', .8), ('eyes/@-eye-height1-decr', .3), ('eyes/@-eye-eyefold-down', .4)]),
    'Brauen': ([('eyebrows/eyebrows-angle-up', .8)], [('eyebrows/eyebrows-angle-down', .55)]), 'BrauenLage': ([('eyebrows/eyebrows-trans-up', 1.)], [('eyebrows/eyebrows-trans-down', .9)]),
    'BrauenWulst': ([('eyebrows/eyebrows-trans-forward', .35)], [('eyebrows/eyebrows-trans-backward', .7)]),
    'MundBreite': paar('mouth/mouth-scale-horiz', .85), 'MundLage': ([('mouth/mouth-trans-up', .65)], [('mouth/mouth-trans-down', .55)]),
    'Oberlippe': ([('mouth/mouth-upperlip-volume-incr', .9), ('mouth/mouth-upperlip-height-incr', .6)], [('mouth/mouth-upperlip-volume-decr', .9), ('mouth/mouth-upperlip-height-decr', .6)]),
    'Unterlippe': ([('mouth/mouth-lowerlip-volume-incr', .8), ('mouth/mouth-lowerlip-height-incr', .5)], [('mouth/mouth-lowerlip-volume-decr', .9), ('mouth/mouth-lowerlip-height-decr', .6)]),
    'Mundwinkel': ([('mouth/mouth-angles-up', .7)], [('mouth/mouth-angles-down', .6)]),
    'OhrGroesse': paar('ears/@-ear-scale', .9), 'OhrAbstand': paar('ears/@-ear-wing', .9, 1.), 'OhrSpitze': ([('ears/@-ear-shape-pointed', 1.), ('ears/@-ear-scale-vert-incr', .35)], [('ears/@-ear-shape-round', 1.), ('ears/@-ear-lobe-incr', .5)]),
}
# Mimik je Wert von Face (Body.h), aus den Einzelformen von faceunits01
MIMIK = {
    'blinkL': [('eyeBlinkLeft', 1.)], 'blinkR': [('eyeBlinkRight', 1.)], 'open': [('jawOpen', .72)],
    'smile+': [('mouthSmileLeft', .95), ('mouthSmileRight', .95), ('cheekSquintLeft', .45), ('cheekSquintRight', .45), ('mouthDimpleLeft', .25), ('mouthDimpleRight', .25)],
    'smile-': [('mouthFrownLeft', .9), ('mouthFrownRight', .9), ('mouthRollLower', .15)],
    'brow+': [('browInnerUp', .85), ('browOuterUpLeft', .9), ('browOuterUpRight', .9), ('eyeWideLeft', .55), ('eyeWideRight', .55)],
    'brow-': [('browDownLeft', .8), ('browDownRight', .8)],
    'anger': [('browDownLeft', 1.), ('browDownRight', 1.), ('noseSneerLeft', .55), ('noseSneerRight', .55), ('eyeSquintLeft', .35), ('eyeSquintRight', .35), ('mouthPressLeft', .5), ('mouthPressRight', .5), ('mouthFrownLeft', .25), ('mouthFrownRight', .25)],
    'lookUp': [('eyeLookUpLeft', 1.), ('eyeLookUpRight', 1.)], 'lookDown': [('eyeLookDownLeft', 1.), ('eyeLookDownRight', 1.)],
    'squint': [('eyeSquintLeft', 1.), ('eyeSquintRight', 1.), ('cheekSquintLeft', .8), ('cheekSquintRight', .8)],
    'round': [('mouthPucker', .75), ('mouthFunnel', .45)], 'worry': [('browInnerUp', 1.), ('browDownLeft', .10), ('browDownRight', .10)],
    'teeth': [('mouthUpperUpLeft', .8), ('mouthUpperUpRight', .8), ('mouthLowerDownLeft', .8), ('mouthLowerDownRight', .8), ('mouthStretchLeft', .3), ('mouthStretchRight', .3)],
}

# ------------------------------------------------------------------ Quelle lesen
def lies_quelle():
    V, VT, F, FT, G, g = [], [], [], [], [], ''
    for z in open(M + '3dobjs/base.obj'):
        t = z.split()
        if not t: continue
        if t[0] == 'v': V.append([float(x) for x in t[1:4]])
        elif t[0] == 'vt': VT.append([float(x) for x in t[1:3]])
        elif t[0] == 'g': g = t[1]
        elif t[0] == 'f': c = [x.split('/') for x in t[1:]]; F.append([int(x[0]) - 1 for x in c]); FT.append([int(x[1]) - 1 for x in c]); G.append(g)
    V, VT, F, FT, G = np.array(V), np.array(VT), np.array(F), np.array(FT), np.array(G); n = len(V)
    mir = np.arange(n)
    for z in open(M + 'mesh_metadata/hm08.mirror'):
        t = z.split()
        if len(t) >= 3 and t[0].isdigit(): mir[int(t[0])] = int(t[1])
    from PIL import Image
    uv = np.full((n, 2), np.nan)
    for f, t in zip(F[G == 'body'], FT[G == 'body']): uv[f] = VT[t]
    maske = {}
    for k in ('lips', 'ears', 'eyelids', 'face', 'fingernails', 'toenails', 'inside-mouth', 'aureolae', 'crotch'):
        im = np.asarray(Image.open(M + 'textures/mpfb_%s.jpg' % k).convert('L'), np.float32) / 255; h, w = im.shape; u = np.nan_to_num(uv)
        maske[k] = np.where(np.isnan(uv[:, 0]), 0, im[np.clip(((1 - u[:, 1]) * h).astype(int), 0, h - 1), np.clip((u[:, 0] * w).astype(int), 0, w - 1)]); maske[k] = np.maximum(maske[k], maske[k][mir])
    ziele = {}
    def ziel(name):
        p = M + 'targets/' + name + '.target.gz'; q = Q + '/faceunits01/targets/faceunits/' + name + '.target'; d = np.zeros((n, 3))
        with (gzip.open(p, 'rt') if os.path.exists(p) else open(q)) as h:
            for z in h:
                t = z.split()
                if t and t[0][0] != '#': d[int(t[0])] = [float(x) for x in t[1:4]]
        k = np.nonzero(np.abs(d).sum(1))[0]; ziele[name] = (k.astype(np.int32), d[k].astype(np.float32))
    namen = set()
    for a in ('female', 'male'):
        for r in ('caucasian', 'asian', 'african'): namen.add('macrodetails/%s-%s-young' % (r, a))
        namen |= {'macrodetails/caucasian-%s-old' % a, 'macrodetails/caucasian-%s-child' % a, 'macrodetails/universal-%s-child-averagemuscle-averageweight' % a, 'macrodetails/universal-%s-old-averagemuscle-averageweight' % a, 'macrodetails/proportions/%s-young-averagemuscle-averageweight-idealproportions' % a}
        namen |= {'macrodetails/universal-%s-young-%smuscle-%sweight' % (a, m, w) for m in ('min', 'average', 'max') for w in ('min', 'average', 'max')}
        namen |= {'macrodetails/height/%s-young-averagemuscle-averageweight-%sheight' % (a, h) for h in ('min', 'max')}
    for liste in [STIL, STIL_SEX] + [x for r in REGLER.values() for x in r] + list(MIMIK.values()):
        for p, _ in liste: namen |= {p.replace('@', 'l'), p.replace('@', 'r')} if '@' in p else {p}
    for x in sorted(namen): ziel(x)
    gew = json.load(open(M + 'rigs/standard/weights.game_engine.json'))['weights']; rig = json.load(open(M + 'rigs/standard/rig.game_engine.json')); gr = json.load(open(M + 'mesh_metadata/basemesh_vertex_groups.json'))
    return dict(V=V, F=F, G=G, mir=mir, maske=maske, ziele=ziele, gew=gew, rig=rig, gruppen={k: v[0] for k, v in gr.items() if k.startswith('joint-')})
if MERK and os.path.exists(MERK): S = pickle.load(open(MERK, 'rb'))
else:
    S = lies_quelle()
    if MERK: pickle.dump(S, open(MERK, 'wb'))
F, G, mir, maske = S['F'], S['G'], S['mir'], S['maske']; N = len(mir); FLIP = np.array([1., -1., 1.])
def ax(p): return np.stack([p[:, 2], -p[:, 0], p[:, 1]], 1) * .1
def sym(d): return (d + d[mir] * FLIP) * .5
def ziel(p, k=1.):
    d = np.zeros((N, 3))
    for q in ((p.replace('@', 'l'), p.replace('@', 'r')) if '@' in p else (p,)): i, x = S['ziele'][q]; d[i] += x
    return ax(d) * k
def summe(liste): return sum((ziel(p, k) for p, k in liste), np.zeros((N, 3)))
sage('Quelle gelesen', N, 'Punkte', len(S['ziele']), 'Ziele')

# ------------------------------------------------------------------ Formen: Grundnetz und Versatz je Regler
A = 'average'
def uni(g, a, m, w): return ziel('macrodetails/universal-%s-%s-%smuscle-%sweight' % (g, a, m, w))
def voll(g, a='young', m=A, w=A): return uni(g, a, m, w) + ziel('macrodetails/caucasian-%s-%s' % (g, a))
f0, m0 = voll('female'), voll('male'); Vx = ax(S['V'])
ideal = [ziel('macrodetails/proportions/%s-young-averagemuscle-averageweight-idealproportions' % g) for g in ('female', 'male')]
BASIS = Vx + (f0 + m0) / 2 + summe(STIL) + IDEAL * (ideal[0] + ideal[1]) / 2
R = collections.OrderedDict()
R['geschlecht'] = (m0 - f0) / 2 + summe(STIL_SEX) + IDEAL * (ideal[1] - ideal[0]) / 2
fa, ma = voll('female', 'old') - f0, voll('male', 'old') - m0
R['alter'], R['alter*g'] = (fa + ma) / 2, (ma - fa) / 2
for n, m, w in (('muskel+', 'max', A), ('muskel-', 'min', A), ('gewicht+', A, 'max'), ('gewicht-', A, 'min')):
    a, b = voll('female', m=m, w=w) - f0, voll('male', m=m, w=w) - m0; R[n], R[n + '*g'] = (a + b) / 2, (b - a) / 2
for m, mk in (('max', 'muskel+'), ('min', 'muskel-')):  # Ecke Muskel x Gewicht, sonst bis zehn Zentimeter falsch
    for w, wk in (('max', 'gewicht+'), ('min', 'gewicht-')):
        a = voll('female', m=m, w=w) - f0 - (R[mk] - R[mk + '*g']) - (R[wk] - R[wk + '*g']); b = voll('male', m=m, w=w) - m0 - (R[mk] + R[mk + '*g']) - (R[wk] + R[wk + '*g']); R[mk + 'x' + wk] = (a + b) / 2
fk, mk_ = voll('female', 'child'), voll('male', 'child'); R['kind'] = (fk + mk_) / 2 - (f0 + m0) / 2; R['kind*g'] = (mk_ - fk) / 2 - (m0 - f0) / 2
for k, s in (('+', 'max'), ('-', 'min')): R['Groesse' + k] = sum(ziel('macrodetails/height/%s-young-averagemuscle-averageweight-%sheight' % (g, s)) for g in ('female', 'male')) / 2
as_, af = [sum(ziel('macrodetails/%s-%s-young' % (r, g)) - ziel('macrodetails/caucasian-%s-young' % g) for g in ('female', 'male')) / 2 for r in ('asian', 'african')]
for n, d in (('ZuegeA', as_), ('ZuegeB', af)): R[n + '+'], R[n + '-'] = d * .85, d * -.4
for n, (p, m) in REGLER.items(): R[n + '+'], R[n + '-'] = summe(p), summe(m)
BASIS = sym(BASIS); BASIS[mir == np.arange(N), 1] = 0
for n in R: R[n] = sym(R[n])
# Gewichte der 53 Knochen
KN = list(S['gew']); W53 = np.zeros((N, len(KN)))
for b, k in enumerate(KN):
    for i, x in S['gew'][k]: W53[i, b] = x
W53 /= np.maximum(W53.sum(1, keepdims=True), 1e-9); K = {k: i for i, k in enumerate(KN)}
def wuerfel(name): a, b = S['gruppen'][name]; return list(range(a, b + 1))
def ende(k, e): q = S['rig'][k][e]; return list(q.get('vertex_indices') or []) if q['strategy'] == 'MEAN' else wuerfel(q['cube_name'])
def mitte(P, ix): return P[np.array(ix)].mean(0)
# eigene Formen: Kopf im Ganzen, langes Ohr
kopfw = W53[:, K['head']].copy(); kopfw[13380:15328] = np.maximum(kopfw[13380:15328], 1); hj = mitte(BASIS, ende('head', 'head')); kd = (BASIS - (hj + [.0, 0, -.01])) * kopfw[:, None]
for i in range(13606, 14598): kd[i] = 0
for nme, (a, b) in S['gruppen'].items():
    if any(s in nme for s in ('eye', 'jaw', 'mouth', 'tongue', 'head-2', 'lid')): kd[a:b + 1] = BASIS[a:b + 1] - hj - [0, 0, -.01]
R['Kopf+'], R['Kopf-'] = kd * .085, kd * -.075
ohr = np.nonzero((maske['ears'] > .3) & (BASIS[:, 1] < 0))[0]; P = BASIS + R['OhrSpitze+']; q = P[ohr]; unten = q[q[:, 2] < np.quantile(q[:, 2], .3)].mean(0); spitze = q[q[:, 2].argmax()]
r = np.clip(((P - unten) @ (spitze - unten)) / ((spitze - unten) @ (spitze - unten)), 0, 1.1) * np.clip(maske['ears'] * 1.4, 0, 1) * (BASIS[:, 1] < 0); d = r[:, None] ** 1.7 * np.array([-.030, -.014, .026])
for _ in range(3): pass
R['ohrlang'] = sym(d * 2)
# glatte Haut, wo Einzelheiten nichts verloren haben: Das Netz ist ueberall angezogen gedacht
nb = [set() for _ in range(N)]
for f in F:
    for a, b in zip(f, np.roll(f, -1)): nb[a].add(b); nb[b].add(a)
def ringe(k, n):
    k = set(k)
    for _ in range(n): k |= {j for i in k for j in nb[i]}
    return np.array(sorted(k))
def glatt(P, ix, n):
    P = P.copy(); L = [np.array(sorted(nb[i])) for i in ix]
    for _ in range(n): P[ix] = [P[l].mean(0) for l in L]
    return P
br = ringe(np.nonzero(maske['aureolae'] > .25)[0], 1); sch = ringe(np.nonzero(maske['crotch'] > .3)[0], 1)
def putz(P): return glatt(glatt(P, br, 60), sch, 4)
BASIS = putz(BASIS)
for n in R: R[n] = putz(R[n])
sage('Formen', len(R))
if SCHAU: pickle.dump(dict(BASIS=BASIS, R=R, F=F, G=G, mir=mir, maske=maske, W53=W53, KN=KN), open(SCHAU + '/formen.pkl', 'wb'))
