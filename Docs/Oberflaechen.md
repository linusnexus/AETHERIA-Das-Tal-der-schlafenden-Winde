# Oberflächen für Körper

Für alle, die einen Hüter, ein Tier, eine Rüstung oder eine Waffe bauen. Der Kern liefert Netz, Knochen und Zustand, die Hautdatei `Web/bild/haut/<name>.glsl` malt. Alle Flächen aus dem Stoffbuch lassen sich mischen.

Ansehen: `Web/bild/koerper.html` (Schauraum) zeigt jede Fläche auf Kugel, Rüstungsplatte und Tierkopf, mit Reglern für Stunde, Welt und alle Zustände. `?flaeche=fell&form=kopf` springt direkt zu einer Fläche.

## Hautdatei

```glsl
#define SKIN_DUAL                                    // Schalter stehen je auf einer eigenen Zeile am Zeilenanfang
void look(inout Surf s, in SkinIn i) {
	if (i.look == 1) { s.c = ton(0x3c5a44); stoffSchuppen(s, i, vec3(-1.0, 0.0, 0.0), 0.026, 0.25); return; }
	stoffMat(s, i);                                  // sonst: volle Oberfläche nach dem Stoff des Teils
}
```

Zuerst `s.c` setzen (Grundfarbe, linear; `ton(0xrrggbb)` rechnet um), dann die Fläche rufen, dann Eigenes darüber. `i.look` ist die Fassung, die der Kern dem Teil gegeben hat.

| Feld in `SkinIn` | Bedeutung |
|---|---|
| `p`, `pn` | Ort und Normale in Ruhelage. Muster immer daraus rechnen, sonst schwimmen sie über den bewegten Körper |
| `wp`, `n`, `v` | Ort, Normale und Blick in der Welt |
| `uv`, `c`, `look`, `mat` | aus dem Netz. `c` ist linear, `c.a` frei verwendbar |
| `arg` | vier Zahlen je Körper und Bild (`BodyFx::arg`). `arg.w` ist die Art des Auflösens, solange `dissolve` über 0 liegt |
| `zeit`, `saat` | Uhr, feste Zufallszahl je Körper |
| `kante` | −1 Fuge bis 1 Kante, aus der Krümmung des Netzes |
| `px` | Breite eines Bildpunkts in Metern der Ruhelage |
| `dreh` | Ruhelage nach Welt. Zurück mit `vektor * i.dreh` |

| Schalter | Wirkung |
|---|---|
| `SKIN_DUAL` | Gelenke mischen Drehung und Verschiebung statt Matrizen, sie knicken nicht ein. Gehört zu jedem Körper aus `Pelt` |
| `SKIN_LIFT` | `vec3 lift(vec3 p, vec3 n, vec4 c, int look, vec4 arg, float zeit)` versetzt Ecken in Ruhelage. `uv` ist darin lesbar |
| `SKIN_LOCH` | `s.a` unter 1 stanzt Löcher im Punktraster, 0 ganz, auch im Schatten. Kein `discard`: mit `SKIN_LIFT` übersetzt die Datei auch im Eckenprogramm |
| `SKIN_DOPPELT` | beide Seiten zeichnen: Flughaut, Tuch aus einer Lage |
| `SKIN_FELL n` | Schalen für alle Teile aus `Mat::Fur`, deren Fassung in der Bitmaske `n` steht. Verlangt `vec4 fell(p, n, c, uv, look)`: xyz Strich, w Haarlänge in Metern. Nur aus der Nähe (Abstand unter dem Siebenfachen des Halbmessers) |

In `fell` und `lift` steht `hautArg` für `arg`.

## Flächen mit Musteraufruf

Die Zahl hinter der Farbe ist fast immer die Grösse der Hauptstruktur in Metern der Ruhelage. Wird der Körper mit einem Mass vergrössert, gilt die Grösse vor dem Vergrössern: Nyxar liegt bei Mass 1 und wird 6.6-fach gezeichnet, eine Hautfalte von 0.0085 ist in der Welt knapp 6 cm breit.

