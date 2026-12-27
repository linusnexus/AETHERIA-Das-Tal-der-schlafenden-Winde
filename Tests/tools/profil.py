#!/usr/bin/env python3
"""Liest die Stapel von aether_ladezeit: profil.py <programm> <profil.txt> <teil,teil|alle> [zeilen] [unter=<name>]. Links die Zeit samt Gerufenem, rechts die eigene, in Prozent des Teils."""
import bisect, collections, re, subprocess, sys
prog, datei, teile = sys.argv[1:4]
zahl = int(sys.argv[4]) if len(sys.argv) > 4 and sys.argv[4].isdigit() else 25
unter = next((a[6:] for a in sys.argv if a.startswith('unter=')), None)
syms = []
for z in subprocess.run(['nm', '-C', '--defined-only', prog], capture_output=True, text=True).stdout.splitlines():
    a, art, n = z.split(' ', 2)
    if art in 'tTwWuV': syms.append((int(a, 16), n))
def kurz(n): # die Schablonen der Netze sind sonst nicht auseinanderzuhalten
    if 'nets<' not in n: return n[:150]
    wo = re.search(r'nets<(?:aether::)?([\w:]+)', n); lam = re.findall(r'lambda\(unsigned long\)#(\d+)', n)
    return f"nets<{wo.group(1) if wo else '?'}> " + (f'Durchgang #{lam[-1]}' if lam else 'Rest')
syms = [(a, kurz(n)) for a, n in syms]; syms.sort(); adr = [s[0] for s in syms]
with open(datei) as f: zeilen = f.read().splitlines()
basis = int(zeilen[0].split()[1], 16)
if syms[0][0] >= basis: basis = 0
def name(p, erste):
    x = int(p, 16) - basis - (0 if erste else 1); i = bisect.bisect_right(adr, x) - 1
    return syms[i][1] if 0 <= i and x < adr[-1] + 100000 else 'Bibliothek'
samt, eigen, n = collections.Counter(), collections.Counter(), 0
wahl = None if teile == 'alle' else {int(t) for t in teile.split(',')}
for z in zeilen[1:]:
    t, *p = z.split()
    if wahl is not None and int(t) not in wahl: continue
    st = [name(q, i == 0) for i, q in enumerate(p)]
    if unter:
        k = next((i for i, s in enumerate(st) if unter in s), None)
        if k is None: continue
        st = st[:k + 1]
    n += 1; eigen[st[0] if st else '?'] += 1
    for s in set(st): samt[s] += 1
print(f'{n} Proben, {n * 4} ms')
for (a, x), (b, y) in zip(samt.most_common(zahl), eigen.most_common(zahl)): print(f'{100 * x / max(n, 1):5.1f} {a[:88]:<90}{100 * y / max(n, 1):5.1f} {b[:88]}')
