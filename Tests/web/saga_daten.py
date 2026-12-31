#!/usr/bin/env python3
"""Setzt Tests/web/saga_daten.json zusammen: UI_AUS=<ordner> aether_tests "als Seite", dann saga_daten.py <ordner>."""
import json, os, sys

ordner, hier = sys.argv[1], os.path.dirname(os.path.abspath(__file__))
lies = lambda name: json.load(open(os.path.join(ordner, name + '.json'), encoding='utf-8'))
t, h, g, a = lies('tagebuch'), lies('hueterbuch'), lies('gespraech'), lies('abspann')
# Akt II mitten in der Geschichte, dazu die gefuellten Faecher: leere Listen pruefen nichts
mitte = dict(t['akt2'], **{k: t['voll'][k] for k in ('bitten', 'sterne', 'vorrat', 'ausbau', 'kraefte', 'natur')})
assert mitte['bitten']['liste'], 'keine Bitte in den Daten'
daten = {'tagebuch': mitte, 'anfang': t['anfang'], 'hueterbuch': h['akt1'], 'gespraech': g['loch'], 'abspann': a['ende'], 'ende': t['ende']}
with open(os.path.join(hier, 'saga_daten.json'), 'w', encoding='utf-8') as f:
    json.dump(daten, f, ensure_ascii=False, separators=(',', ':'))