| Fläche | `Mat` | Aufruf im Schauraum |
|---|---|---|
| Haut (`haut`) | 19 | `s.c = ton(0xa87a66); stoffHaut(s, i, 0.006, 0.25);` |
| Dickhaut (`hauttief`) | 19 | `s.c = ton(0x5c5458); stoffHaut(s, i, 0.014, 1.0);` |
| Fell (`fell`) | 29 | `s.c = mix(ton(0x7e4c2c), ton(0xb8a88e), stufe(-0.02, -0.10, i.p.z)); stoffFell(s, i, STRICH, 0.024, 0.25);` |
| Zottelfell (`zottel`) | 29 | `s.c = ton(0x4a4038); stoffFell(s, i, STRICH + vec3(0.0, 0.0, -0.6), 0.060, 0.9);` |
| Federn (`federn`) | 29 | `s.c = mix(ton(0x2f4a5e), ton(0xc9b890), stufe(0.0, -0.14, i.p.z)); stoffFedern(s, i, STRICH, 0.036, 0.2);` |
| Schuppen (`schuppen`) | 19 | `s.c = mix(ton(0x3c5a44), ton(0xb8a468), stufe(-0.02, -0.14, i.p.z)); stoffSchuppen(s, i, STRICH, 0.026, 0.25);` |
| Horn (`horn`) | 29 | `s.c = ton(0x7a6146); stoffHorn(s, i, dot(i.p, vec3(0.3, 0.1, 0.95)) + 1.0, 0.018, 0.45);` |
| Knochen (`knochen`) | 27 | `s.c = ton(0xaca28e); stoffKnochen(s, i, vec3(0.0, 0.0, 1.0), 0.034, 0.6);` |
| Flughaut (`membran`) | 29 | `s.c = ton(0x6e403c); stoffMembran(s, i, vec3(0.0, 0.0, 1.0), 0.090, 0.2);` |
| Stein (`stein`) | 5 | `s.c = ton(0x74706e); stoffStein(s, i, 0.13, 0.55);` |
| Stein mit Moos (`moosstein`) | 5 | `s.c = ton(0x66646a); stoffStein(s, i, 0.15, 0.9); stoffMoos(s, i, 0.05, 0.62);` |
| Marmor (`marmor`) | 27 | `s.c = ton(0xbcb8b4); stoffMarmor(s, i, 0.17, 0.3);` |
| Holz (`holz`) | 3 | `s.c = ton(0x8a6444); stoffHolz(s, i, vec3(0.0, 0.0, 1.0), 0.011, 0.35);` |
| Rinde (`rinde`) | 18 | `s.c = ton(0x6a5a4e); stoffRinde(s, i, vec3(0.0, 0.0, 1.0), 0.034, 0.6);` |
| Sand (`sand`) | 5 | `s.c = ton(0xa48a60); stoffSand(s, i, 0.050, 0.6);` |
| Stahl, gehämmert (`stahl`) | 9 | `s.c = ton(0x9aa0a8); stoffMetall(s, i, 0.030, 0.5);` |
| Messing (`messing`) | 8 | `s.c = ton(0xb08a4c); stoffMetall(s, i, 0.036, 0.6);` |
| Rost auf Eisen (`rost`) | 9 | `s.c = ton(0x7d7f86); stoffMetall(s, i, 0.034, 0.8); stoffRost(s, i, 0.080, 0.55);` |
| Leder (`leder`) | 24 | `s.c = ton(0x5e4030); stoffLeder(s, i, 0.007, 0.7);` |
| Tuch (`tuch`) | 10 | `s.c = ton(0x4c6a64); stoffTuch(s, i, i.uv, 0.0045, 0.35);` |
| Seide (`seide`) | 10 | `s.c = ton(0x54486c); stoffSeide(s, i, i.uv, 0.003, 0.1);` |
| Glasur (`glasur`) | 26 | `s.c = ton(0x3c6266); stoffGlasur(s, i, 0.040, 0.6);` |
| Kristall (`kristall`) | 28 | `s.c = ton(0x8ac8dc); stoffKristall(s, i, 0.150, ton(0x3aa0d0) * 0.8);` |
| Eis (`eis`) | 28 | `s.c = ton(0xbfe4f2); stoffEis(s, i, 0.120, 0.55);` |
| Glas (`glas`) | 13 | `s.c = ton(0x9cc8a8); stoffGlas(s, i, 0.6);` |
| Perlmutt (`perlmutt`) | 27 | `s.c = ton(0xa6a29c); stoffPerlmutt(s, i, 0.020, 0.2);` |
| Glut unter Kruste (`glut`) | 5 | `s.c = ton(0x332c2a); stoffGlut(s, i, 0.080, 0.45);` |
| Stein mit Adern (`adern`) | 5 | `s.c = ton(0x3c3a44); stoffStein(s, i, 0.14, 0.5); stoffAdern(s, i, 0.120, vec3(0.45, 1.5, 1.7), 1.6);` |
| Tinte (`tinte`) | 24 | `s.c = ton(0x3a3052); stoffTinte(s, i, 0.140, 0.6);` |
| Augen (`auge`) | 21 | `s.c = ton(0x7e4c2c); stoffFell(s, i, STRICH, 0.030, 0.25);` |

