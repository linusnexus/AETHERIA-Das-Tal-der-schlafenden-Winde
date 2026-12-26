#!/usr/bin/env python3
"""Menschenkoerper fuer AETHERIA: rechnet aus dem Grundnetz hm08 (CC0, siehe LIZENZ.txt) die Datei Source/AetheriaCore/Data/koerper.bin.

Bezug, einmalig in einem leeren Ordner (nie das Quellpaket, nichts daraus ausfuehren, es werden nur Daten gelesen):
  pip download --no-deps --only-binary=:all: anny==0.6.2 -d .
  sha256sum anny-*.whl     bad70bdc2be0dfa9880d60129c3a1339678f08f493184f637dc2825c3e27b8d2
  mkdir x && unzip -q anny-*.whl 'anny/data/mpfb2/*' 'anny/data/faceunits01/*' -d x
Aufruf (braucht numpy und Pillow, rund zwei Minuten; mit --merk bleiben die Zwischenstaende liegen und ein zweiter Lauf dauert Sekunden):
  python3 -I Tools/koerper/netz.py x/anny/data Source/AetheriaCore/Data/koerper.bin [--merk zwischen]
Stufen: Quelle lesen -> Formen je Regler (halbe Figur, 0.1 mm genau) -> Gelenke, Helfer und Gesichtsknochen mit Gewichten (an Achsel und Leiste geglaettet)
-> Mimik (14 Kanaele auf 22 Gesichtsknochen) -> Masken, Gesichtskarte, Zonen -> drei Stufen des Netzes -> schlichtes Unterkleid aus der Huelle -> Datei.
Aufbau der Datei: Kennung AEK1, dann Abschnitte (Name 4 Zeichen, Laenge, Daten auf 4 Bytes aufgefuellt): KOPF ORTE SPIE GEWI DREI DECK MASK KART UVQU ZONE SAUM ZUSA FORM MIMI ANKE.
Gelesen wird sie in Source/AetheriaCore/Private/Body.cpp (parse). Wer hier etwas aendert, laesst danach Tools/run_tests.sh Koerper laufen.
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
    return dict(V=V, F=F, G=G, mir=mir, maske=maske, ziele=ziele, gew=gew, rig=rig, uv=np.nan_to_num(uv), gruppen={k: v[0] for k, v in gr.items() if k.startswith('joint-')})
def merke(name, rechne):  # Zwischenstaende, damit ein zweiter Lauf schnell ist
    if not MERK: return rechne()
    p = MERK + '.' + name
    if os.path.exists(p): return pickle.load(open(p, 'rb'))
    r = rechne(); pickle.dump(r, open(p, 'wb'), 4); return r
S = merke('quelle', lies_quelle)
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
def formen():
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
    P0 = Vx + (f0 + m0) / 2  # ungestylte Mitte: auf ihr sind die Mimikformen gebaut
    return dict(BASIS=BASIS, R=R, W53=W53, KN=KN, P0=P0)
T = merke('formen', formen); BASIS, R, W53, KN, P0 = T['BASIS'], T['R'], T['W53'], T['KN'], T['P0']
def wuerfel(name): a, b = S['gruppen'][name]; return np.arange(a, b + 1)
def ende(k, e): q = S['rig'][k][e]; return np.array(q.get('vertex_indices') or []) if q['strategy'] == 'MEAN' else wuerfel(q['cube_name'])
sage('Formen', len(R))

# ------------------------------------------------------------------ Punkte der Datei: Haut, Mund, Wimpern, Hilfsflaechen; dahinter Gelenke und Merkpunkte als Zusatzpunkte, sie wandern mit jeder Form
TEILE = [('haut', 0, 13380), ('zunge', 13380, 13606), ('zahn', 14992, 15128), ('wimper', 14742, 14992), ('hose', 15328, 18002), ('rock', 18002, 18722), ('kappe', 18722, 19150)]
ALT = np.concatenate([np.arange(a, b) for _, a, b in TEILE]); NP = len(ALT); NEU = np.full(N, -1); NEU[ALT] = np.arange(NP); NH = 13380
AB = {}; _o = 0
for _n, _a, _b in TEILE: AB[_n] = (_o, _o + _b - _a); _o += _b - _a
def flaechen(*g):  # Dreiecke in neuer Zaehlung; die Achsen spiegeln, darum (a, c, b)
    q = F[np.isin(G, g)]; t = np.concatenate([q[:, [0, 2, 1]], q[:, [0, 3, 2]]]); t = t[(t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])]; return NEU[t]
TRI = dict(haut=flaechen('body'), zunge=flaechen('helper-tongue'), zahn=flaechen('helper-upper-teeth', 'helper-lower-teeth'), wimper=flaechen(*['helper-%s-eyelashes-%d' % (s, k) for s in 'lr' for k in (1, 2)]), hose=flaechen('helper-tights'), rock=flaechen('helper-skirt'), kappe=flaechen('helper-hair'))
FINGER = ['thumb', 'index', 'middle', 'ring', 'pinky']; ARM = ['clavicle', 'upperarm', 'lowerarm', 'hand'] + ['%s_0%d' % (f, k) for f in FINGER for k in (1, 2, 3)]; BEIN = ['thigh', 'calf', 'foot', 'ball']
KNOCHEN = ['Root', 'pelvis', 'spine_01', 'spine_02', 'spine_03', 'neck_01', 'head'] + [a + '_l' for a in ARM] + [a + '_r' for a in ARM] + [b + '_l' for b in BEIN] + [b + '_r' for b in BEIN]
HELFER = [h + s for s in ('_l', '_r') for h in ('upperarm_twist', 'lowerarm_twist', 'elbow', 'shoulder', 'thigh_twist', 'knee', 'hip')]
GESICHT = ['jaw', 'eye_l', 'eye_r'] + [g + s for g in ('lid_up', 'lid_lo', 'brow_in', 'brow_out', 'cheek', 'nose', 'corner', 'lip_up', 'lip_lo') for s in ('_l', '_r')] + ['tongue']
ALLE = KNOCHEN + HELFER + GESICHT; B = {k: i for i, k in enumerate(ALLE)}; assert len(KNOCHEN) == 53 and len(HELFER) == 14 and len(GESICHT) == 22
mitte_ = mir == np.arange(N); kopfhaut = W53[:NH, KN.index('head')] > .5; XB = BASIS
EX = collections.OrderedDict()  # Name -> Punkte der Quelle, deren Mittel der Ort ist
for k in KNOCHEN: EX['k.' + k] = ende(k, 'head'); EX['e.' + k] = ende(k, 'tail')
for s in 'lr':
    for n, w in (('auge', 'eye'), ('blick', 'eye-target'), ('oberlid', 'upperlid'), ('unterlid', 'lowerlid')): EX['%s_%s' % (n, s)] = wuerfel('joint-%s-%s' % (s, w))
EX['kiefer'] = wuerfel('joint-mouth'); EX['kieferspitze'] = wuerfel('joint-jaw'); EX['zungengrund'] = wuerfel('joint-tongue-1')
def einer(maske_, wert):  # der eine Hautpunkt der Maske mit dem groessten Wert
    i = np.nonzero(maske_)[0]; return np.array([i[np.argmax(wert[i])]])
ze = XB[wuerfel('joint-l-eye')].mean(0); zm = None; mh = mitte_[:NH] & kopfhaut; x, z = XB[:NH, 0], XB[:NH, 2]
lip = (maske['lips'][:NH] > .5) & mitte_[:NH]; zm = z[lip].mean()
EX['scheitel'] = einer(mh, z); EX['nase'] = einer(mh & (z < ze[2]) & (z > zm), x); EX['stirn'] = einer(mh & (z > ze[2] + .008) & (z < ze[2] + .020), x); EX['mund'] = np.nonzero(lip)[0]
EX['kinn'] = einer(mh & (z < zm - .022) & (x > ze[0] - .03), x); EX['nacken'] = einer(mh & (z > ze[2] - .085) & (z < ze[2] - .065), -x); EX['kehle'] = einer(mitte_[:NH] & (z < zm - .075) & (z > zm - .095), x)
for s, v in (('l', -1), ('r', 1)):
    EX['ohr_' + s] = np.nonzero((maske['ears'][:NH] > .5) & (XB[:NH, 1] * v > 0))[0]; a = wuerfel('joint-%s-eye' % s); e = np.arange(14598, 14742); e = e[XB[e, 1] * v > 0]; EX['apfel_' + s] = e[np.argsort(-XB[e, 0])[:1]]
    assert abs(XB[a].mean(0)[1] * v) > .01 and XB[a].mean(0)[1] * v > 0, 'Seiten vertauscht'
for s, S_, v in (('l', 'Left', -1), ('r', 'Right', 1)):  # Lidraender: wo das Oberlid beim Blinzeln am weitesten faehrt, und wo es ankommt
    d = ziel('eyeBlink' + S_)[:NH]; l = np.linalg.norm(d, axis=1); iu = int(l.argmax()); assert P0[iu, 1] * v > 0, 'Mimik: Seiten vertauscht'
    c = np.nonzero((l < 1e-5) & (np.linalg.norm(P0[:NH] - P0[iu], axis=1) < .02))[0]; il = int(c[np.linalg.norm(P0[c] - P0[iu] - d[iu], axis=1).argmin()]); EX['lidrand_o_' + s] = np.array([iu]); EX['lidrand_u_' + s] = np.array([il])
EXN = list(EX); NE = len(EXN); NA = NP + NE  # alle Punkte der Datei
def spiegelname(n): return n[:-2] + ('_r' if n.endswith('_l') else '_l') if n[-2:] in ('_l', '_r') else n
SPIEGEL = np.concatenate([NEU[mir[ALT]], NP + np.array([EXN.index(spiegelname(n)) for n in EXN])]); assert (SPIEGEL >= 0).all() and (SPIEGEL[SPIEGEL] == np.arange(NA)).all()
def punkte(P): return np.concatenate([P[ALT], np.stack([P[EX[n]].mean(0) for n in EXN])])  # Feld der Quelle -> Punkte der Datei
PB = punkte(BASIS); FORM = collections.OrderedDict((n, punkte(d)) for n, d in R.items()); J = {n: PB[NP + i] for i, n in enumerate(EXN)}
nrm = np.cross(PB[TRI['haut'][:, 1]] - PB[TRI['haut'][:, 0]], PB[TRI['haut'][:, 2]] - PB[TRI['haut'][:, 0]]); assert (nrm * (PB[TRI['haut']].mean(1) - PB[:NH].mean(0))).sum() > 0, 'Dreiecke zeigen nach innen'
sage('Punkte', NP, 'Zusatz', NE, 'Dreiecke', {k: len(v) for k, v in TRI.items()}, 'Groesse %.3f' % (PB[:NH, 2].max() - PB[:NH, 2].min()))
for n in ('lidrand_o_l', 'lidrand_u_l', 'lidrand_o_r', 'scheitel', 'stirn', 'nase', 'mund', 'kinn', 'nacken', 'kehle', 'ohr_l', 'auge_l', 'apfel_l', 'oberlid_l', 'unterlid_l', 'kiefer', 'kieferspitze', 'k.head', 'e.head', 'k.Root', 'k.upperarm_l', 'k.thigh_l'): print('   ', n, np.round(J[n], 4))

# ------------------------------------------------------------------ Gewichte: 53 Knochen der Quelle, dazu Helfer gegen das Einknicken
W = np.zeros((NP, len(ALLE))); W[:, [B[k] for k in KN]] = W53[ALT]
def halb(eltern, kind, helfer, k=.8):  # zwischen zwei Knochen dreht ein Helfer halb mit: der Knick bleibt rund
    e = [B[x] for x in eltern]; a = W[:, e].sum(1); b = W[:, B[kind]]; h = k * 2 * np.minimum(a, b); W[:, e] *= np.where(a > 0, (a - h / 2) / np.maximum(a, 1e-9), 1)[:, None]; W[:, B[kind]] -= h / 2; W[:, B[helfer]] += h
def drall(kn, helfer, a, b, innen, lo=0., hi=1.):  # die Drehung um die Laengsachse verteilt sich ueber die Laenge
    A, E = J['k.' + a], J['k.' + b]; s = np.clip((PB[:NP] - A) @ (E - A) / ((E - A) @ (E - A)), 0, 1); f = np.clip((s - lo) / (hi - lo), 0, 1); f = f * f * (3 - 2 * f); f = 1 - f if innen else f; h = W[:, B[kn]] * f; W[:, B[kn]] -= h; W[:, B[helfer]] += h
for s in ('_l', '_r'):
    halb(['upperarm' + s], 'lowerarm' + s, 'elbow' + s); halb(['thigh' + s], 'calf' + s, 'knee' + s); halb(['clavicle' + s, 'spine_03', 'spine_02'], 'upperarm' + s, 'shoulder' + s, .7); halb(['pelvis', 'spine_01'], 'thigh' + s, 'hip' + s, .7)
    drall('upperarm' + s, 'upperarm_twist' + s, 'upperarm' + s, 'lowerarm' + s, True, .0, .9); drall('lowerarm' + s, 'lowerarm_twist' + s, 'lowerarm' + s, 'hand' + s, False, .15, 1.); drall('thigh' + s, 'thigh_twist' + s, 'thigh' + s, 'calf' + s, True, .0, .8)
sage('Gewichte: Helfer', np.round(W[:NH, 53:67].sum(0), 0))

# ------------------------------------------------------------------ Mimik ueber Knochen: Kiefer und Oberlider drehen, die uebrigen schieben. Gewichte und Wege werden an die Einzelformen der Quelle angepasst
KANAL = ['blinkL', 'blinkR', 'open', 'smile+', 'smile-', 'brow+', 'brow-', 'anger', 'squint', 'round', 'worry', 'teeth', 'lookUp', 'lookDown']
def mimik():
    P = punkte(P0); J0 = {n: P[NP + i] for i, n in enumerate(EXN)}; D = np.stack([summe(MIMIK[c])[ALT] for c in KANAL]); nC = len(KANAL)
    I = np.nonzero(np.linalg.norm(D[:, :NH], axis=2).max(0) > 5e-5)[0]; X = P[I]; Dd = D[:, I]; n = len(I); y, z = X[:, 1], X[:, 2]; ez = J0['auge_l'][2]
    FB = ['jaw', 'lid_up_l', 'lid_up_r'] + [g + s for g in ('lid_lo', 'brow_in', 'brow_out', 'cheek', 'nose', 'corner', 'lip_up', 'lip_lo') for s in ('_l', '_r')]; nB = len(FB); fb = {k: i for i, k in enumerate(FB)}
    def g(e): return np.linalg.norm(ziel(e)[ALT][I], axis=1)
    def m(a): return a / max(a.max(), 1e-12)
    W0 = np.zeros((n, nB)); up = z > ez - .0015
    for s, Sn, v in (('_l', 'Left', -1), ('_r', 'Right', 1)):
        side = 1 / (1 + np.exp(-v * y / .002)); ay = np.abs(y)
        W0[:, fb['lid_up' + s]] = m(g('eyeBlink' + Sn)) * up; W0[:, fb['lid_lo' + s]] = m(g('eyeSquint' + Sn)) * ~up * (z > ez - .025)
        W0[:, fb['brow_in' + s]] = m(g('browInnerUp')) * side * np.exp(-((ay - .010) / .016) ** 2) * (z > ez + .006); W0[:, fb['brow_out' + s]] = m(g('browOuterUp' + Sn)) * np.exp(-((ay - .042) / .018) ** 2) * (z > ez + .004)
        W0[:, fb['corner' + s]] = m(g('mouthSmile' + Sn)) ** 2 * np.exp(-((ay - .026) / .016) ** 2) * (z < ez - .040); W0[:, fb['cheek' + s]] = m(g('cheekSquint' + Sn)) * (z < ez - .012)
        W0[:, fb['nose' + s]] = m(g('noseSneer' + Sn)) * np.exp(-((ay - .014) / .010) ** 2) * (z > ez - .052) * (z < ez - .010); W0[:, fb['lip_up' + s]] = m(g('mouthUpperUp' + Sn)) * side * (z > ez - .068) * (z < ez - .046); W0[:, fb['lip_lo' + s]] = m(g('mouthLowerDown' + Sn)) * side * (z < ez - .060)
    # Kiefer: starre Lage aus den Punkten, die am weitesten fahren
    o = KANAL.index('open'); l = np.linalg.norm(Dd[o], axis=1); k = l > .75 * l.max(); a = X[k]; b = a + Dd[o][k]; ca, cb = a.mean(0), b.mean(0); U, _, Vt = np.linalg.svd((a - ca).T @ (b - cb)); Rj = Vt.T @ np.diag([1, 1, np.sign(np.linalg.det(Vt.T @ U.T))]) @ U.T; tj = cb - Rj @ ca
    mj = X @ Rj.T + tj - X; W0[:, 0] = np.clip((Dd[o] * mj).sum(1) / np.maximum((mj * mj).sum(1), 1e-12), 0, 1)
    CAP = .25; W0[:, 3:] *= CAP; s_ = W0.sum(1, keepdims=True); W0 /= np.maximum(s_, 1)
    # erlaubte Knochen je Punkt: der Anfang, um zwei Ringe erweitert
    nbr = [[] for _ in range(NP)]
    for t in TRI['haut']:
        for q in range(3): nbr[t[q]].append(t[(q + 1) % 3])
    pos = {int(v): k for k, v in enumerate(I)}; erl = W0 > 1e-3
    for _ in range(2):
        e2 = erl.copy()
        for k, v in enumerate(I):
            for j in nbr[v]:
                if j in pos: e2[k] |= erl[pos[j]]
        erl = e2
    eyeC = [J0['auge_l'], J0['auge_r']]; th = np.zeros((2, nC)); T = np.zeros((nC, nB, 3)); Wf = W0.copy()
    def lidfeld(s, t): a = X - eyeC[s]; c_, s_ = np.cos(t), np.sin(t); return np.stack([a[:, 0] * c_ + a[:, 2] * s_, a[:, 1], -a[:, 0] * s_ + a[:, 2] * c_], 1) - a
    def felder():  # (Kanal, Knochen, Punkt, 3): Weg des Punktes, wenn er ganz am Knochen hinge
        Fd = np.zeros((nC, nB, n, 3)); Fd[o, 0] = mj
        for s in (0, 1):
            for c in range(nC): Fd[c, 1 + s] = lidfeld(s, th[s, c])
        Fd[:, 3:] = T[:, 3:, None, :]; return Fd
    def fehler(txt):
        Fd = felder(); e = np.linalg.norm(np.einsum('nb,cbni->cni', Wf, Fd) - Dd, axis=2); sage(txt, 'Abweichung mm: Mittel %.3f, groesste %.2f' % (np.sqrt((e ** 2).mean()) * 1000, e.max() * 1000)); return e
    gew_c = np.array([2. if c.startswith('blink') else 1. for c in KANAL])
    for runde in range(10):
        # Wege der schiebenden Knochen, Winkel der Lider
        for c in range(nC):
            rest = Dd[c] - (Wf[:, 0:1] * mj if c == o else 0)
            for s in (0, 1):
                w = Wf[:, 1 + s]; a = X - eyeC[s]; r2 = rest - sum(Wf[:, 1 + q:2 + q] * lidfeld(q, th[q, c]) for q in (0, 1) if q != s) - Wf[:, 3:] @ T[c, 3:]
                if KANAL[c] == ('blinkL', 'blinkR')[s]: k = w > .5 * w.max(); bb = a[k] + r2[k] / w[k, None]; th[s, c] = np.arctan2((w[k] ** 2 * (bb[:, 0] * a[k, 2] - bb[:, 2] * a[k, 0])).sum(), (w[k] ** 2 * (bb[:, 0] * a[k, 0] + bb[:, 2] * a[k, 2])).sum())
                else: q = np.stack([a[:, 2], 0 * a[:, 0], -a[:, 0]], 1); th[s, c] = (w * (q * r2).sum(1)).sum() / max((w * w * (q * q).sum(1)).sum(), 1e-12)
            rest = rest - sum(Wf[:, 1 + q:2 + q] * lidfeld(q, th[q, c]) for q in (0, 1)); Om = Wf[:, 3:]; T[c, 3:] = np.linalg.solve(Om.T @ Om + 1e-4 * np.eye(nB - 3), Om.T @ rest)
        if runde == 9: break
        # Gewichte je Punkt: kleinste Abweichung ueber alle Kanaele, nie unter null, zusammen hoechstens 1
        Fd = felder(); A = np.einsum('c,cbni,cdni->nbd', gew_c, Fd, Fd) + np.eye(nB) * 1e-10; rhs = np.einsum('c,cbni,cni->nb', gew_c, Fd, Dd); L = np.trace(A, axis1=1, axis2=2)[:, None] + 1e-12; Xw = Wf.copy()
        for it in range(300): Xw = np.maximum(Xw - (np.einsum('nbd,nd->nb', A, Xw) - rhs) / L, 0) * erl; Xw[:, 3:] = np.minimum(Xw[:, 3:], CAP); s_ = Xw.sum(1, keepdims=True); Xw = np.where(s_ > 1, Xw / np.maximum(s_, 1e-9), Xw)
        if runde >= 6:  # hoechstens drei Gesichtsknochen je Punkt, der vierte Platz gehoert dem Kopf
            wicht = Xw * np.sqrt((Fd ** 2).sum(3).max(0)).T; rang = np.argsort(-wicht, 1)[:, 3:]; mk = np.ones_like(Xw); np.put_along_axis(mk, rang, 0, 1); Xw *= mk; erl = erl & (mk > 0)
        Wf = Xw; fehler('Mimik Runde %d' % runde)
    # spiegelgleich machen
    sp = np.array([pos[int(NEU[mir[ALT[v]]])] for v in I]); bs = np.array([fb[spiegelname(k)] for k in FB]); cs = np.array([KANAL.index({'blinkL': 'blinkR', 'blinkR': 'blinkL'}.get(c, c)) for c in KANAL])
    Wf = (Wf + Wf[sp][:, bs]) / 2; T = (T + T[cs][:, bs] * FLIP) / 2; th = (th + th[::-1][:, cs]) / 2; e = fehler('Mimik gespiegelt')
    for c in range(nC): print('    %-9s Mittel %.2f mm, groesste %.2f, Weg %.1f mm, Lid %.1f Grad' % (KANAL[c], np.sqrt((e[c] ** 2).mean()) * 1000, e[c].max() * 1000, np.linalg.norm(Dd[c], axis=1).max() * 1000, np.degrees(th[0, c])))
    # Tafel fuer den Kern: je Kanal und Gesichtsknochen Drehung (Achse mal Winkel) und Weg um den Drehpunkt
    tafel = np.zeros((nC, len(GESICHT), 6)); ang = np.arccos(np.clip((np.trace(Rj) - 1) / 2, -1, 1)); achse = np.array([Rj[2, 1] - Rj[1, 2], Rj[0, 2] - Rj[2, 0], Rj[1, 0] - Rj[0, 1]]) / (2 * np.sin(ang)); cj = J0['kiefer']
    tafel[o, GESICHT.index('jaw'), :3] = achse * ang; tafel[o, GESICHT.index('jaw'), 3:] = Rj @ cj + tj - cj
    for s, nme in enumerate(('lid_up_l', 'lid_up_r')): tafel[:, GESICHT.index(nme), 1] = th[s]
    for k in FB[3:]: tafel[:, GESICHT.index(k), 3:] = T[:, fb[k]]
    sage('Kiefer: %.1f Grad um' % np.degrees(ang), np.round(achse, 3), 'Weg mm', np.round(tafel[o, 0, 3:] * 1000, 2))
    oeff = [np.arctan2(*(J0['lidrand_o_' + s] - J0['auge_' + s])[[2, 0]]) - np.arctan2(*(J0['lidrand_u_' + s] - J0['auge_' + s])[[2, 0]]) for s in 'lr']
    return dict(I=I, W=Wf, FB=FB, tafel=tafel, kopfmass=float(np.linalg.norm(J0['stirn'] - J0['kinn'])), oeffnung=float(np.mean(oeff)), D=D, P=P)
MI = merke('mimik', mimik); sage('Mimik: %d Punkte, Lidoeffnung %.1f Grad, Kopfmass %.3f' % (len(MI['I']), np.degrees(MI['oeffnung']), MI['kopfmass']))
fbi = [B[k] for k in MI['FB']]; Wg = np.zeros((NP, len(ALLE))); Wg[np.ix_(MI['I'], fbi)] = MI['W']; Wg *= np.minimum(1, W[:, B['head']] / np.maximum(Wg.sum(1), 1e-9))[:, None]; W[:, B['head']] -= Wg.sum(1); W += Wg
a, b = AB['zunge']; W[a:b] = 0; W[a:b, B['tongue']] = 1; unten = np.unique(NEU[F[G == 'helper-lower-teeth']]); W[unten] = 0; W[unten, B['jaw']] = 1  # Zunge und untere Zaehne gehen mit dem Kiefer
a, b = AB['wimper']; W[a:b] = W[np.linalg.norm(MI['P'][a:b, None] - MI['P'][None, MI['I']], axis=2).argmin(1)[...] if False else MI['I'][np.linalg.norm(MI['P'][a:b, None] - MI['P'][None, MI['I']], axis=2).argmin(1)]]  # Wimpern haengen am naechsten Punkt des Lids
# Achsel, Leiste, Ellbogen, Knie: die Gewichte springen dort von einer Kante zur naechsten, bei gehobenem Arm reisst die Haut. Ueber die Nachbarn glaetten
def glatt(W_, runden=8):
    T_ = np.asarray(TRI['haut']).reshape(-1, 3); E = np.concatenate([T_[:, [0, 1]], T_[:, [1, 2]], T_[:, [2, 0]]]); E = np.unique(np.concatenate([E, E[:, ::-1]]), axis=0); grad = np.bincount(E[:, 0], minlength=NP).astype(float)
    hb = [B[h + s_] for s_ in ('_l', '_r') for h in ('upperarm_twist', 'shoulder', 'hip', 'thigh_twist')]; wo = W_[:NH, hb].sum(1) > .02
    for _ in range(2): w2 = wo.copy(); np.logical_or.at(w2, E[E[:, 1] < NH][:, 0].clip(0, NH - 1), wo[E[E[:, 1] < NH][:, 1]]); wo = w2
    gesicht = W_[:NH, [B[k] for k in GESICHT]].sum(1) > 0; wo &= ~gesicht; W2 = W_.copy()
    for _ in range(runden):
        S = np.zeros_like(W2); np.add.at(S, E[:, 0], W2[E[:, 1]]); S /= np.maximum(grad, 1)[:, None]; W2[:NH][wo] = (.5 * W2[:NH] + .5 * S[:NH])[wo]
    sage('Gewichte geglaettet an %d Punkten' % wo.sum()); return W2
W = glatt(W)
_o = np.argsort(-W, 1)[:, :4]; W4 = np.take_along_axis(W, _o, 1); W4 /= W4.sum(1, keepdims=True); G4 = np.round(W4 * 255).astype(int); G4[:, 0] += 255 - G4.sum(1); K4 = np.where(G4 > 0, _o, 0); assert G4.min() >= 0 and (G4.sum(1) == 255).all()
sage('Gewichte: hoechstens vier je Punkt, groesster Verlust %.3f' % (1 - np.take_along_axis(W, _o, 1).sum(1)).max())

# ------------------------------------------------------------------ Masken, feste Gesichtskarte, Zonen
def weich(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def masken():
    X = PB[:NH]; x, y, z = X.T; M_ = {k: maske[n][ALT[:NH]] for k, n in (('lip', 'lips'), ('lid', 'eyelids'), ('mundinnen', 'inside-mouth'), ('ohr', 'ears'), ('gesicht', 'face'))}; M_['nagel'] = np.maximum(maske['fingernails'], maske['toenails'])[ALT[:NH]]
    C = (J['ohr_l'] + J['ohr_r']) / 2; phi = np.arctan2(y, x - C[0]); v = z - J['auge_l'][2]; karte = np.stack([phi * .08, v], 1)  # Gesichtskarte: Bogen um den Kopf in Metern (Halbmesser 8 cm), Hoehe ueber der Augenlinie
    kopf = (W53[:NH, KN.index('head')] > .3)
    # Kopfhaut: Haaransatz als Linie in der Gesichtskarte (Stirn, Schlaefe, Kotelette, ueber dem Ohr, Nacken), am Rand weich
    grad = np.abs(np.degrees(phi)); ansatz = np.interp(grad, [0, 30, 48, 60, 72, 80, 85, 108, 113, 125, 145, 180], [.066, .068, .060, .034, .004, -.010, .017, .017, -.020, -.045, -.064, -.068])
    nb_ = [[] for _ in range(NH)]
    for t in TRI['haut']:
        for q in range(3): nb_[t[q]].append(t[(q + 1) % 3])
    nbm = np.full((NH, 12), -1)
    for i, l in enumerate(nb_): nbm[i, :min(12, len(l))] = l[:12]
    def glaette(f, n):
        for _ in range(n): g = np.where(nbm >= 0, f[np.maximum(nbm, 0)], 0).sum(1) / np.maximum((nbm >= 0).sum(1), 1); f = (f + g) / 2
        return f
    M_['kopfhaut'] = np.clip(weich(ansatz - .004, ansatz + .006, v) * kopf_oder_hals(W53) * (1 - M_['ohr']), 0, 1)
    # Bart: Wangen unter einer Linie von der Nase zum Ohr, Oberlippe, Kinn, unter dem Kiefer; nie auf den Lippen
    ap = np.abs(phi); oben = -.046 + .040 * weich(.6, 1.35, ap); bart = weich(oben + .004, oben - .008, v) * weich(-.135, -.105, v) * weich(1.75, 1.45, ap) * kopf_oder_hals(W53) * (1 - M_['lip']) * (1 - M_['mundinnen']) * (1 - M_['ohr'])
    bart *= 1 - weich(.012, .0, np.abs(y)) * weich(-.050, -.040, v) * 0  # Platz fuer die Rinne unter der Nase bleibt behaart
    M_['bart'] = np.clip(glaette(bart, 1), 0, 1)
    # Braue: Bogen ueber dem Auge
    br = np.zeros(NH)
    for s in (-1, 1):
        e = J['auge_l'] * [1, -s * -1 if False else 1, 1]; ey = abs(J['auge_l'][1]) * s; yy = (y - ey) * s; t = np.clip((yy + .020) / .046, 0, 1); hoehe = .0200 + .0050 * np.sin(t * 2.2) - .0040 * t * t; breite = .0052 * (1 - .5 * t * t); br = np.maximum(br, np.exp(-((v - hoehe) / breite) ** 2) * weich(-.024, -.019, yy) * weich(.030, .024, yy) * (x > J['auge_l'][0] - .012))
    M_['braue'] = br
    # Roete: Wangen, Nasenspitze, Ohren, Kinn, Fingerknoechel, Knie, Ellbogen
    def um(p, r): return np.exp(-(np.linalg.norm(X - p, axis=1) / r) ** 2)
    ro = .5 * M_['ohr'] + .75 * um(J['nase'], .013) + .25 * um(J['kinn'], .016)
    for s in (-1, 1): ro += um(np.array([J['auge_l'][0] + .012, s * .047, J['auge_l'][2] - .036]), .024)
    for s in ('_l', '_r'):
        for f in FINGER:
            for k in (1, 2, 3): ro += .5 * um(J['k.%s_0%d%s' % (f, k, s)], .009)
        ro += .35 * um(J['k.calf' + s] + [.05, 0, 0], .05) + .35 * um(J['k.lowerarm' + s] + [-.03, 0, 0], .04)
    M_['roete'] = np.clip(ro, 0, 1)
    # Zonen nach dem staerksten Knochen
    gz = [['head'], ['neck_01'], ['spine_03', 'spine_02', 'clavicle_l', 'clavicle_r'], ['spine_01'], ['pelvis']]
    for teil in (['upperarm'], ['lowerarm'], ['hand'] + ['%s_0%d' % (f, k) for f in FINGER for k in (1, 2, 3)], ['thigh'], ['calf'], ['foot', 'ball']): gz += [[t + '_l' for t in teil], [t + '_r' for t in teil]]
    zone = np.stack([W53[:NH][:, [KN.index(k) for k in g_]].sum(1) for g_ in gz], 1).argmax(1)
    return M_, karte, zone
def kopf_oder_hals(W_): return np.clip(W_[:NH, KN.index('head')] + W_[:NH, KN.index('neck_01')], 0, 1)
MASK, KARTE, ZONE = masken(); sage('Masken', {k: int(v.sum()) for k, v in MASK.items()}, 'Zonen', np.bincount(ZONE))

# ------------------------------------------------------------------ Stufen: Kanten fallen auf einen ihrer Endpunkte zusammen, so bleiben Formen, Gewichte und Farben der Punkte gueltig
def duenner(X, T, ziele, wichtig):
    n = len(X); T = [list(map(int, t)) for t in T]; lebt = [True] * len(T); an = [set() for _ in range(n)]
    for f, t in enumerate(T):
        for v in t: an[v].add(f)
    Q = np.zeros((n, 4, 4)); kz = collections.Counter()
    def ebene(t): a, b, c = X[t[0]], X[t[1]], X[t[2]]; nn = np.cross(b - a, c - a); l = np.linalg.norm(nn); return (nn / l if l > 1e-15 else nn), l / 2
    for t in T:
        nn, fl = ebene(t); p = np.append(nn, -nn @ X[t[0]]); K_ = np.outer(p, p) * fl
        for v in t: Q[v] += K_
        for q in range(3): kz[(min(t[q], t[(q + 1) % 3]), max(t[q], t[(q + 1) % 3]))] += 1
    rand = set()
    for t in T:  # offene Raender (Augen, Mund) halten ihre Linie
        nn, fl = ebene(t)
        for q in range(3):
            a, b = t[q], t[(q + 1) % 3]
            if kz[(min(a, b), max(a, b))] == 1: e = X[b] - X[a]; m_ = np.cross(e, nn); l = np.linalg.norm(m_); m_ = m_ / max(l, 1e-15); p = np.append(m_, -m_ @ X[a]); K_ = np.outer(p, p) * (e @ e) * 30; Q[a] += K_; Q[b] += K_; rand |= {a, b}
    Q *= wichtig[:, None, None]; stand = [0] * n; H = []; Xh = np.c_[X, np.ones(n)]
    def kosten(u, v): return float(Xh[v] @ (Q[u] + Q[v]) @ Xh[v])
    def nachbarn(u): return {w for f in an[u] for w in T[f]} - {u}
    def lege(u):
        for v in nachbarn(u):
            if u in rand and v not in rand: continue
            heapq.heappush(H, (kosten(u, v), u, v, stand[u], stand[v]))
    for u in range(n):
        if an[u]: lege(u)
    zahl = sum(1 for u in range(n) if an[u]); aus = []; ziele = list(ziele)
    while H and ziele:
        if zahl <= ziele[0]: aus.append(np.array([T[f] for f in range(len(T)) if lebt[f]])); ziele.pop(0); continue
        c_, u, v, su, sv = heapq.heappop(H)
        if su != stand[u] or sv != stand[v] or not an[u] or not an[v]: continue
        gem = an[u] & an[v]; nu, nv = nachbarn(u), nachbarn(v)
        if len(nu & nv) != len(gem) or len(gem) > 2: continue  # sonst entstuenden Flaechen mit mehr als zwei Nachbarn an einer Kante
        gut = True
        for f in an[u] - gem:
            t = T[f]; n0, _ = ebene(t); t2 = [v if w == u else w for w in t]; n1, a1 = ebene(t2)
            if n0 @ n1 < .2 or a1 < 1e-12: gut = False; break
        if not gut: continue
        for f in gem:
            lebt[f] = False
            for w in T[f]: an[w].discard(f)
        for f in list(an[u]): T[f] = [v if w == u else w for w in T[f]]; an[v].add(f)
        an[u] = set(); Q[v] += Q[u]; zahl -= 1; rand.discard(u) if False else None
        for w in nachbarn(v) | {v}: stand[w] += 1
        for w in nachbarn(v) | {v}: lege(w)
    return aus
def stufen():
    X = PB[:NH]; wichtig = 1 + 5 * MASK['gesicht'] + 3 * (ZONE == 0) + 4 * MASK['lid'] + 2 * MASK['lip'] - .6 * ((ZONE == 15) | (ZONE == 16)) - .3 * ((ZONE == 9) | (ZONE == 10)) + 20 * MASK['mundinnen'] * 0
    return duenner(X, TRI['haut'], [4300, 1300], wichtig)
LOD = merke('stufen', stufen); sage('Stufen', [(len(np.unique(t)), len(t)) for t in LOD])

# ------------------------------------------------------------------ Schlichtes Unterkleid aus der Hilfsflaeche: kurze Hose und Brustband. Der Saum ist eine Linie (Abstand je Punkt), kein Dreiecksrand
def saum(X, Wq):
    z = X[:, 2]; y = X[:, 1]; oben = J['k.spine_01'][2] + .030; r = oben - z
    for s, v in (('_l', -1), ('_r', 1)): A, E = J['k.thigh' + s], J['k.calf' + s]; l = np.linalg.norm(E - A); t = (X - A) @ (E - A) / l; r = np.where(y * v >= 0, np.minimum(r, .34 * l - t), r)
    arm = Wq[:, [KN.index(k) for k in KN if any(k.startswith(q) for q in ('upperarm', 'lowerarm', 'hand', 'thumb', 'index', 'middle', 'ring', 'pinky'))]].sum(1); bein = Wq[:, [KN.index(k) for k in KN if k[:4] in ('calf', 'foot', 'ball')]].sum(1)
    kurz = np.where((arm > .02) | (bein > .5), -1, r); band = np.minimum(z - (ZB - .062), (ZB + .048) - z); band = np.where(arm > .25, -1, np.minimum(band, (.25 - arm) * .2 + .002)); return kurz, band
_f = PB[:NH] - FORM['geschlecht'][:NH]; _k = (ZONE == 2) & (np.abs(_f[:, 1]) > .05) & (np.abs(_f[:, 1]) < .12); ZB = float(PB[np.nonzero(_k)[0][_f[_k, 0].argmax()], 2])
a_, b_ = AB['hose']; SK, SB = saum(PB[a_:b_], W53[ALT[a_:b_]]); HK, HB = saum(PB[:NH], W53[:NH]); NAH = np.linalg.norm(PB[a_:b_, None] - PB[None, :NH], axis=2).argmin(1)
def innen(T, r, ab=0.): return (r[T] > ab).any(1)
TRI['kurz'] = TRI['hose'][innen(TRI['hose'] - a_, SK)]; TRI['band'] = TRI['hose'][innen(TRI['hose'] - a_, SB)]
HAUT = [TRI['haut']] + list(LOD); nag = MASK['nagel'] > .5; mun = MASK['mundinnen'] > .5
DECK = [((HK[T] > .014).all(1) * 1 + (HB[T] > .014).all(1) * 2 + nag[T].all(1) * 4 + mun[T].all(1) * 8).astype(np.uint8) for T in HAUT]
sage('Unterkleid: Brusthoehe %.3f, Hose %d, Band %d Dreiecke, verdeckte Haut %s' % (ZB, len(TRI['kurz']), len(TRI['band']), [(int((d & 1 > 0).sum()), int((d & 2 > 0).sum())) for d in DECK]))

# ------------------------------------------------------------------ Datei schreiben
def schreibe():
    aus = bytearray(b'AEK1')
    def teil(name, inhalt): nonlocal aus; aus += name.encode() + struct.pack('<I', len(inhalt)) + inhalt + b'\0' * (-len(inhalt) % 4)
    def kette(s, n): b = s.encode(); assert len(b) <= n; return b + b'\0' * (n - len(b))
    lo, hi = PB.min(0), PB.max(0); sp = hi - lo; q = np.round((PB - lo) / sp * 65535).astype('<u2'); PQ = lo + q / 65535 * sp
    teil('KOPF', struct.pack('<4I', 1, NP, NE, NH) + b''.join(struct.pack('<2I', *AB[n]) for n, _, _ in TEILE) + struct.pack('<8f', *lo, *sp, MI['kopfmass'], MI['oeffnung']))
    teil('ORTE', q.tobytes()); teil('SPIE', SPIEGEL.astype('<u2').tobytes()); teil('GEWI', K4.astype('u1').tobytes() + G4.astype('u1').tobytes())
    L = [('haut%d' % i, T) for i, T in enumerate(HAUT)] + [(k, TRI[k]) for k in ('zunge', 'zahn', 'wimper', 'hose', 'rock', 'kappe', 'kurz', 'band')]
    teil('DREI', struct.pack('<I', len(L)) + b''.join(kette(n, 8) + struct.pack('<I', len(T)) + np.asarray(T, '<u2').tobytes() + b'\0' * (len(T) * 6 % 4) for n, T in L))
    teil('DECK', b''.join(struct.pack('<I', len(d)) + d.tobytes() + b'\0' * (-len(d) % 4) for d in DECK))
    teil('MASK', struct.pack('<I', len(MASK)) + b''.join(kette(n, 12) + np.round(np.clip(m, 0, 1) * 255).astype('u1').tobytes() for n, m in MASK.items()))
    teil('KART', np.round(KARTE * 1e4).astype('<i2').tobytes()); teil('UVQU', np.round(np.clip(S['uv'][ALT[:NH]], 0, 1) * 65535).astype('<u2').tobytes()); teil('ZONE', ZONE.astype('u1').tobytes())
    teil('SAUM', np.round(np.clip(SK, -1, 3) * 1e4).astype('<i2').tobytes() + np.round(np.clip(SB, -1, 3) * 1e4).astype('<i2').tobytes() + NAH.astype('<u2').tobytes())
    teil('ZUSA', struct.pack('<I', NE) + b''.join(bytes([len(n)]) + n.encode() for n in EXN))
    fb = bytearray(struct.pack('<I', len(FORM))); eintraege = 0; halb = SPIEGEL >= np.arange(NA)
    for n, d in FORM.items():
        gr = np.abs(d).max(1); k = np.nonzero(halb & (gr > np.where(np.arange(NA) < NP, 1e-4, 1e-7)))[0]; mx = float(np.abs(d[k]).max()) if len(k) else 1.; breit = 1 if mx < .0127 else 2; schritt = 1e-4 if breit == 1 else max(5e-5, mx / 32767)  # Zehntelmillimeter genuegen und packen gut
        w = np.round(d[k] / schritt).astype('<i1' if breit == 1 else '<i2'); gap = np.diff(k, prepend=0); vb = bytearray()
        for g_ in gap:
            g_ = int(g_)
            while g_ >= 128: vb.append(g_ & 127 | 128); g_ >>= 7
            vb.append(g_)
        fb += bytes([len(n)]) + n.encode() + bytes([breit]) + struct.pack('<fII', schritt, len(k), len(vb)) + vb + w.tobytes(); eintraege += len(k)
    teil('FORM', bytes(fb)); teil('MIMI', struct.pack('<2I', len(KANAL), len(GESICHT)) + MI['tafel'].astype('<f4').tobytes())
    anker = np.zeros((len(GESICHT), 6), '<u2')
    for b, name in enumerate(GESICHT):
        w = W[:NH, B[name]]; anker[b] = np.argsort(-w)[:6] if w.max() > 0 else 0
    teil('ANKE', anker.tobytes())
    open(ZIEL, 'wb').write(aus); sage('geschrieben', ZIEL, '%.0f KB, gepackt %.0f KB, Formen %d mit %d Eintraegen' % (len(aus) / 1024, len(gzip.compress(bytes(aus), 6)) / 1024, len(FORM), eintraege))
schreibe()