| Funktion | nach `(s, i` | Hinweis |
|---|---|---|
| `stoffHaut` | `float gr, float alt` | gr Hautfeld (Mensch .004, Riese .03): Blut und Fett in Wolken, Flecken, Falten, bei alt Schildmuster wie beim Dickhäuter, Poren |
| `stoffFell` | `vec3 strich, float gr, float zaus` | gr Breite einer Locke (Fuchs .03, Riese .12): grosse Locken, darin Strähnen, darin Haare |
| `stoffFedern` | `vec3 strich, float gr, float alt` | gr Breite einer Feder: Fahne mit schrägen Ästen, Schaft, dunkler Fuss, heller Saum, einzelne Kerben |
| `stoffSchuppen` | `vec3 strich, float gr, float alt` | gr Breite einer Schuppe: Kiel, Zuwachsringe, blanke Spitze, Dunkel im Schuppengrund |
| `stoffHorn` | `float lang, float gr, float alt` | lang: Meter ab der Wurzel (i.uv.y oder dot(i.p, achse)), gr Abstand der Jahresringe. Wülste, Längsrillen, polierte Spitze, abgestossene Kante |
| `stoffKnochen` | `vec3 achse, float gr, float alt` | gr Abstand der Längsrisse: Elfenbein, Poren an den Enden, Risse mit dunklem Grund, gelbe Flecken |
| `stoffAuge` | `vec2 uv, int pupille, float glimm` | uv -1..1 auf der Augenscheibe, Mitte = Blick. pupille 0 rund, 1 Schlitz, 2 Balken (Ziege), 3 Stern. s.c Iris, glimm eigenes Leuchten |
| `stoffMembran` | `vec3 strich, float gr, float alt` | Flughaut, Flosse, Ohr. gr Abstand der Hauptadern; strich läuft von der Wurzel zum Rand. Löcher am Rand bei alt > .3 (SKIN_LOCH) |
| `stoffStein` | `float gr, float alt` | gr Grösse der Bruchflächen. Rückgabe: Riss 0..1, für Glut oder Licht darin |
| `stoffMarmor` | `float gr, float alt` | gr Abstand der Adern: gewolkter Grund, schräge Hauptadern mit feinen Ästen, polierte Fläche, Bruch an der Kante |
| `stoffHolz` | `vec3 achse, float gr, float alt` | gr Abstand der Jahrringe: Maserung aus echten Ringen um die Achse, Äste, Trockenrisse, Handhobel |
| `stoffRinde` | `vec3 achse, float gr, float alt` | gr Breite einer Borkenleiste: längs gerissene Leisten, quer gebrochen, Fasern, blättrige Schuppen, Moos in den Furchen bei alt > .5. Rückgabe: Furche |
| `stoffSand` | `float gr, float rinnt` | gr Abstand der Rippel, rinnt 0 fest .. 1 läuft an der Haut herab: Rippel, Rinnsale, einzelne blitzende Körner |
| `stoffMoos` | `float gr, float menge` | legt Moos auf jede Fläche: Oberseiten und Fugen zuerst. menge 0..1 |
| `stoffMetall` | `float gr, float alt` | gr Hammerschlag (0 = glatt gewalzt). s.c Metallfarbe: Himmel hell, Boden dunkel gespiegelt, blanke Kanten, Kratzer, Anlauf in den Fugen |
| `stoffRost` | `float gr, float menge` | frisst sich über s: Pusteln, Laufspuren nach unten, abgeplatzte Schalen. gr Grösse der Flecken |
| `stoffLeder` | `float gr, float alt` | gr Narbenkorn (Riemen .004, Schildbezug .02): Narben in zwei Grössen, Knickfalten, Kratzer, speckige Kanten |
| `stoffTuch` | `vec2 uv, float gr, float alt` | uv in Metern längs und quer zum Faden, gr Fadenabstand (Leinen .003, Riese .02): Kette und Schuss, ungleiche Fäden, Flusen, blanke Falten |
| `stoffSeide` | `vec2 uv, float gr, float alt` | wie Tuch, aber glatt: längs gezogener Glanz, Farbe kippt am Rand (changeant), feine Fadenzüge |
| `stoffGlasur` | `float gr, float alt` | gebrannte Glasur: Farbe läuft in den Fugen zusammen, bricht an der Kante auf den Scherben durch, feine Haarrisse. gr Maschenweite der Haarrisse |
| `stoffKristall` | `float gr, vec3 kern` | gr Grösse der Bruchflächen. kern: Licht aus der Tiefe (0 = keines). Schichten und Schleier in der Tiefe, wenige grosse Bruchflächen, Lichtsaum an den Graten der Form |
| `stoffEis` | `float gr, float alt` | gr Abstand der Sprungflächen: blaue Tiefe, weisse Sprünge und Blasen darin, Reif auf Kanten und Oberseiten. alt = Reif |
| `stoffGlas` | `float dicke` | dicke 0 dünn .. 1 massiv: bricht Himmel und Boden wie eine Linse, Farbe sammelt sich am Rand, Schlieren, Luftblasen. Dünnes Glas lässt zusätzlich durch (s.a, Punktraster) |
| `stoffPerlmutt` | `float gr, float alt` | gr Abstand der Wachstumslinien: Farbe wandert mit dem Blick |
| `stoffGlut` | `float gr, float hitze` | gr Schollen der Kruste, hitze 0 kalt .. 1 fast flüssig. Kruste schwimmt auf Glut, Spalten pulsen, Ränder glühen durch |
| `stoffAdern` | `float gr, vec3 farbe, float kraft` | leuchtende Adern über jeder Fläche: Hauptstränge, Verzweigung, ein Pulsschlag, der entlangläuft. gr Maschenweite |
| `stoffTinte` | `float gr, float fluss` | gr Grösse der Schwaden, fluss 0 still .. 1 wallt: schwarzviolett, nass, Schwaden ziehen in der Tiefe, Ölhaut am Rand, Tropfnasen |

Werkzeug für Eigenes: `wolke`, `korn`, `zelle`, `zelleGenau` (Rauschen aus der Tafel), `streck` (Muster ziehen), `pinsel`, `grat` (Linien), `hub` (Relief), `tusche` (dunkles Eigenviolett statt Schwarz), `warm`, `abrieb`, `schmutz`, `puls`, `feld(i, gr)` (blendet eine Struktur aus, bevor sie flimmert), `stoffMische`.

## Was gut aussieht

- Grundfarben eher dunkel wählen. Volle Sonne hebt sie rund auf das Doppelte, helle Töne verlieren sonst die Zeichnung.
- Rund 70 % Grundfarbe, 25 % Nebenfarbe, 5 % Akzent. `s.glut` nur für Kern, Augen, Schneiden und einzelne Adern.
- Keine Kennung einer Zelle hochmultiplizieren (`fract(z.z * 91.0)`): an gefilterten Grenzen entstehen Linien. `richt(id)` ist stetig.
- Jede feine Struktur mit `feld` ausblenden, sonst flimmert sie in der Ferne.
- Zinnoberrot bleibt Drachen, Schnüren, Wimpeln und Bändern vorbehalten.

## Zustände

`BodyFx` gilt für jede Fläche ohne Zutun der Hautdatei: `flash` Trefferblitz, `frost`, `burn`, `wet`, `rim` mit `rimC` Saumlicht, `glow`, `dissolve` mit `arg[3]` als Art: 0 Asche, 1 Fäden, 2 Scherben, 3 Licht. Nachbilder kommen aus `Stage::ghost`.

## Vom Zeichencode zum Körper

`Aether/PeltSkin.h` macht aus gewachsenem Zeichencode ein Netz mit Knochen. Einmal je Art wird gebaut, je Bild gehen nur Lagen hinüber.

| Werkzeug | Wofür |
|---|---|
| `peltSkin(P, id, haut, …)` | Fellkörper mit Haut, Büscheln und Stufen |
| `SkinMaker` | Teile von Hand anhängen: `bone`, `stage(bis)`, `pelt`, `tufts`, `add(…, gewicht)`, `done` |
| `SkinMaker::rigid(draw)` | zeichnet zweimal und erkennt selbst, welcher Punkt an welchem Knochen hängt |
| `Marker` | derselbe Code läuft einmal zum Bauen und je Bild nur für die Lagen. Zahl und Reihenfolge der `at()` müssen gleich bleiben, Fehlendes bekommt Grösse 0 |
| `BodyCall::bend` | verformt den ganzen Körper: schrumpfen, flach drücken (Nyxars Schatten am Boden) |

Höchstens 160 Knochen je Netz. Mehr verlangt mehrere Körper, wie bei Nyxars Tüchern und Aurelions Schwingen. Im Kern füllt der bisherige Weg `Show::handed`, die Bühne übernimmt die Liste in `stageTick`.

Vorbilder: `nyxBody` in `NyxarGeo.cpp` mit `haut/nyxar.glsl` (Panzerplatten, Kern, Tücher), `aurBody` in `AurelionGeo.cpp` mit `haut/aurelion.glsl` (Federn an Stationen, Lichtlauf), `beastBody` in `FaunaGeo.cpp` mit `haut/tier.glsl` (Fell mit Schalen).

Alt gegen neu vergleichen: `AETHER_AEF=<ordner> aether_scene out/preview <szene>` schreibt je Aufnahme `<name>_alt.aef` und `<name>_neu.aef`. `Tools/Preview/probe.mjs 'bild/probe.html?welt=1&teil=alle' bild.png '{"datei":"<ordner>/<name>_neu.aef"}'` zeichnet sie im neuen Zeichner.
